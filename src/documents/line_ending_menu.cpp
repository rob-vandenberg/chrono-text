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

#include "documents/line_ending_menu.h"

#include "keyboard_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// line_ending_menu.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: A file without write permission can be changed here; only saving it fails
// v0.1.46: Gives its menu
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.23: Initial release

namespace chrono_text {

namespace {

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

LineEndingMenu::LineEndingMenu(QMenuBar *menuBar, DocumentTabs *tabs)
    : QObject(menuBar)
    , m_tabs(tabs)
{
    const std::map<QString, int> modes{
        {QStringLiteral("Windows (CR LF)"), SC_EOL_CRLF},
        {QStringLiteral("Unix (LF)"), SC_EOL_LF},
        {QStringLiteral("Macintosh (CR)"), SC_EOL_CR},
    };
    std::vector<QAction *> actions;
    for (QAction *top : menuBar->actions()) {
        if (top->menu() != nullptr && top->menu()->menuAction()->data().toString() == QStringLiteral("&Edit"))
            collectActions(top->menu(), actions);
    }
    for (QAction *action : actions) {
        const auto found = modes.find(action->data().toString());
        if (found == modes.end() || m_convert.count(found->second) != 0)
            continue;
        const int mode = found->second;
        m_convert[mode] = action;
        m_menu = qobject_cast<QMenu *>(action->parent());
        markWorking(action);
        connect(action, &QAction::triggered, this, [this, mode] { convert(m_tabs->current(), mode); });
    }
    connect(m_tabs, &DocumentTabs::currentChanged, this, &LineEndingMenu::showEnabled);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &LineEndingMenu::showEnabled);
    showEnabled();
}

QAction *LineEndingMenu::convertAction(int mode) const
{
    const auto found = m_convert.find(mode);
    return found == m_convert.end() ? nullptr : found->second;
}

void LineEndingMenu::convert(Document *document, int mode)
{
    if (document == nullptr || !document->mayChange())
        return;
    // Scintilla converts the whole text as one undo step; the line ending itself is not part of the undo history.
    document->textArea()->send(SCI_CONVERTEOLS, static_cast<Scintilla::uptr_t>(mode));
    document->setLineEnding(mode);
}

void LineEndingMenu::showEnabled()
{
    const Document *document = m_tabs->current();
    const int current = document == nullptr ? -1 : document->lineEnding();
    for (const auto &[mode, action] : m_convert)
        action->setEnabled(document != nullptr && mode != current);
}

} // namespace chrono_text
