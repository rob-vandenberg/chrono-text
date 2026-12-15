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

#include "documents/column_editing.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// column_editing.cpp 0.1.43

// --- Version history ----------------------------------------------------
// v0.1.43: A column can also stay one caret on the moving keys
// v0.0.24: Initial release

namespace chrono_text::column_editing {

namespace {

constexpr const char *staysColumn = "columnStaysColumn";

struct Range {
    Scintilla::sptr_t caret;
    Scintilla::sptr_t caretSpace;
    Scintilla::sptr_t anchor;
    Scintilla::sptr_t anchorSpace;
};

std::vector<Range> ranges(ScintillaEditBase *textArea)
{
    std::vector<Range> result;
    const auto count = textArea->send(SCI_GETSELECTIONS);
    for (Scintilla::sptr_t index = 0; index < count; ++index) {
        const auto n = static_cast<Scintilla::uptr_t>(index);
        result.push_back({textArea->send(SCI_GETSELECTIONNCARET, n), textArea->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, n),
                          textArea->send(SCI_GETSELECTIONNANCHOR, n), textArea->send(SCI_GETSELECTIONNANCHORVIRTUALSPACE, n)});
    }
    return result;
}

// Makes `list` the selections, as stream selections, with `main` the main one.
void select(ScintillaEditBase *textArea, const std::vector<Range> &list, std::size_t main)
{
    textArea->send(SCI_CLEARSELECTIONS);  // also ends a column selection
    for (std::size_t index = 0; index < list.size(); ++index) {
        const Range &range = list[index];
        if (index == 0)
            textArea->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(range.caret), range.anchor);
        else
            textArea->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(range.caret), range.anchor);
        textArea->send(SCI_SETSELECTIONNCARETVIRTUALSPACE, index, range.caretSpace);
        textArea->send(SCI_SETSELECTIONNANCHORVIRTUALSPACE, index, range.anchorSpace);
    }
    textArea->send(SCI_SETMAINSELECTION, main);
}

bool isRectangle(ScintillaEditBase *textArea)
{
    return textArea->send(SCI_SELECTIONISRECTANGLE) != 0;
}

// Turns a column into carets before the keys that would otherwise drop it, and makes Escape leave one caret.
class ColumnKeys : public QObject
{
public:
    explicit ColumnKeys(ScintillaEditBase *textArea)
        : QObject(textArea)
        , m_textArea(textArea)
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != m_textArea || event->type() != QEvent::KeyPress || !isRectangle(m_textArea))
            return false;
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->modifiers().testFlag(Qt::AltModifier))
            return false;  // Alt+Shift extends the column
        switch (key->key()) {
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Home:
        case Qt::Key_End:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Backspace:
            if (!m_textArea->property(staysColumn).toBool())
                splitIntoCarets(m_textArea);
            break;
        case Qt::Key_Escape: {
            const auto caret = m_textArea->send(SCI_GETRECTANGULARSELECTIONCARET);
            m_textArea->send(SCI_CLEARSELECTIONS);
            m_textArea->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(caret), caret);
            return true;
        }
        default:
            break;
        }
        return false;
    }

private:
    ScintillaEditBase *m_textArea;
};

} // namespace

void setUp(ScintillaEditBase *textArea)
{
    textArea->send(SCI_SETRECTANGULARSELECTIONMODIFIER, SCMOD_ALT);
    textArea->send(SCI_SETMOUSESELECTIONRECTANGULARSWITCH, 1);
    textArea->send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION);
    textArea->send(SCI_SETMULTIPLESELECTION, 1);
    textArea->send(SCI_SETADDITIONALSELECTIONTYPING, 1);
    textArea->send(SCI_SETMULTIPASTE, SC_MULTIPASTE_EACH);
    textArea->installEventFilter(new ColumnKeys(textArea));
}

void setBecomesCarets(ScintillaEditBase *textArea, bool becomesCarets)
{
    textArea->setProperty(staysColumn, !becomesCarets);
}

void splitIntoCarets(ScintillaEditBase *textArea)
{
    if (!isRectangle(textArea))
        return;
    const auto main = static_cast<std::size_t>(textArea->send(SCI_GETMAINSELECTION));
    select(textArea, ranges(textArea), main);
}

