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

#include "toolbar/toolbar_look.h"

#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// toolbar_look.cpp 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: Initial release

namespace chrono_text {

namespace {

const QString shownKey = QStringLiteral("toolbar/shown");
const QString largeKey = QStringLiteral("toolbar/large-icons");
const QString styleKey = QStringLiteral("toolbar/icon-style");
const QString partialKey = QStringLiteral("toolbar/partial-coloring");
const QString colorKey = QStringLiteral("toolbar/color");
const QString ownColorKey = QStringLiteral("toolbar/own-color");
const QStringList styles{"fluent", "filled", "standard"};
const QStringList colors{"default", "red", "green", "blue", "purple", "cyan", "olive", "yellow", "accent", "own"};

// The place of a kept word in a list of words; an unknown one gives what the program starts with.
template<typename Choice>
Choice chosen(const QSettings &settings, const QString &key, const QStringList &words, Choice first)
{
    const qsizetype place = words.indexOf(settings.value(key).toString());
    return place < 0 ? first : static_cast<Choice>(place);
}

} // namespace

ToolbarLook keptToolbarLook(const QSettings &settings)
{
    ToolbarLook look;
    look.isShown = settings.value(shownKey, look.isShown).toBool();
    look.isLarge = settings.value(largeKey, look.isLarge).toBool();
    look.style = chosen(settings, styleKey, styles, look.style);
    look.isPartial = settings.value(partialKey, look.isPartial).toBool();
    look.color = chosen(settings, colorKey, colors, look.color);
    if (const auto own = QColor::fromString(settings.value(ownColorKey).toString()); own.isValid())
        look.ownColor = QColor(own.rgb());
    return look;
}

void writeToolbarLook(QSettings &settings, const ToolbarLook &look)
{
    writeToolbarShown(settings, look.isShown);
    settings.setValue(largeKey, look.isLarge);
    settings.setValue(styleKey, styles[static_cast<int>(look.style)]);
    settings.setValue(partialKey, look.isPartial);
    settings.setValue(colorKey, colors[static_cast<int>(look.color)]);
    settings.setValue(ownColorKey, look.ownColor.name());
}

void writeToolbarShown(QSettings &settings, bool isShown)
{
    settings.setValue(shownKey, isShown);
}

} // namespace chrono_text
