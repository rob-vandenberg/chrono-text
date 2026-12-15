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


#include "documents/document_tab_bar.h"

#include "settings/program_scale.h"
#include "settings/scaled_style.h"
#include "settings/theme.h"

#include <QPainter>
#include <QPalette>

// --- Version ------------------------------------------------------------
// document_tab_bar.cpp 0.0.37

// --- Version history ----------------------------------------------------
// v0.0.37: The tab in front has its own background
// v0.0.11: Initial release

namespace chrono_text {

namespace {

constexpr int barHeight = 3;       // pixels at 100%
constexpr int dimmedAlpha = 90;    // of 255: how much of the window colour lies over a tab that is not current

} // namespace

DocumentTabBar::DocumentTabBar(QWidget *parent)
    : QTabBar(parent)
{
    setMovable(true);
    setDocumentMode(true);
    setExpanding(false);
    setUsesScrollButtons(true);
    setElideMode(Qt::ElideNone);
    setSelectionBehaviorOnRemove(QTabBar::SelectRightTab);
    // The tab in front stands out (the owner, decisions 64 and 65).
    setTabColour(this, [](bool isChosen) {
        if (usesDarkColours())
            return isChosen ? themeColour(ThemeColour::Midlight) : QColor();
        return themeColour(isChosen ? ThemeColour::Base : ThemeColour::Window);
    });
}

void DocumentTabBar::paintEvent(QPaintEvent *event)
{
    QTabBar::paintEvent(event);
    QPainter painter(this);
    QColor dimmed = palette().color(QPalette::Window);
    dimmed.setAlpha(dimmedAlpha);
    for (int index = 0; index < count(); ++index) {
        const QRect tab = tabRect(index);
        if (index == currentIndex())
            painter.fillRect(QRect(tab.left(), tab.top(), tab.width(), scaledSize(barHeight)), palette().color(QPalette::Highlight));
        else
            painter.fillRect(tab, dimmed);
    }
}

} // namespace chrono_text
