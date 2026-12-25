#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Text, a text editor for Linux.
# Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
#
# Writes packaging/chrono-text-file-types.xml: the kinds of file that the .deb and the .rpm add to the desktop, for the
# extensions of Chrono Text's languages that the desktop doesn't know. Run it after a change of the lists below.
#   1. Installing must not change what opens a file. So a kind is one of our own, that no program has, and descends from
#      plain text alone: it opens with the user's program for text until its language is ticked. Only where the desktop
#      recognizes such a file already by what is in it, such as a shell script, a web page or XML, the extension goes to that
#      kind of the desktop (EXISTING): it stays a script that can be run, or a page for the browser. .jsp and .aspx are pages
#      for it too, but have a tick box of their own: their kinds descend from HTML.
#   2. For the same reason the desktop entry doesn't name them: many desktops open a kind with the only program that names
#      it. Chrono Text is offered for them anyway, as a program for plain text.
#   3. The weight of an extension is low, so where a desktop knows it, the desktop's own kind wins. Debian 12 and Ubuntu 22.04
#      know fewer of them than newer desktops do.
#   4. .ts is the exception: every desktop knows it as a video, and as a translation file of Qt. Its weight is high, also
#      above that of a computer's own rule for videos; those two are still recognized by what is in the file.
#   5. Left out, because such files are often no text: .as, .pm6, .smd and .pack are something else on every desktop, and
#      .out and .copy are names of files that the desktop recognizes by what is in them: a compiled program (a.out) and a
#      copy of any file (photo.png.copy). .las, .bc and .cdb are mostly laser scans, compiled code and databases. .pb is
#      often no text either, but PureBasic has no other extension, and every language has a tick box. Text of another language is no reason: .inc is there, with a name that fits all.
#   6. An extension that something else commonly uses too, such as .s of R and of Assembly, has a name without a language. Each
#      language keeps a kind of its own for them, so that the tick boxes stay apart.
#   7. Some extensions are the whole name of a file, such as .bashrc: they are there as a name too, or KDE misses them.

# --- Version ------------------------------------------------------------
# new-file-types.py 1.3.185

# --- Version history ----------------------------------------------------
# v1.3.185: The launcher needs no line of kinds any more
# v1.3.183: Initial release

import pathlib
from xml.sax.saxutils import escape, quoteattr

TARGET = pathlib.Path(__file__).resolve().parent / "chrono-text-file-types.xml"
PLAIN = "text/plain"
LOW = 10
HIGH = 90

# What a file manager calls such a file.
CODE = {
    "": "{} source code", "da": "{}-kildekode", "de": "{}-Quelltext", "en_GB": "{} source code", "es": "Código fuente de {}",
    "fi": "{}-lähdekoodi", "fr": "Code source {}", "it": "Codice sorgente {}", "ja": "{} ソースコード", "nb": "{}-kildekode",
    "nl": "{}-broncode", "pt": "Código-fonte de {}", "sv": "{}-källkod",
}
FILE = {
    "": "{} file", "da": "{}-fil", "de": "{}-Datei", "en_GB": "{} file", "es": "Archivo de {}", "fi": "{}-tiedosto",
    "fr": "Fichier {}", "it": "File {}", "ja": "{} ファイル", "nb": "{}-fil", "nl": "{}-bestand", "pt": "Ficheiro de {}",
    "sv": "{}-fil",
}
INCLUDE = {
    "": "Include file", "da": "Include-fil", "de": "Include-Datei", "en_GB": "Include file", "es": "Archivo de inclusión",
    "fi": "Include-tiedosto", "fr": "Fichier d'inclusion", "it": "File di inclusione", "ja": "インクルードファイル",
    "nb": "Include-fil", "nl": "Include-bestand", "pt": "Ficheiro de inclusão", "sv": "Include-fil",
}
SOURCE = {
    "": "Source code", "da": "Kildekode", "de": "Quelltext", "en_GB": "Source code", "es": "Código fuente", "fi": "Lähdekoodi",
    "fr": "Code source", "it": "Codice sorgente", "ja": "ソースコード", "nb": "Kildekode", "nl": "Broncode",
    "pt": "Código-fonte", "sv": "Källkod",
}
TEXT = {
    "": "Text file", "da": "Tekstfil", "de": "Textdatei", "en_GB": "Text file", "es": "Archivo de texto",
    "fi": "Tekstitiedosto", "fr": "Fichier texte", "it": "File di testo", "ja": "テキストファイル", "nb": "Tekstfil",
    "nl": "Tekstbestand", "pt": "Ficheiro de texto", "sv": "Textfil",
}

