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

class CRegionalFormats;
class QDateTime;
class QMimeData;

// --- Version ------------------------------------------------------------
// insert_text.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.0.139: Localization is called Regional Formats
// v0.2.76: Initial release

namespace chrono_text {

class Document;

// Why the text can't come in this file: its encoding doesn't have a character of it. Empty: it can.
QString insertProblem(const Document &document, const QByteArray &text);
QByteArray lineEndingOf(const Document &document);

// Puts the text at each caret, in the place of what is selected there. Gives insertProblem(), and then nothing was put in. A text that may not be changed
// stays as it is.
QString insertAtCarets(const Document &document, const QByteArray &text);

// The date and time as Preferences › Regional Formats says.
QString dateAndTime(const QDateTime &moment, const CRegionalFormats &regionalFormats, bool isLong, bool isTimeFirst);
// In an own format such as "yyyy-MM-dd HH:mm:ss", with the names in the language of the program.
QString dateAndTime(const QDateTime &moment, const QString &format);

// The source text of what another program copied; empty when the clipboard has none.
QByteArray htmlSource(const QMimeData *data);
QByteArray rtfSource(const QMimeData *data);

} // namespace chrono_text
