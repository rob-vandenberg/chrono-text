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

#include "documents/document.h"
#include "menu_table.h"
#include "tabs/tab_menu.h"

#include <QColor>
#include <QObject>

#include <array>
#include <map>

class QAction;
class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// tab_commands.h 0.2.84

// --- Version history ----------------------------------------------------
// v0.2.84: Tells that the colors changed
// v0.2.82: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;
class TabPreview;
class TabSwitcher;
class TextStyler;

// View › Tab and the menu of a tab, and the colors that the theme has for the tabs.
class TabCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        TextStyler *styler;
        QSettings *settings;  // may be null
        QWidget *window;
    };
    TabCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent);

    bool run(Command command);
    const std::array<QColor, Document::tabColors> &colors() const { return m_colors; }
    TabSwitcher *switcher() const { return m_switcher; }
    TabPreview *preview() const { return m_preview; }
    // Of the current tab, or of several.
    void openMenu(const QPoint &place, std::optional<SeveralTabs> several = std::nullopt);

signals:
    void colorsChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void takeColors();

    Parts m_parts;
    const std::map<Command, QAction *> &m_actions;
    std::array<QColor, Document::tabColors> m_colors;
    TabSwitcher *m_switcher;
    TabPreview *m_preview;
};

} // namespace chrono_text
