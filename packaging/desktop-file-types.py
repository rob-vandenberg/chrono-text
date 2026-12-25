#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Text, a text editor for Linux.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# Writes the MimeType line of packaging/chrono-text.desktop, so the desktop offers Chrono Text in "Open With" for
# every text file (decision 273). Nothing in the list is written by hand: it is
#   1. the file type of every extension of every language (data/langs.xml and data/more_langs.xml), as the system's
#      file type database (/usr/share/mime/globs2) gives it;
#   2. text/plain and every type of that database that descends from it (/usr/share/mime/subclasses).
# Of both, only a text type is taken: one that descends from text/plain and isn't a picture, video, sound, font or
# model, as the program decides in kindsOf() (src/files_on_disk/file_associations.cpp). So .ts is TypeScript here,
# never the video. Left out are the kinds that Chrono Text's own package adds (packaging/new-file-types.py), also on a
# computer where it is installed.
# Run it again whenever a language is added; tests/test_desktop_file_types.cpp fails while the line is out of date.
# It prints the extensions that have no text file type of their own in the database.

# --- Version ------------------------------------------------------------
# desktop-file-types.py 1.3.183

# --- Version history ----------------------------------------------------
# v1.3.183: Leaves out the kinds of our own package
# v1.1.152: Initial release

import pathlib
import sys
import xml.etree.ElementTree as ElementTree

ROOT = pathlib.Path(__file__).resolve().parent.parent
LAUNCHER = ROOT / "packaging" / "chrono-text.desktop"
LANGUAGES = [ROOT / "data" / "langs.xml", ROOT / "data" / "more_langs.xml"]
DATABASE = pathlib.Path("/usr/share/mime")
OWN = ROOT / "packaging" / "chrono-text-file-types.xml"
MIME_TYPE = "{http://www.freedesktop.org/standards/shared-mime-info}mime-type"


def extensions():
    found = []
    for path in LANGUAGES:
        for language in ElementTree.parse(path).getroot().iter("Language"):
            found += [each for each in language.get("ext", "").split() if each not in found]
    return found


def types_by_glob():
    # weight:type:glob[:flags], one per line
    globs = {}
    for line in (DATABASE / "globs2").read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or line.count(":") < 2:
            continue
        _, kind, glob = line.split(":")[:3]
        globs.setdefault(glob.lower(), []).append(kind)
    return globs


# What these are is more than their text: who opens a picture wants to see it.
OTHERS = ("image/", "video/", "audio/", "font/", "model/")


def text_types():
    parents = {}
    for line in (DATABASE / "subclasses").read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) == 2:
            parents.setdefault(parts[0], []).append(parts[1])

    # As Qt reads the database: a text/... type without a parent of its own descends from text/plain.
    def is_text(kind, seen):
        if kind == "text/plain" or (kind.startswith("text/") and kind not in parents):
            return True
        seen.add(kind)
        return any(is_text(parent, seen) for parent in parents.get(kind, []) if parent not in seen)

    kinds = {line.strip() for line in (DATABASE / "types").read_text(encoding="utf-8").splitlines() if line.strip()}
    return {kind for kind in kinds | {"text/plain"} if is_text(kind, set()) and not kind.startswith(OTHERS)}


def types_in(path):
    return {each.get("type") for each in ElementTree.parse(path).getroot().iter(MIME_TYPE)}


# Those that no other package has.
def own_types():
    others = set()
    for path in (DATABASE / "packages").glob("*.xml"):
        if path.name != "chrono-text.xml":
            others |= types_in(path)
    return types_in(OWN) - others


def main():
    globs = types_by_glob()
    text = text_types() - own_types()
    kinds = set(text)
    unknown = []
    for extension in extensions():
        found = [kind for kind in globs.get("*." + extension.lower(), []) if kind in text]
        if not found:
            unknown.append(extension)
        kinds.update(found)
    line = "MimeType=" + ";".join(sorted(kinds)) + ";"
    lines = [each for each in LAUNCHER.read_text(encoding="utf-8").splitlines() if not each.startswith("MimeType=")]
    LAUNCHER.write_text("\n".join(lines + [line]) + "\n", encoding="utf-8")
    print(f"{len(kinds)} file types written to {LAUNCHER.relative_to(ROOT)}")
    if unknown:
        print("Extensions with no text file type of their own in the database: " + " ".join(unknown))
    return 0


if __name__ == "__main__":
    sys.exit(main())