void replaceEachSelection(ScintillaEditBase *textArea, const std::vector<QByteArray> &texts, bool selectInserted)
{
    std::vector<Range> list = ranges(textArea);
    if (list.size() != texts.size())
        return;
    // Top to bottom by where each selection starts, so the work can go bottom to top without moving the rest.
    std::vector<std::size_t> order(list.size());
    for (std::size_t index = 0; index < order.size(); ++index)
        order[index] = index;
    const auto start = [&list](std::size_t index) {
        const Range &range = list[index];
        return std::min(std::make_pair(range.caret, range.caretSpace), std::make_pair(range.anchor, range.anchorSpace));
    };
    std::sort(order.begin(), order.end(), [&start](std::size_t a, std::size_t b) { return start(a) < start(b); });
    const auto mainIndex = static_cast<std::size_t>(textArea->send(SCI_GETMAINSELECTION));

    std::vector<Range> after(list.size());
    std::vector<Scintilla::sptr_t> inserted(list.size());
    textArea->send(SCI_BEGINUNDOACTION);
    for (auto position = order.rbegin(); position != order.rend(); ++position) {
        const std::size_t index = *position;
        const Range &range = list[index];
        auto [from, fromSpace] = start(index);
        const auto [to, toSpace] = std::max(std::make_pair(range.caret, range.caretSpace), std::make_pair(range.anchor, range.anchorSpace));
        (void)toSpace;
        if (fromSpace > 0) {
            // A row shorter than the column: spaces up to it first.
            const QByteArray spaces(static_cast<qsizetype>(fromSpace), ' ');
            textArea->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(from), reinterpret_cast<Scintilla::sptr_t>(spaces.constData()));
            from += fromSpace;
        }
        const Scintilla::sptr_t end = fromSpace > 0 ? from : to;
        const QByteArray &text = texts[index];
        textArea->send(SCI_SETTARGETRANGE, static_cast<Scintilla::uptr_t>(from), end);
        textArea->send(SCI_REPLACETARGET, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
        after[index] = {from + text.size(), 0, selectInserted ? from : from + text.size(), 0};
        // A selection in virtual space held no characters; one in the text held `to - from`.
        inserted[index] = fromSpace + text.size() - (fromSpace > 0 ? 0 : to - from);
    }
    textArea->send(SCI_ENDUNDOACTION);
    // The rows below each one moved by what was inserted above them.
    for (std::size_t later = 0; later < order.size(); ++later) {
        Scintilla::sptr_t shift = 0;
        for (std::size_t earlier = 0; earlier < later; ++earlier)
            shift += inserted[order[earlier]];
        after[order[later]].caret += shift;
        after[order[later]].anchor += shift;
    }
    select(textArea, after, mainIndex);
}

void deleteForward(ScintillaEditBase *textArea)
{
    std::vector<Range> list = ranges(textArea);
    const bool allCarets = std::all_of(list.begin(), list.end(), [](const Range &range) {
        return range.caret == range.anchor && range.caretSpace == range.anchorSpace;
    });
    if (list.size() < 2 || !allCarets || textArea->send(SCI_GETREADONLY) != 0) {
        textArea->send(SCI_CLEAR);
        return;
    }
    std::vector<std::size_t> order(list.size());
    for (std::size_t index = 0; index < order.size(); ++index)
        order[index] = index;
    std::sort(order.begin(), order.end(), [&list](std::size_t a, std::size_t b) {
        return std::make_pair(list[a].caret, list[a].caretSpace) < std::make_pair(list[b].caret, list[b].caretSpace);
    });
    const auto mainIndex = static_cast<std::size_t>(textArea->send(SCI_GETMAINSELECTION));
    std::vector<Scintilla::sptr_t> changed(list.size());
    textArea->send(SCI_BEGINUNDOACTION);
    for (auto position = order.rbegin(); position != order.rend(); ++position) {
        Range &range = list[*position];
        Scintilla::sptr_t caret = range.caret;
        if (range.caretSpace > 0) {
            const QByteArray spaces(static_cast<qsizetype>(range.caretSpace), ' ');
            textArea->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(caret), reinterpret_cast<Scintilla::sptr_t>(spaces.constData()));
            caret += range.caretSpace;
        }
        // The next character, where a line ending of CR LF counts as one.
        const auto next = textArea->send(SCI_POSITIONAFTER, static_cast<Scintilla::uptr_t>(caret));
        if (next > caret)
            textArea->send(SCI_DELETERANGE, static_cast<Scintilla::uptr_t>(caret), next - caret);
        changed[*position] = range.caretSpace - (next - caret);
        range = {caret, 0, caret, 0};
    }
    textArea->send(SCI_ENDUNDOACTION);
    for (std::size_t later = 0; later < order.size(); ++later) {
        Scintilla::sptr_t shift = 0;
        for (std::size_t earlier = 0; earlier < later; ++earlier)
            shift += changed[order[earlier]];
        list[order[later]].caret += shift;
        list[order[later]].anchor += shift;
    }
    select(textArea, list, mainIndex);
}

void paste(ScintillaEditBase *textArea)
{
    const auto count = textArea->send(SCI_GETSELECTIONS);
    if (count > 1 && textArea->send(SCI_GETREADONLY) == 0) {
        const QMimeData *data = QApplication::clipboard()->mimeData();
        if (data != nullptr && data->hasText()) {
            QStringList lines = data->text().split(QRegularExpression(QStringLiteral("\r\n|\r|\n")));
            if (lines.size() > 1 && lines.last().isEmpty())
                lines.removeLast();  // the line ending after the last line
            if (lines.size() == count) {
                std::vector<QByteArray> texts;
                for (const QString &line : lines)
                    texts.push_back(line.toUtf8());
                replaceEachSelection(textArea, texts, false);
                return;
            }
        }
    }
    textArea->send(SCI_PASTE);
}

} // namespace chrono_text::column_editing
