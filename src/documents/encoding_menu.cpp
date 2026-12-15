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


#include "documents/encoding_menu.h"

#include "keyboard_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encoding_commands.h"
#include "documents/encodings.h"

#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QMenuBar>

// --- Version ------------------------------------------------------------
// encoding_menu.cpp 0.1.46

// --- Version history ----------------------------------------------------
// v0.1.46: Gives its menu
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.14: Initial release

namespace chrono_text {

namespace {

const QString convertPrefix = QStringLiteral("Convert to ");

void collectActions(QMenu *menu, std::vector<QAction *> &into)
{
    for (QAction *action : menu->actions()) {
        if (action->menu() != nullptr)
            collectActions(action->menu(), into);
        else
            into.push_back(action);
    }
}

} // namespace

EncodingMenu::EncodingMenu(QMenuBar *menuBar, DocumentTabs *tabs, EncodingCommands *commands)
    : QObject(menuBar)
    , m_tabs(tabs)
    , m_group(new QActionGroup(this))
{
    m_group->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
    QStringList chosen{encodings::ansi, encodings::utf8, encodings::utf8Bom, encodings::utf16BeBom, encodings::utf16LeBom};
    chosen += encodings::characterSets();
    std::vector<QAction *> actions;
    for (QAction *top : menuBar->actions()) {
        if (top->menu() != nullptr)
            collectActions(top->menu(), actions);
        if (top->data().toString() == QStringLiteral("E&ncoding"))
            m_menu = top->menu();
    }
    // The menu builder keeps each item's untranslated text as its data.
    for (QAction *action : actions) {
        const QString source = action->data().toString();
        if (source.startsWith(convertPrefix) && chosen.contains(source.mid(convertPrefix.size()))) {
            const QString encoding = source.mid(convertPrefix.size());
            m_convert[encoding] = action;
            action->setEnabled(true);
            markWorking(action);
            connect(action, &QAction::triggered, this, [this, commands, encoding] { commands->convertTo(m_tabs->current(), encoding); });
        } else if (chosen.contains(source) && m_choose.count(source) == 0) {
            m_choose[source] = action;
            action->setEnabled(true);
            markWorking(action);
            action->setCheckable(true);
            m_group->addAction(action);
            connect(action, &QAction::triggered, this, [this, commands, source] {
                commands->choose(m_tabs->current(), source);
                showMark();  // a cancelled choice puts the mark back
            });
        }
    }
    connect(m_tabs, &DocumentTabs::currentChanged, this, &EncodingMenu::showMark);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &EncodingMenu::showMark);
    showMark();
}

QAction *EncodingMenu::chooseAction(const QString &encoding) const
{
    const auto found = m_choose.find(encoding);
    return found == m_choose.end() ? nullptr : found->second;
}

QAction *EncodingMenu::convertAction(const QString &encoding) const
{
    const auto found = m_convert.find(encoding);
    return found == m_convert.end() ? nullptr : found->second;
}

void EncodingMenu::showMark()
{
    const Document *document = m_tabs->current();
    const QString encoding = document == nullptr ? QString() : document->encoding();
    for (const auto &[name, action] : m_choose)
        action->setChecked(name == encoding);  // UTF-16 without a BOM has no item: then none is marked
}

} // namespace chrono_text
