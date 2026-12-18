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

#include "marks/mark_commands.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "marks/marker.h"
#include "search/match_background.h"
#include "settings/color_square.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QEvent>

#include <optional>

// --- Version ------------------------------------------------------------
// mark_commands.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.101: A mark whose color is switched off in the theme
// v0.2.94: Initial release

namespace chrono_text {

namespace {

using text_search::Range;

// Which of the commands with a color in a row this one is, from 1 on; 0: none of them.
int colorOf(Command command, Command first, int count = text_marks::colors)
{
    const int number = static_cast<int>(command) - static_cast<int>(first) + 1;
    return number >= 1 && number <= count ? number : 0;
}

// The word at the caret; empty without one.
Range wordAtCaret(ScintillaEditBase *area)
{
    const auto caret = static_cast<Scintilla::uptr_t>(text_search::selection(area).start);
    return {area->send(SCI_WORDSTARTPOSITION, caret, 1), area->send(SCI_WORDENDPOSITION, caret, 1)};
}

} // namespace

MarkCommands::MarkCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_actions(actions)
    , m_marker(new Marker(this))
{
    connect(m_parts.styler, &TextStyler::themeChanged, this, &MarkCommands::takeColors);
    whenScaled(m_parts.tabs, [this] { takeColors(); });
    takeColors();
    const auto clearResult = [this] { m_parts.showResult(QString()); };
    connect(m_marker, &Marker::finished, this, clearResult);
    connect(m_marker, &Marker::interrupted, this, clearResult);
    connect(m_marker, &Marker::stopped, this, [this] { m_parts.showResult(tr("Mark: stopped")); });
}

void MarkCommands::takeColors()
{
    const text_marks::Palette before = m_palette;
    for (int kind = 1; kind <= text_marks::kinds; ++kind) {
        const QString part = kind == text_marks::ofFind ? QStringLiteral("Find Mark Style") : QStringLiteral("Mark Style %1").arg(kind);
        const QColor color = MatchBackground::colourIn(*m_parts.styler, part);
        m_palette.at(static_cast<std::size_t>(kind - 1)) = color.isValid() ? color.red() | (color.green() << 8) | (color.blue() << 16) : text_marks::noColor;
        const QIcon icon = colorSquare(color);
        const auto give = [this, &icon, kind](Command first) { m_actions.at(static_cast<Command>(static_cast<int>(first) + kind - 1))->setIcon(icon); };
        for (const Command first : {Command::JumpUpToColor1, Command::JumpDownToColor1, Command::CopyColor1})
            give(first);
        if (kind != text_marks::ofFind) {
            for (const Command first : {Command::MarkAllInColor1, Command::MarkOneInColor1, Command::ClearColor1})
                give(first);
        }
    }
    if (m_palette == before)
        return;
    for (const Document *document : m_parts.tabs->documents())
        text_marks::recolor(document->textArea(), m_palette);
}

bool MarkCommands::run(Command command)
{
    if (command < Command::MarkAllInColor1 || command > Command::CopyAllColors)
        return false;
    Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return true;
    const std::vector<int> everyColor{1, 2, 3, 4, 5};
    if (const int color = colorOf(command, Command::MarkAllInColor1); color != 0)
        markAll(color);
    else if (const int one = colorOf(command, Command::MarkOneInColor1); one != 0)
        markOne(one);
    else if (const int cleared = colorOf(command, Command::ClearColor1); cleared != 0)
        clear({cleared});
    else if (command == Command::ClearAllColors)
        clear(everyColor);
    else if (const int up = colorOf(command, Command::JumpUpToColor1, text_marks::kinds); up != 0)
        jump(up, true);
    else if (const int down = colorOf(command, Command::JumpDownToColor1, text_marks::kinds); down != 0)
        jump(down, false);
    else if (const int copied = colorOf(command, Command::CopyColor1, text_marks::kinds); copied != 0)
        text_marks::copy(document->textArea(), {copied});
    else
        text_marks::copy(document->textArea(), everyColor);
    return true;
}

void MarkCommands::markAll(int color)
{
    Document *document = m_parts.tabs->current();
    ScintillaEditBase *area = document->textArea();
    const bool isSelection = text_search::hasSelection(area);
    const Range wanted = isSelection ? text_search::selection(area) : wordAtCaret(area);
    if (wanted.start >= wanted.end)
        return;
    const HighlightRules rules = m_parts.rules();
    SearchOptions options;
    options.text = text_search::textOf(area, wanted);
    options.matchesCase = rules.marksMatchCase;
    // A selection that isn't a whole word would never be found as one.
    options.isWholeWord = rules.marksWholeWords && area->send(SCI_ISRANGEWORD, static_cast<Scintilla::uptr_t>(wanted.start), wanted.end) != 0;
    m_marker->start(document, {.query = text_search::queryFor(options), .ranges = {{0, area->send(SCI_GETLENGTH)}}, .kind = color, .palette = m_palette});
    if (m_marker->isMarking())
        m_parts.showResult(tr("Mark: marking... Esc stops it."));
}

void MarkCommands::markOne(int color)
{
    Document *document = m_parts.tabs->current();
    ScintillaEditBase *area = document->textArea();
    const std::vector<Range> parts = text_search::hasSelection(area) ? text_search::selections(area) : std::vector<Range>{wordAtCaret(area)};
    for (const Range &part : parts)
        text_marks::add(area, color, part, m_palette);
    emit document->marksChanged();
}

void MarkCommands::clear(const std::vector<int> &kinds)
{
    m_marker->stop();
    Document *document = m_parts.tabs->current();
    for (const int kind : kinds)
        text_marks::clear(document->textArea(), kind, {}, m_palette);
    emit document->marksChanged();
}

void MarkCommands::jump(int kind, bool isBackward)
{
    ScintillaEditBase *area = m_parts.tabs->current()->textArea();
    const Range selected = text_search::selection(area);
    m_parts.showResult(QString());
    std::optional<Range> piece = text_marks::next(area, kind, isBackward ? selected.start : selected.end, isBackward);
    const bool isAround = !piece.has_value();
    if (isAround)
        piece = text_marks::next(area, kind, isBackward ? area->send(SCI_GETLENGTH) : 0, isBackward);
    if (!piece)
        return;
    text_search::select(area, *piece);
    if (isAround)
        m_parts.showResult(tr("Wrap around"));
}

} // namespace chrono_text
