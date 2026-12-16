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

#include "toolbar_icon.h"

#include <QApplication>
#include <QPalette>

// --- Version ------------------------------------------------------------
// toolbar_icon.cpp 0.2.99

// --- Version history ----------------------------------------------------
// v0.2.99: An icon for a background of its own
// v0.0.6: Copied from Chrono IP Scanner 0.0.3

namespace chrono_text {

QIcon toolbarIcon(const QString& name)
{
    return toolbarIconOn(QApplication::palette().color(QPalette::Window), name);
}

QIcon toolbarIconOn(const QColor& background, const QString& name, const QColor& chosen)
{
    const auto fileOn = [&name](const QColor& color) {
        return QStringLiteral(":/art/icons-%1/%2.svg").arg(color.lightness() < 128 ? QStringLiteral("dark") : QStringLiteral("light"), name);
    };
    QIcon icon(fileOn(background));
    if (chosen.isValid())
        icon.addFile(fileOn(chosen), {}, QIcon::Selected);
    return icon;
}

} // namespace chrono_text
