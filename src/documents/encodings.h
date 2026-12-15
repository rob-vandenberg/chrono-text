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
#include <QStringList>

// --- Version ------------------------------------------------------------
// encodings.h 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: The short name of an encoding
// v0.1.49: Whether an encoding can hold a text
// v0.0.14: Initial release

namespace chrono_text {

// An encoding is named as the status bar shows it: "ANSI", "UTF-8", "UTF-8-BOM", "UTF-16 BE BOM", "UTF-16 LE BOM",
// "UTF-16 Big Endian", "UTF-16 Little Endian", or a character set's menu text, for example "Windows-1252".
// The text inside the program is always UTF-8; an encoding says how its bytes on disk are read and written.
namespace encodings {

inline const QString ansi = QStringLiteral("ANSI");
inline const QString utf8 = QStringLiteral("UTF-8");
inline const QString utf8Bom = QStringLiteral("UTF-8-BOM");
inline const QString utf16BeBom = QStringLiteral("UTF-16 BE BOM");
inline const QString utf16LeBom = QStringLiteral("UTF-16 LE BOM");
inline const QString utf16Be = QStringLiteral("UTF-16 Big Endian");
inline const QString utf16Le = QStringLiteral("UTF-16 Little Endian");

// The character sets of the Encoding menu, by their menu text.
QStringList characterSets();
bool isCharacterSet(const QString &encoding);
// UTF-8 and UTF-16, with or without a BOM.
bool isUnicode(const QString &encoding);
// The BOM written before the text; empty for an encoding without one.
QByteArray byteOrderMark(const QString &encoding);

// The text of the file's bytes, which come without their BOM. A byte a character set does not define is kept as a
// private character, so it is written back unchanged (UTF-8 keeps every byte as it is).
QByteArray toUtf8(const QByteArray &bytes, const QString &encoding);
// The file's bytes for the text, BOM included. A character the encoding cannot hold becomes "?".
QByteArray fromUtf8(const QByteArray &text, const QString &encoding);
// The name without the explanation some have: "OEM 860 : Portuguese", "Big5 (Traditional)".
QString shortName(const QString &encoding);
// Whether every character of the UTF-8 text can be written in the encoding.
bool canHold(const QByteArray &text, const QString &encoding);

// The encoding a character set name stands for ("windows-1251", "ISO-8859-1", "Shift_JIS", "IBM866", ...): the
// menu's character set, ANSI for Windows-1252, UTF-8 for UTF-8 and ASCII; empty when it is none of them.
QString fromName(const QString &name);

} // namespace encodings

} // namespace chrono_text
