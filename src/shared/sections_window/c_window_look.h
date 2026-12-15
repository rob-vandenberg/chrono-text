// SPDX-License-Identifier: AGPL-3.0-only
//
// CWindowLook, what a Chrono program hands to its windows with sections.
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

#include <QColor>
#include <QIcon>
#include <QSize>
#include <QString>

#include <functional>

class QObject;
class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// c_window_look.h 0.0.29

// --- Version history ----------------------------------------------------
// v0.0.29: Initial release

// The parts of a program its windows with sections need: its UI scaling, its frame colour, its icons and the way it
// keeps the size and place of a window. A program hands them in once, before the first such window; without them a
// window is drawn at 100%, without icons, and keeps no place.
class CWindowLook
{
public:
    struct Parts {
        // A size at 100% as it is at the UI scaling in use.
        std::function<int(double size)> scaledSize;
        // Runs `apply` now and at every change of the UI scaling, for as long as `owner` lives.
        std::function<void(QObject *owner, const std::function<void()> &apply)> whenScaled;
        std::function<QColor()> frameColour;
        // The program's icon of this name ("ok", "cancel"), in the colours of the theme in use.
        std::function<QIcon(const QString &name)> icon;
        // Remembers the window's size and place under `key`; the sizes are at 100%.
        std::function<void(QWidget *window, QSettings &settings, const QString &key, QSize first, QSize smallest)> keepPlace;
    };

    static void setParts(Parts parts);

    static int scaledSize(double size);
    static void whenScaled(QObject *owner, const std::function<void()> &apply);
    static QColor frameColour();
    static QIcon icon(const QString &name);
    static void keepPlace(QWidget *window, QSettings &settings, const QString &key, QSize first, QSize smallest);
};
