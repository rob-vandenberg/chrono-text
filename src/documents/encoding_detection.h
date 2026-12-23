// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.


#pragma once

#include <QByteArray>
#include <QString>

// --- Version ------------------------------------------------------------
// encoding_detection.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.1.55: The settings of Files
// v0.0.14: Initial release

namespace chrono_text {

// A file's text as the program holds it (UTF-8), and the encoding it was read in.
struct DecodedFile {
    QByteArray text;
    QString encoding;
};

// What Preferences › Files changes of it.
struct DecodeRules {
    bool detectsCharacterSet = true;  // off: nothing is guessed, neither by uchardet nor as UTF-16 without a BOM
    bool asciiIsUtf8 = true;          // off: plain ASCII is ANSI; an empty file stays UTF-8
};

// Finds the encoding of a file's bytes and reads them in it, in the order of description 02a section 10.1: a BOM,
// an XML or HTML declaration, the character set uchardet finds (never TIS-620), then UTF-16 LE without a BOM, and
// ANSI. Plain ASCII and an empty file are UTF-8, and so is valid UTF-8, before uchardet is asked.
DecodedFile decodeFile(const QByteArray &bytes, const DecodeRules &rules = {});

// The file's bytes read again in the encoding its tab has, unless they now start with a BOM, which then decides.
DecodedFile decodeFileAs(const QByteArray &bytes, const QString &encoding);

// Only the encoding, by the same rules.
QString detectEncoding(const QByteArray &bytes, const DecodeRules &rules = {});

} // namespace chrono_text
