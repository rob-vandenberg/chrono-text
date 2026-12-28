#!/usr/bin/env bash
#
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono Text, a text editor for Linux.
# Copyright (C) 2026 Rob Vandenberg
#
# --- Version ------------------------------------------------------------
# package-check.sh 2.0.198
#
# --- Version history ----------------------------------------------------
# v2.0.198: The SQLite plugin, for SVN Diff
# v2.0.195: The files with shortcuts of the two other programs have the formats of those programs
# v2.0.193: The three files with shortcuts
# v1.3.185: The desktop entry names plain text alone
# v1.3.183: The kinds of file that desktops don't know
# v1.3.178: The desktop entry has its comment in every language
# v1.3.177: The desktop entry says "Text Editor" in every language
# v1.3.176: The Japanese font and its licence
# v1.1.152: The desktop entry names the file types, text/plain among them, for Open With
# v1.0.137: The TLS plugin and OpenSSL, so the update reaches GitHub
# v0.2.116: The fonts Source Code Pro and Roboto Mono and their licences
# v0.2.114: The fonts of Cascadia and their licence
# v0.2.91: The plugin that finds the printers
# v0.2.87: The drawings of the toolbar
# v0.2.86: The definition files of Function List
# v0.2.79: The definition files of Auto-Completion
# v0.1.50: The licence of Boost.Regex
# v0.0.14: uchardet is found
# v0.0.6: The fonts' licence
# v0.0.4: Initial release: the desktop entry, the icon, the app description and the licences of Scintilla and Lexilla
#
# This project's own checks of an installed package. build.sh runs it in every bare test container, as an ordinary
# person, after its standard checks (the licence, the libraries, the start). Exit 0 is a pass.
set -u

[ -s /usr/share/applications/chrono-text.desktop ] || { echo "THE DESKTOP ENTRY IS MISSING"; exit 1; }
grep -qx "Exec=chrono-text %F" /usr/share/applications/chrono-text.desktop || { echo "THE DESKTOP ENTRY DOES NOT TAKE FILES"; exit 1; }
# Plain text and nothing else: every kind of text descends from it, so Chrono Text is offered for all of them.
# A kind that only one program names opens with that one on many desktops, without a choice of the user.
grep -qx "MimeType=text/plain;" /usr/share/applications/chrono-text.desktop || { echo "THE DESKTOP ENTRY DOES NOT NAME PLAIN TEXT ALONE"; exit 1; }
KINDS=/usr/share/mime/packages/chrono-text.xml
[ -s "$KINDS" ] || { echo "THE KINDS OF FILE ARE MISSING"; exit 1; }
grep -q '<mime-type type="text/x-swift">' "$KINDS" || { echo "THE KINDS OF FILE HAVE NO SWIFT"; exit 1; }
# Where the system keeps a database of them, it took them in at the install.
if [ -s /usr/share/mime/globs2 ]; then
    for each in "text/x-swift:*.swift" "text/x-typescript:*.ts" "text/x-ini:*.ini" "application/xml:*.csproj"; do
        grep -qF ":$each" /usr/share/mime/globs2 || { echo "THE SYSTEM DOES NOT KNOW THE KIND $each"; exit 1; }
    done
fi
for language in da de en_GB es fr it nl nb pt_PT fi sv ja; do
    grep -q "^GenericName\[$language\]=." /usr/share/applications/chrono-text.desktop || { echo "THE DESKTOP ENTRY HAS NO GENERIC NAME IN $language"; exit 1; }
    grep -q "^Comment\[$language\]=." /usr/share/applications/chrono-text.desktop || { echo "THE DESKTOP ENTRY HAS NO COMMENT IN $language"; exit 1; }
done
[ -s /usr/share/icons/hicolor/scalable/apps/chrono-text.svg ] || { echo "THE APPLICATION ICON IS MISSING"; exit 1; }
[ -s /usr/share/metainfo/io.github.rob_vandenberg.chrono_text.metainfo.xml ] || { echo "THE APP DESCRIPTION IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/scintilla/License.txt ] || { echo "SCINTILLA'S LICENCE IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/lexilla/License.txt ] || { echo "LEXILLA'S LICENCE IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/boost-regex/BSL-1.0.txt ] || { echo "THE LICENCE OF BOOST.REGEX IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/noto-fonts/OFL.txt ] || { echo "THE FONTS LICENCE IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/noto-fonts/NotoSansCJK-OFL.txt ] || { echo "THE JAPANESE FONT'S LICENCE IS MISSING"; exit 1; }
for file in NotoSansJP-Regular.otf NotoSansJP-Bold.otf; do
    [ -s "/opt/chrono-text/fonts/$file" ] || { echo "THE JAPANESE FONT fonts/$file IS MISSING"; exit 1; }