# Name, what it is, its extensions.
KINDS = [
    ("text/x-actionscript-other-source", SOURCE, "", "mx"),
    ("text/x-ada-source", CODE, "Ada", "ada"),
    ("text/x-ansi", FILE, "ANSI", "ans"),
    ("text/x-arduino-source", CODE, "Arduino", "ino"),
    ("text/x-asm", CODE, "Assembly", "asm"),
    ("text/x-asn1", FILE, "ASN.1", "mib"),
    ("text/x-asp-source", CODE, "ASP", "aspx"),
    ("text/x-autoit", CODE, "AutoIt", "au3"),
    ("text/x-avisynth", CODE, "AviSynth", "avs avsi"),
    ("text/x-baanc-other-source", SOURCE, "", "cln"),
    ("text/x-basic-source", CODE, "BASIC", "bas bi"),
    ("text/x-batch-other-source", SOURCE, "", "nt"),
    ("text/x-batch-source", CODE, "Batch", "bat cmd"),
    ("text/x-blitzbasic-other-source", SOURCE, "", "bb"),
    ("text/x-caml-other-source", SOURCE, "", "thy"),
    ("text/x-cobol-other-source", SOURCE, "", "cdc"),
    ("text/x-cobol-other-text", TEXT, "", "lst"),
    ("text/x-cobol-source", CODE, "COBOL", "cbd cpy"),
    ("text/x-coffeescript-source", CODE, "CoffeeScript", "litcoffee"),
    ("text/x-csound", CODE, "CSound", "sco csd"),
    ("text/x-csound-other-source", SOURCE, "", "orc"),
    ("text/x-dart-source", CODE, "Dart", "dart"),
    ("text/x-erlang-source", CODE, "Erlang", "hrl"),
    ("text/x-error-list-other-text", TEXT, "", "err"),
    ("text/x-escript-other-source", SOURCE, "", "em"),
    ("text/x-forth", CODE, "Forth", "forth"),
    ("text/x-fortran-source", CODE, "Fortran", "f2k f23"),
    ("text/x-fortran77", CODE, "Fortran 77", "f77"),
    ("text/x-fsharp", CODE, "F#", "fsi fsx fsscript"),
    ("text/x-fsharp-other-source", SOURCE, "", "fs"),
    ("text/x-gdscript-source", CODE, "GDScript", "gd"),
    ("text/x-gui4cli-other-source", SOURCE, "", "gui"),
    ("text/x-hollywood", CODE, "Hollywood", "hws"),
    ("text/x-include-file", INCLUDE, "", "inc"),
    ("text/x-ini", FILE, "INI", "ini inf"),
    ("text/x-ini-other-text", TEXT, "", "wer"),
    ("text/x-inno-setup", CODE, "Inno Setup", "iss"),
    ("text/x-intel-hex", FILE, "Intel HEX", "hex"),
    ("text/x-javascript-source", CODE, "JavaScript", "jsx vue"),
    ("text/x-json5-source", FILE, "JSON5", "json5 jsonc"),
    ("text/x-jsp", CODE, "JSP", "jsp"),
    ("text/x-kixtart", CODE, "KIXtart", "kix"),
    ("text/x-lex-source", CODE, "Lex", "lex"),
    ("text/x-lisp-source", CODE, "Lisp", "lsp"),
    ("text/x-markdown-source", FILE, "Markdown", "mdown"),
    ("text/x-mmixal-other-source", SOURCE, "", "mms"),
    ("text/x-nim-source", CODE, "Nim", "nim"),
    ("text/x-nncrontab-other-text", TEXT, "", "tab spf"),
    ("text/x-nsis", CODE, "NSIS", "nsi nsh"),
    ("text/x-oscript-other-source", SOURCE, "", "osx"),
    ("text/x-pascal-other-source", SOURCE, "", "pp"),
    ("text/x-pascal-source", CODE, "Pascal", "lpr dpr"),
    ("text/x-php-source", CODE, "PHP", "phpt"),
    ("text/x-powershell-source", CODE, "PowerShell", "ps1 psm1 psd1"),
    ("text/x-properties", FILE, "Properties", "properties"),
    ("text/x-properties-other-text", TEXT, "", "conf cf cfg gitattributes gitconfig gitmodules editorconfig"),
    ("text/x-purebasic-other-source", SOURCE, "", "pb"),
    ("text/x-python-source", CODE, "Python", "pxd pxi pyi"),
    ("text/x-r-other-source", SOURCE, "", "s"),
    ("text/x-r-source", CODE, "R", "r splus"),
    ("text/x-raku", CODE, "Raku", "raku rakumod rakudoc rakutest p6 pod6 t6"),
    ("text/x-rebol", CODE, "REBOL", "reb"),
    ("text/x-rebol-other-source", SOURCE, "", "r2 r3"),
    ("text/x-sas", CODE, "SAS", "sas"),
    ("text/x-shell-source", CODE, "Shell", "bash_profile bashrc profile"),
    ("text/x-smalltalk-other-source", SOURCE, "", "st"),
    ("text/x-spice-other-text", TEXT, "", "scp"),
    ("text/x-srecord", FILE, "S-Record", "mot srec"),
    ("text/x-structured-text-other-source", SOURCE, "", "stx"),
    ("text/x-swift", CODE, "Swift", "swift"),
    ("text/x-tcl-source", CODE, "Tcl", "itcl"),
    ("text/x-tektronix-hex", FILE, "Tektronix HEX", "tek"),
    ("text/x-toml-source", FILE, "TOML", "toml"),
    ("text/x-tsql", CODE, "Transact-SQL", "tsql"),
    ("text/x-typescript", CODE, "TypeScript", "ts tsx"),
    ("text/x-vb-source", CODE, "Visual Basic", "vba"),
    ("text/x-verilog-source", CODE, "Verilog", "vh"),
    ("text/x-visual-prolog-other-source", SOURCE, "", "pro i ph"),
    ("text/x-windows-resource-other-text", TEXT, "", "rc"),
    ("text/x-zig", CODE, "Zig", "zig zon"),
]

