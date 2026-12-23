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
#include <QDateTime>
#include <QList>
#include <QString>

class CRegionalFormats;

// --- Version ------------------------------------------------------------
// text_words.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.0.139: Localization is called Regional Formats
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.52: Initial release

namespace chrono_text {

class Document;

// The words in a custom text that stand for something else, such as %date% and <cursor>.
namespace text_words {

enum class Word { Date, LongDate, Weekday, Time, FileName, Folder, Path, Selection, Cursor };

// As the user types it.
QString typed(Word word);
const QList<Word> &variables();
const QList<Word> &positions();
// What the user is told about it, in the language in use.
QString help(Word word, const CRegionalFormats &regionalFormats);

// What the variables stand for at one moment, as UTF-8.
struct Values {
    QByteArray date;
    QByteArray longDate;
    QByteArray weekday;
    QByteArray time;
    QByteArray fileName;
    QByteArray folder;
    QByteArray path;
};
Values valuesFor(const Document &document, const QDateTime &now, const CRegionalFormats &regionalFormats);

// Such as "16 December 2026": the names in the language of the program, the order of Preferences › Regional Formats.
QString inWords(const QDate &date, const CRegionalFormats &regionalFormats);

struct Filled {
    QByteArray text;
    qsizetype cursor = 0;  // where the caret goes: at the first <cursor>, else behind the text
};
// The text with its words filled in. It is read once, from the start to the end: what comes in for a word is never read.
Filled fill(const QByteArray &text, const Values &values, const QByteArray &selection);

} // namespace text_words

} // namespace chrono_text
