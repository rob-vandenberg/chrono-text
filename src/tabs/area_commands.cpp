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

#include "tabs/area_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"

#include <Scintilla.h>

#include <QAction>
#include <QSettings>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// area_commands.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v0.2.121: Synchronize Zoom is gone: the zoom is one level for all
// v0.2.83: Initial release

namespace chrono_text {

namespace {

const QString turnKey = QStringLiteral("tabs/areas-turn");
const QString shareKey = QStringLiteral("tabs/areas-share");

} // namespace

AreaCommands::AreaCommands(DocumentTabs *tabs, QSettings *settings, const std::map<Command, QAction *> &actions, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_settings(settings)
    , m_actions(actions)
{
    for (const Command command : {Command::SynchronizeVertical, Command::SynchronizeHorizontal})
        m_actions.at(command)->setCheckable(true);
    if (m_settings != nullptr) {
        m_tabs->setTurn(m_settings->value(turnKey, m_tabs->turn()).toInt());
        m_tabs->setShare(m_settings->value(shareKey, m_tabs->share()).toDouble());
        connect(m_tabs, &DocumentTabs::splitChanged, this, [this] {
            m_settings->setValue(turnKey, m_tabs->turn());
            m_settings->setValue(shareKey, m_tabs->share());
        });
    }
    connect(m_tabs, &DocumentTabs::currentChanged, this, &AreaCommands::follow);
    connect(m_tabs, &DocumentTabs::otherChanged, this, &AreaCommands::follow);
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, &AreaCommands::follow);
    follow();
}

bool AreaCommands::isOn(Command command) const
{
    return m_tabs->isSplit() && m_actions.at(command)->isChecked();
}

void AreaCommands::showUsable()
{
    const bool isSplit = m_tabs->isSplit();
    m_actions.at(Command::MoveToOtherView)->setEnabled(m_tabs->mayMove());
    m_actions.at(Command::CloneToOtherView)->setEnabled(m_tabs->current() != nullptr && !m_tabs->isCloned(m_tabs->current()) && !m_tabs->isFixed(m_tabs->current()));
    m_actions.at(Command::FocusOtherView)->setEnabled(isSplit);
    for (const Command command : {Command::SynchronizeVertical, Command::SynchronizeHorizontal}) {
        m_actions.at(command)->setEnabled(isSplit && !m_isCompared);
        if (m_isCompared)
            m_actions.at(command)->setChecked(true);
        else if (!isSplit)
            m_actions.at(command)->setChecked(false);
    }
}

void AreaCommands::follow()
{
    showUsable();
    bool isOther = false;
    for (int area = 0; area < 2; ++area) {
        ScintillaEditBase *text = m_tabs->isSplit() ? m_tabs->textAreaIn(area) : nullptr;
        QPointer<ScintillaEditBase> &known = m_texts.at(static_cast<std::size_t>(area));
        if (known == text)
            continue;
        isOther = true;
        if (known != nullptr)
            disconnect(known, nullptr, this, nullptr);
        known = text;
        if (text == nullptr)
            continue;
        connect(text, &ScintillaEditBase::updateUi, this, [this, area](Scintilla::Update updated) { scrolled(area, updated); });
    }
    if (isOther)
        measure();
}

void AreaCommands::setCompared(bool isCompared)
{
    if (isCompared == m_isCompared)
        return;
    m_isCompared = isCompared;
    for (const Command command : {Command::SynchronizeVertical, Command::SynchronizeHorizontal}) {
        QAction *action = m_actions.at(command);
        if (isCompared)
            m_ticksBefore[command] = action->isChecked();
        else
            action->setChecked(m_ticksBefore[command]);
    }
    showUsable();
    if (!isCompared)
        measure();
}

void AreaCommands::measure()
{
    if (m_texts[0] == nullptr || m_texts[1] == nullptr)
        return;
    for (const bool isVertical : {true, false}) {
        Axis &axis = isVertical ? m_vertical : m_horizontal;
        axis.last = {placeOf(0, isVertical), placeOf(1, isVertical)};
        axis.apart = axis.last[1] - axis.last[0];
    }
}

// In lines of the screen, or in columns.
long long AreaCommands::placeOf(int area, bool isVertical) const
{
    const ScintillaEditBase *text = m_texts.at(static_cast<std::size_t>(area));
    if (isVertical)
        return text->send(SCI_GETFIRSTVISIBLELINE);
    const auto width = static_cast<double>(std::max<Scintilla::sptr_t>(1, text->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>("0"))));
    return std::llround(static_cast<double>(text->send(SCI_GETXOFFSET)) / width);
}

void AreaCommands::moveTo(int area, bool isVertical, long long place)
{
    const ScintillaEditBase *text = m_texts.at(static_cast<std::size_t>(area));
    const auto wanted = static_cast<Scintilla::uptr_t>(std::max(0LL, place));
    if (isVertical)
        text->send(SCI_SETFIRSTVISIBLELINE, wanted);
    else
        text->send(SCI_SETXOFFSET, wanted * static_cast<Scintilla::uptr_t>(std::max<Scintilla::sptr_t>(1, text->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>("0")))));
}

void AreaCommands::scrolled(int area, Scintilla::Update updated)
{
    if (m_isCompared || m_texts[0] == nullptr || m_texts[1] == nullptr)
        return;
    for (const bool isVertical : {true, false}) {
        if (!Scintilla::FlagSet(updated, isVertical ? Scintilla::Update::VScroll : Scintilla::Update::HScroll)
            || !isOn(isVertical ? Command::SynchronizeVertical : Command::SynchronizeHorizontal))
            continue;
        Axis &axis = isVertical ? m_vertical : m_horizontal;
        const int other = 1 - area;
        const long long here = placeOf(area, isVertical);
        if (here == axis.last.at(static_cast<std::size_t>(area)))
            continue;  // it was moved along
        moveTo(other, isVertical, area == 0 ? here + axis.apart : here - axis.apart);
        axis.last.at(static_cast<std::size_t>(area)) = here;
        axis.last.at(static_cast<std::size_t>(other)) = placeOf(other, isVertical);  // it can't go beyond its ends
    }
}

bool AreaCommands::run(Command command)
{
    switch (command) {
    case Command::MoveToOtherView:
        m_tabs->moveToOther();
        return true;
    case Command::CloneToOtherView:
        m_tabs->cloneToOther();
        return true;
    case Command::FocusOtherView:
        m_tabs->useArea(1 - m_tabs->areaInUse());
        m_tabs->current()->textArea()->setFocus();
        return true;
    case Command::SynchronizeVertical:
    case Command::SynchronizeHorizontal:
        measure();
        return true;
    default:
        return false;
    }
}

} // namespace chrono_text
