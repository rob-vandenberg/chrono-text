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

#include "shared/sections_window/c_window_look.h"

#include <QApplication>
#include <QPalette>
#include <QWidget>

#include <utility>

// --- Version ------------------------------------------------------------
// c_window_look.cpp 0.0.29

// --- Version history ----------------------------------------------------
// v0.0.29: Initial release

namespace {

CWindowLook::Parts &partsInUse()
{
    static CWindowLook::Parts parts;
    return parts;
}

} // namespace

void CWindowLook::setParts(Parts parts)
{
    partsInUse() = std::move(parts);
}

int CWindowLook::scaledSize(double size)
{
    return partsInUse().scaledSize ? partsInUse().scaledSize(size) : qRound(size);
}

void CWindowLook::whenScaled(QObject *owner, const std::function<void()> &apply)
{
    if (partsInUse().whenScaled)
        partsInUse().whenScaled(owner, apply);
    else
        apply();
}

QColor CWindowLook::frameColour()
{
    return partsInUse().frameColour ? partsInUse().frameColour() : QApplication::palette().color(QPalette::Mid);
}

QIcon CWindowLook::icon(const QString &name)
{
    return partsInUse().icon ? partsInUse().icon(name) : QIcon();
}

void CWindowLook::keepPlace(QWidget *window, QSettings &settings, const QString &key, QSize first, QSize smallest)
{
    if (partsInUse().keepPlace)
        partsInUse().keepPlace(window, settings, key, first, smallest);
    else
        window->resize(first);
}
