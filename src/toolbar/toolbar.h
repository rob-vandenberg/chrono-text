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

#include "menu_table.h"
#include "toolbar/accent_color.h"
#include "toolbar/toolbar_look.h"

#include <QToolBar>

#include <map>
#include <vector>

class QToolButton;

// --- Version ------------------------------------------------------------
// toolbar.h 1.0.144

// --- Version history ----------------------------------------------------
// v1.0.144: chosenColor: the color of the icons
// v0.2.87: Initial release

namespace chrono_text {

class ToolbarButton;
class ToolbarRow;

// The toolbar under the menu bar. Its buttons never take the keyboard. Those it has no room for are in the menu of a button at its end.
class Toolbar : public QToolBar
{
    Q_OBJECT

public:
    Toolbar(const std::map<Command, QAction *> &actions, QSettings *settings, QWidget *window);

    const ToolbarLook &look() const { return m_look; }
    void setLook(const ToolbarLook &look);
    // The color the icons have now: the named one, the desktop's accent color, the own color, or with Default the color of the text.
    QColor chosenColor() const;
    void keepLook();
    // Off: it doesn't show, whatever the setting says.
    void setAllowed(bool isAllowed);

    const std::vector<ToolbarButton *> &buttons() const;
    // The button for those that don't fit, with its menu.
    QToolButton *moreButton() const;
    QMenu *menu() const { return m_menu; }

signals:
    // "Show the toolbar" in its menu: kept already.
    void shownChosen();
    // "Toolbar Settings..."
    void settingsAsked();
    // A button did its work.
    void used();

protected:
    void changeEvent(QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void showLook();
    void showIcons();

    QSettings *m_settings;
    ToolbarLook m_look;
    bool m_isAllowed = true;
    ToolbarRow *m_row;
    QMenu *m_menu;
    QAction *m_shownItem;
    AccentColor *m_accent = nullptr;  // from the first time it is the chosen color
};

} // namespace chrono_text
