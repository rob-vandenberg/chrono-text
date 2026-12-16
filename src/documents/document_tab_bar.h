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

#include "documents/tab_settings.h"

#include <QTabBar>
#include <QVariant>

// --- Version ------------------------------------------------------------
// document_tab_bar.h 0.1.67

// --- Version history ----------------------------------------------------
// v0.1.67: Nothing follows the mouse any more; the second click of a double click on a tab that got its buttons
// v0.1.54: The tab under the mouse; a double click closes a tab; the bar and the colour of the others can be off
// v0.0.11: Initial release

namespace chrono_text {

// The row of tabs above the text: the current tab carries a coloured bar on top, the others are drawn dimmer.
class DocumentTabBar : public QTabBar
{
    Q_OBJECT

public:
    explicit DocumentTabBar(QWidget *parent = nullptr);

    void setSettings(const TabSettings &settings);
    // Places everything in the tabs again: their icons and buttons have another size.
    void placeTabs();
    // For a press on a button in this tab: whether it is the second click of a double click whose first one chose the tab. That click
    // brought the buttons under the mouse, so it is none on a button.
    bool isSecondClick(int index, const QMouseEvent *event) const;

signals:
    // Both clicks were on this tab.
    void tabDoubleClicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void tabRemoved(int index) override;

private:
    TabSettings m_settings;
    QVariant m_pressed;  // the data of the tab the last click was on,
    QPointF m_pressedAt;  // its place on the screen
    quint64 m_pressedTime = 0;
};

} // namespace chrono_text
