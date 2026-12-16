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

#include "view/view_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_editing.h"
#include "documents/text_styler.h"
#include "view/folding.h"
#include "view/hidden_lines.h"

#include <QAction>
#include <QSettings>

// --- Version ------------------------------------------------------------
// view_commands.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Initial release

namespace chrono_text {

namespace {

constexpr int foldLevels = 8;

int orderOf(Command command, Command first)
{
    return static_cast<int>(command) - static_cast<int>(first);
}

} // namespace

ViewCommands::ViewCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_actions(actions)
{
    for (const Command command : {Command::ShowSpaces, Command::ShowLineEndings, Command::ShowNonPrinting, Command::ShowControl, Command::ShowAllCharacters,
                                  Command::ShowIndentGuides, Command::ShowWrapSigns, Command::WordWrap})
        m_actions.at(command)->setCheckable(true);
    connect(m_parts.tabs, &DocumentTabs::documentAdded, this, &ViewCommands::add);
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &ViewCommands::showTicks);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &ViewCommands::showTicks);
    connect(m_parts.styler, &TextStyler::lookChanged, this, &ViewCommands::showTicks);
    for (Document *document : m_parts.tabs->documents())
        add(document);
    showTicks();
}

void ViewCommands::add(Document *document)
{
    // A tab of last time has its own.
    if (!document->wrapsLines().has_value())
        document->setWrapsLines(m_parts.styler->look().caret.wrapsNewTabs);
}

void ViewCommands::showTicks()
{
    const ShownSymbols &symbols = m_parts.styler->look().symbols;
    const Document *document = m_parts.tabs->current();
    const auto tick = [this](Command command, bool isOn) { m_actions.at(command)->setChecked(isOn); };
    tick(Command::ShowSpaces, symbols.hasSpacesAndTabs);
    tick(Command::ShowLineEndings, symbols.hasLineEndings);
    tick(Command::ShowNonPrinting, symbols.hasNonPrinting);
    tick(Command::ShowControl, symbols.hasControl);
    tick(Command::ShowAllCharacters, symbols.hasAll());
    tick(Command::ShowIndentGuides, symbols.hasIndentGuides);
    tick(Command::ShowWrapSigns, symbols.hasWrapSigns);
    tick(Command::WordWrap, document != nullptr && document->wrapsLines().value_or(false));
}

bool ViewCommands::run(Command command)
{
    Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return false;
    if (command == Command::WordWrap) {
        document->setWrapsLines(!document->wrapsLines().value_or(false));
        showTicks();
        return true;
    }
    if (command == Command::HideLines) {
        HiddenLines::of(document->textArea())->hideSelected();
        return true;
    }
    return runSymbols(command) || runFolding(command);
}

bool ViewCommands::runSymbols(Command command)
{
    TextLook look = m_parts.styler->look();
    ShownSymbols &symbols = look.symbols;
    const auto turn = [](bool &value) { value = !value; };
    switch (command) {
    case Command::ShowSpaces:
        turn(symbols.hasSpacesAndTabs);
        break;
    case Command::ShowLineEndings:
        turn(symbols.hasLineEndings);
        break;
    case Command::ShowNonPrinting:
        turn(symbols.hasNonPrinting);
        break;
    case Command::ShowControl:
        turn(symbols.hasControl);
        break;
    case Command::ShowAllCharacters:
        symbols.setAll(!symbols.hasAll());
        break;
    case Command::ShowIndentGuides:
        turn(symbols.hasIndentGuides);
        break;
    case Command::ShowWrapSigns:
        turn(symbols.hasWrapSigns);
        break;
    default:
        return false;
    }
    m_parts.styler->setLook(look);
    if (m_parts.settings != nullptr)
        keepShownSymbols(*m_parts.settings, look.symbols);
    showTicks();
    return true;
}

bool ViewCommands::runFolding(Command command)
{
    ScintillaEditBase *area = m_parts.tabs->current()->textArea();
    const bool isSwitch = m_parts.editing->typing().foldCommandsSwitch;
    switch (command) {
    case Command::FoldAll:
        folding::all(area, folding::Action::Fold, isSwitch);
        return true;
    case Command::UnfoldAll:
        folding::all(area, folding::Action::Unfold, isSwitch);
        return true;
    case Command::FoldCurrent:
        folding::current(area, folding::Action::Fold, isSwitch);
        return true;
    case Command::UnfoldCurrent:
        folding::current(area, folding::Action::Unfold, isSwitch);
        return true;
    default:
        break;
    }
    for (const auto &[first, action] : {std::pair(Command::FoldLevel1, folding::Action::Fold), std::pair(Command::UnfoldLevel1, folding::Action::Unfold)}) {
        if (const int order = orderOf(command, first); order >= 0 && order < foldLevels) {
            folding::level(area, order + 1, action, isSwitch);
            return true;
        }
    }
    return false;
}

} // namespace chrono_text
