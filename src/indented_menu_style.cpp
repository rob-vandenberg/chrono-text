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

#include "indented_menu_style.h"

#include <QAction>
#include <QMenu>
#include <QStyle>
#include <QStyleOptionMenuItem>

// --- Version ------------------------------------------------------------
// indented_menu_style.cpp 0.0.6

// --- Version history ----------------------------------------------------
// v0.0.6: Copied from Chrono IP Scanner 1.2.98

namespace chrono_text {

namespace {

constexpr const char* indentedProperty = "chrono-indented";

} // namespace

bool indentedMenuItem(const QStyle& style, const QStyleOption* option, const QWidget* widget,
                      QStyleOptionMenuItem* moved)
{
    const auto* menu = qobject_cast<const QMenu*>(widget);
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (menu == nullptr || item == nullptr) {
        return false;
    }
    const QAction* action = menu->actionAt(item->rect.center());
    const int level = action != nullptr ? action->property(indentedProperty).toInt() : 0;
    if (level <= 0) {
        return false;
    }
    const int step = style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, widget)
                     + style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, widget);
    *moved = *item;
    moved->rect.setLeft(moved->rect.left() + level * step);
    return true;
}

void indentMenuItem(QAction* action, int level)
{
    action->setProperty(indentedProperty, level);
}

} // namespace chrono_text
