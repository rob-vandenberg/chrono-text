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

#include "edit_commands/insert_text.h"

#include "custom_texts/text_words.h"
#include "documents/column_editing.h"
#include "documents/document.h"
#include "documents/encodings.h"
#include "language_switch.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QMimeData>

#include <vector>

// --- Version ------------------------------------------------------------
// insert_text.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.77: A file without write permission can be changed here; only saving it fails
// v0.2.76: Initial release

namespace chrono_text {

namespace {

// The first character that the encoding doesn't have.
QString firstUnknown(const QByteArray &text, const QString &encoding)
{
    for (const char32_t character : QString::fromUtf8(text).toStdU32String()) {
        const QString one = QString::fromUcs4(&character, 1);
        if (!encodings::canHold(one.toUtf8(), encoding))
            return one;
    }
    return {};
}

} // namespace

QByteArray lineEndingOf(const Document &document)
{
    switch (document.lineEnding()) {
    case SC_EOL_CRLF:
        return "\r\n";
    case SC_EOL_CR:
        return "\r";
    default:
        return "\n";
    }
}

QString insertProblem(const Document &document, const QByteArray &text)
{
    if (encodings::canHold(text, document.encoding()))
        return {};
    return QCoreApplication::translate("InsertText", "Can't insert this text: the encoding %1 doesn't have the character \"%2\".")
        .arg(encodings::shortName(document.encoding()), firstUnknown(text, document.encoding()));
}

QString insertAtCarets(const Document &document, const QByteArray &text)
{
    if (text.isEmpty() || !document.mayChange())
        return {};
    if (const QString problem = insertProblem(document, text); !problem.isEmpty())
        return problem;
    ScintillaEditBase *area = document.textArea();
    column_editing::splitIntoCarets(area);  // each row of a column gets it
    column_editing::replaceEachSelection(area, std::vector<QByteArray>(static_cast<std::size_t>(area->send(SCI_GETSELECTIONS)), text), false);
    area->send(SCI_SCROLLCARET);
    area->send(SCI_CHOOSECARETX);
    return {};
}

QString dateAndTime(const QDateTime &moment, const CRegionalFormats &regionalFormats, bool isLong, bool isTimeFirst)
{
    const QString date = isLong ? text_words::inWords(moment.date(), regionalFormats) : regionalFormats.date(moment.date());
    const QString time = regionalFormats.time(moment.time());
    return isTimeFirst ? time + u' ' + date : date + u' ' + time;
}

QString dateAndTime(const QDateTime &moment, const QString &format)
{
    return format.isEmpty() ? QString() : QLocale(shownLanguage()).toString(moment, format);
}

QByteArray htmlSource(const QMimeData *data)
{
    if (data == nullptr || !data->hasHtml())
        return {};
    QString source = data->html();
    while (source.endsWith(QChar(u'\0')))
        source.chop(1);
    return source.toUtf8();
}

QByteArray rtfSource(const QMimeData *data)
{
    if (data == nullptr)
        return {};
    for (const char *kind : {"text/rtf", "application/rtf", "text/richtext"}) {
        QByteArray source = data->data(QLatin1String(kind));
        while (source.endsWith('\0'))
            source.chop(1);
        if (!source.isEmpty())
            return QString::fromLatin1(source).toUtf8();  // RTF is written in ASCII
    }
    return {};
}

} // namespace chrono_text
