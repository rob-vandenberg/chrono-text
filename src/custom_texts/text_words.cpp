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

#include "custom_texts/text_words.h"

#include "documents/document.h"
#include "language_switch.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLocale>

// --- Version ------------------------------------------------------------
// text_words.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.52: Initial release

namespace chrono_text {

namespace text_words {

namespace {

struct Known {
    Word word;
    const char *typed;
};
constexpr Known known[] = {
    {Word::Date, "%date%"},         {Word::LongDate, "%date_long%"}, {Word::Weekday, "%weekday%"},
    {Word::Time, "%time%"},         {Word::FileName, "%filename%"},  {Word::Folder, "%folder%"},
    {Word::Path, "%path%"},         {Word::Selection, "<selection>"}, {Word::Cursor, "<cursor>"},
};

const QByteArray *valueOf(Word word, const Values &values, const QByteArray &selection)
{
    switch (word) {
    case Word::Date:
        return &values.date;
    case Word::LongDate:
        return &values.longDate;
    case Word::Weekday:
        return &values.weekday;
    case Word::Time:
        return &values.time;
    case Word::FileName:
        return &values.fileName;
    case Word::Folder:
        return &values.folder;
    case Word::Path:
        return &values.path;
    case Word::Selection:
        return &selection;
    case Word::Cursor:
        break;
    }
    return nullptr;
}

} // namespace

QString inWords(const QDate &date, const CRegionalFormats &regionalFormats)
{
    const QString month = QLocale(shownLanguage()).monthName(date.month());
    const QString day = QString::number(date.day());
    const QString year = QString::number(date.year());
    if (regionalFormats.values().dateOrder == CRegionalFormats::DateOrder::MonthDayYear)
        return QStringLiteral("%1 %2, %3").arg(month, day, year);
    return QStringLiteral("%1 %2 %3").arg(day, month, year);
}

QString typed(Word word)
{
    for (const Known &each : known) {
        if (each.word == word)
            return QLatin1String(each.typed);
    }
    return {};
}

const QList<Word> &variables()
{
    static const QList<Word> all{Word::Date, Word::LongDate, Word::Weekday, Word::Time, Word::FileName, Word::Folder, Word::Path};
    return all;
}

const QList<Word> &positions()
{
    static const QList<Word> all{Word::Selection, Word::Cursor};
    return all;
}

QString help(Word word, const CRegionalFormats &regionalFormats)
{
    const auto shown = [](const char *text) { return QCoreApplication::translate("CustomTexts", text); };
    switch (word) {
    case Word::Date:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "Today's date, in the format set in Regional Formats"));
    case Word::LongDate:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "Today's date in words, such as %1")).arg(inWords(QDate(2026, 12, 16), regionalFormats));
    case Word::Weekday:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The day of the week, such as %1")).arg(QLocale(shownLanguage()).dayName(Qt::Wednesday));
    case Word::Time:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The time, in the format set in Regional Formats"));
    case Word::FileName:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The name of the current file"));
    case Word::Folder:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The folder of the current file"));
    case Word::Path:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The folder and name of the current file"));
    case Word::Selection:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The text you had selected goes here"));
    case Word::Cursor:
        return shown(QT_TRANSLATE_NOOP("CustomTexts", "The cursor ends up here"));
    }
    return {};
}

Values valuesFor(const Document &document, const QDateTime &now, const CRegionalFormats &regionalFormats)
{
    Values values;
    values.date = regionalFormats.date(now.date()).toUtf8();
    values.longDate = inWords(now.date(), regionalFormats).toUtf8();
    values.weekday = QLocale(shownLanguage()).dayName(now.date().dayOfWeek()).toUtf8();
    values.time = regionalFormats.time(now.time()).toUtf8();
    values.fileName = document.displayName().toUtf8();
    // A file that was never saved has no folder; its name is that of its tab.
    if (!document.isNew())
        values.folder = QFileInfo(document.path()).path().toUtf8();
    values.path = document.isNew() ? values.fileName : document.path().toUtf8();
    return values;
}

Filled fill(const QByteArray &text, const Values &values, const QByteArray &selection)
{
    Filled filled;
    qsizetype cursor = -1;
    for (qsizetype place = 0; place < text.size();) {
        const Known *found = nullptr;
        if (text[place] == '%' || text[place] == '<') {
            for (const Known &each : known) {
                if (QByteArrayView(text).sliced(place).startsWith(each.typed))
                    found = &each;
            }
        }
        if (found == nullptr) {
            filled.text += text[place++];
            continue;
        }
        place += qstrlen(found->typed);
        if (const QByteArray *value = valueOf(found->word, values, selection); value != nullptr)
            filled.text += *value;
        else if (cursor < 0)
            cursor = filled.text.size();
    }
    filled.cursor = cursor < 0 ? filled.text.size() : cursor;
    return filled;
}

} // namespace text_words

} // namespace chrono_text
