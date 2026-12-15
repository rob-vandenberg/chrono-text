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
// document_tab_bar.h 0.1.54

// --- Version history ----------------------------------------------------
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
    // The tab the mouse points at, on a button of it too; -1 without one.
    int pointedTab() const { return m_pointed; }

signals:
    void pointedTabChanged();
    // Both clicks were on this tab.
    void tabDoubleClicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void tabRemoved(int index) override;
    void tabLayoutChange() override;

private:
    void setPointed(int index);

    TabSettings m_settings;
    int m_pointed = -1;
    QVariant m_pressed;  // the data of the tab the last click was on
};

} // namespace chrono_text