# The desktop's own kinds, which every desktop has.
EXISTING = [
    ("application/x-perl", "plx"),
    ("application/x-php", "phtml"),
    ("application/x-ruby", "rbw"),
    ("application/x-shellscript", "bash bsh"),
    ("application/xml", "xaml mxml xsml wsdl sxbl sitemap plist slnx targets vcproj vcxproj csproj csxproj vbproj dbproj dproj "
                        "wxs wixproj ilproj"),
    ("text/html", "shtml shtm hta"),
    ("text/x-python", "pyw"),
]

WEIGHTS = {"ts": HIGH}
PARENTS = {"text/x-asp-source": "text/html", "text/x-jsp": "text/html"}
NAMES = ["bash_profile", "bashrc", "profile", "gitattributes", "gitconfig", "gitmodules", "editorconfig"]


def globs(extensions):
    lines = []
    for each in extensions.split():
        for star in ["*", ""] if each in NAMES else ["*"]:
            lines.append(f'    <glob pattern="{star}.{each}" weight="{WEIGHTS.get(each, LOW)}"/>')
    return lines


def whole(kind, words, name, extensions):
    lines = [f"  <mime-type type={quoteattr(kind)}>"]
    for language, text in words.items():
        attribute = f' xml:lang="{language}"' if language else ""
        lines.append(f"    <comment{attribute}>{escape(text.format(name))}</comment>")
    lines.append(f"    <sub-class-of type={quoteattr(PARENTS.get(kind, PLAIN))}/>")
    lines.append('    <generic-icon name="text-x-script"/>' if words is CODE else '    <generic-icon name="text-x-generic"/>')
    return lines + globs(extensions) + ["  </mime-type>"]


def main():
    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             "<!-- SPDX-License-Identifier: AGPL-3.0-only. Chrono Text, a text editor for Linux. Copyright (C) 2026 Rob Vandenberg.",
             "     Written by packaging/new-file-types.py: change that one. -->",
             '<mime-info xmlns="http://www.freedesktop.org/standards/shared-mime-info">']
    for each in KINDS:
        lines += whole(*each)
    for kind, extensions in EXISTING:
        lines += [f"  <mime-type type={quoteattr(kind)}>"] + globs(extensions) + ["  </mime-type>"]
    TARGET.write_text("\n".join(lines + ["</mime-info>"]) + "\n", encoding="utf-8")
    print(f"{len(KINDS)} kinds of our own and {len(EXISTING)} of the desktop written to {TARGET.name}")


if __name__ == "__main__":
    main()