done
# Those of Chrono Text, of VS Code and of the reference program.
SHORTCUTS=/opt/chrono-text/keyboard-shortcuts
for file in "Chrono Text.json" "VS Code.json"; do
    [ -s "$SHORTCUTS/$file" ] || { echo "THE SHORTCUTS keyboard-shortcuts/$file ARE MISSING"; exit 1; }
done
[ "$(find "$SHORTCUTS" -type f | wc -l)" -eq 3 ] || { echo "THERE ARE NOT THREE FILES WITH SHORTCUTS"; exit 1; }
grep -q '"Keyboard shortcuts"' "$SHORTCUTS/Chrono Text.json" || { echo "THE SHORTCUTS OF CHRONO TEXT ARE NOT AN EXPORT FILE"; exit 1; }
grep -q '"command": "undo"' "$SHORTCUTS/VS Code.json" || { echo "THE SHORTCUTS OF VS CODE ARE NOT IN ITS FORMAT"; exit 1; }
grep -q "<InternalCommands>" "$SHORTCUTS"/*.xml || { echo "THE SHORTCUTS OF THE REFERENCE PROGRAM ARE NOT IN ITS FORMAT"; exit 1; }
[ -s /opt/chrono-text/licences/cascadia-fonts/OFL.txt ] || { echo "THE LICENCE OF CASCADIA IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/source-code-pro-fonts/LICENSE.md ] || { echo "THE LICENCE OF SOURCE CODE PRO IS MISSING"; exit 1; }
[ -s /opt/chrono-text/licences/roboto-mono-fonts/OFL.txt ] || { echo "THE LICENCE OF ROBOTO MONO IS MISSING"; exit 1; }
# The program carries them inside itself, with their names in 16 bits a character.
for name in actionscript.xml cpp.xml vhdl.xml; do
    tr -d '\000' < /opt/chrono-text/chrono-text | grep -qaF "$name" || { echo "THE DEFINITION FILES OF AUTO-COMPLETION ARE MISSING"; exit 1; }
done
for name in overrideMap.xml universe_basic.xml sinumerik.xml; do
    tr -d '\000' < /opt/chrono-text/chrono-text | grep -qaF "$name" || { echo "THE DEFINITION FILES OF FUNCTION LIST ARE MISSING"; exit 1; }
done
for name in synchronize-vertical.svg playback-multiple.svg; do
    tr -d '\000' < /opt/chrono-text/chrono-text | grep -qaF "$name" || { echo "THE DRAWINGS OF THE TOOLBAR ARE MISSING"; exit 1; }
done
for name in CascadiaCode-Regular.ttf CascadiaMono-BoldItalic.ttf; do
    tr -d '\000' < /opt/chrono-text/chrono-text | grep -qaF "$name" || { echo "THE FONTS OF CASCADIA ARE MISSING"; exit 1; }
done
for name in SourceCodePro-Regular.ttf SourceCodePro-BoldIt.ttf RobotoMono-Regular.ttf RobotoMono-BoldItalic.ttf; do
    tr -d '\000' < /opt/chrono-text/chrono-text | grep -qaF "$name" || { echo "THE FONTS SOURCE CODE PRO AND ROBOTO MONO ARE MISSING"; exit 1; }
done
ldd /opt/chrono-text/chrono-text | grep -q 'libuchardet.so.0 => /' || { echo "UCHARDET IS MISSING"; exit 1; }
PRINTERS=/opt/chrono-text/plugins/printsupport/libcupsprintersupport.so
[ -s "$PRINTERS" ] || { echo "THE PLUGIN THAT FINDS THE PRINTERS IS MISSING"; exit 1; }
ldd "$PRINTERS" | grep -q 'libcups.so.2 => /' || { echo "THE LIBRARY OF THE PRINT SYSTEM IS MISSING"; exit 1; }
[ -s /opt/chrono-text/plugins/sqldrivers/libqsqlite.so ] || { echo "THE SQLITE PLUGIN IS MISSING, SO SVN DIFF CANNOT WORK"; exit 1; }
TLS=/opt/chrono-text/plugins/tls/libqopensslbackend.so
[ -s "$TLS" ] || { echo "THE TLS PLUGIN IS MISSING, SO THE UPDATE CANNOT REACH GITHUB"; exit 1; }
# Qt's TLS plugin loads OpenSSL only when the program runs, so it is looked for on the system, where the package's
# dependency put it.
[ -e /usr/lib/x86_64-linux-gnu/libssl.so.3 ] || [ -e /usr/lib64/libssl.so.3 ] || [ -e /lib64/libssl.so.3 ] \
    || { echo "OPENSSL IS MISSING, SO THE UPDATE CANNOT REACH GITHUB"; exit 1; }
