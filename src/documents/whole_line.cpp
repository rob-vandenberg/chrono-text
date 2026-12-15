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

#include "documents/whole_line.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QRegularExpression>


// --- Version ------------------------------------------------------------
// whole_line.cpp 0.1.43

// --- Version history ----------------------------------------------------
// v0.1.43: Initial release

namespace chrono_text {

namespace whole_line {

namespace {

// Marks a whole line on the clipboard, next to its text; Scintilla does so only on Windows.
const QString lineMarker = QStringLiteral("application/x-chrono-text-line");

bool hasSelection(ScintillaEditBase *textArea)
{
    return textArea->send(SCI_GETSELECTIONEMPTY) == 0;
}

void sendMarked(ScintillaEditBase *textArea, unsigned int message)
{
    const bool isLine = !hasSelection(textArea);
    const QMetaObject::Connection marking = QObject::connect(textArea, &ScintillaEditBase::aboutToCopy, textArea, [isLine](QMimeData *data) {
        if (isLine)
            data->setData(lineMarker, QByteArray("1"));
    });
    textArea->send(message);
    QObject::disconnect(marking);
}

QString lineEndingOf(ScintillaEditBase *textArea)
{
    switch (textArea->send(SCI_GETEOLMODE)) {
    case SC_EOL_CRLF:
        return QStringLiteral("\r\n");
    case SC_EOL_CR:
        return QStringLiteral("\r");
    default:
        return QStringLiteral("\n");
    }
}

} // namespace

void copy(ScintillaEditBase *textArea)
{
    sendMarked(textArea, SCI_COPYALLOWLINE);
}

void cut(ScintillaEditBase *textArea)
{
    sendMarked(textArea, SCI_CUTALLOWLINE);
}

bool paste(ScintillaEditBase *textArea)
{
    const QMimeData *data = QApplication::clipboard()->mimeData();
    if (data == nullptr || !data->hasFormat(lineMarker) || hasSelection(textArea) || textArea->send(SCI_GETSELECTIONS) != 1
        || textArea->send(SCI_GETREADONLY) != 0)
        return false;
    static const QRegularExpression anyLineEnding(QStringLiteral("\r\n|\r|\n"));
    const QByteArray line = data->text().replace(anyLineEnding, lineEndingOf(textArea)).toUtf8();
    const auto caret = textArea->send(SCI_GETCURRENTPOS);
    const auto start = textArea->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(textArea->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret))));
    textArea->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(start), reinterpret_cast<Scintilla::sptr_t>(line.constData()));
    if (caret == start)  // the text area moves a caret further on along by itself
        textArea->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(start + line.size()));
    textArea->send(SCI_SCROLLCARET);
    return true;
}

} // namespace whole_line

} // namespace chrono_text
