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

#include <QCursor>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>

// --- Version ------------------------------------------------------------
// document_tab_bar.cpp 0.1.54

// --- Version history ----------------------------------------------------
// v0.1.54: The tab under the mouse; a double click closes a tab; the bar and the colour of the others can be off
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
    setTabColour(this, [this](bool isSelected) {
        const bool isChosen = isSelected || !m_settings.othersAreDimmed;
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
        if (index == currentIndex() && m_settings.hasBar)
            painter.fillRect(QRect(tab.left(), tab.top(), tab.width(), scaledSize(barHeight)), palette().color(QPalette::Highlight));
        else if (index != currentIndex() && m_settings.othersAreDimmed)
            painter.fillRect(tab, dimmed);
    }
}

void DocumentTabBar::setSettings(const TabSettings &settings)
{
    m_settings = settings;
    update();
}

void DocumentTabBar::setPointed(int index)
{
    if (index == m_pointed)
        return;
    m_pointed = index;
    emit pointedTabChanged();
}

bool DocumentTabBar::event(QEvent *event)
{
    // These come here too while the mouse is on a button of a tab.
    if (event->type() == QEvent::HoverEnter || event->type() == QEvent::HoverMove)
        setPointed(tabAt(static_cast<QHoverEvent *>(event)->position().toPoint()));
    else if (event->type() == QEvent::HoverLeave)
        setPointed(-1);
    return QTabBar::event(event);
}

void DocumentTabBar::tabLayoutChange()
{
    // A tab closed or moved: another one can be under the mouse that stands still.
    if (m_pointed >= 0)
        setPointed(tabAt(mapFromGlobal(QCursor::pos())));
}

void DocumentTabBar::tabRemoved(int index)
{
    QTabBar::tabRemoved(index);
    m_pressed.clear();
}

void DocumentTabBar::mousePressEvent(QMouseEvent *event)
{
    m_pressed = tabData(tabAt(event->position().toPoint()));
    QTabBar::mousePressEvent(event);
}

void DocumentTabBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    // The first click can have been on another tab, which closed and let this one come under the mouse.
    const int index = tabAt(event->position().toPoint());
    const bool isSameTab = index >= 0 && m_pressed.isValid() && tabData(index) == m_pressed;
    QTabBar::mouseDoubleClickEvent(event);
    if (event->button() == Qt::LeftButton && isSameTab)
        emit tabDoubleClicked(index);
}

} // namespace chrono_text
