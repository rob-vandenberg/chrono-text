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

#include "editor_themes/vs_code_theme.h"

#include <QJsonValue>

#include <utility>

// --- Version ------------------------------------------------------------
// vs_code_colors.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

// The colors that VS Code shows with a theme: those of its file, and for each one that it lacks VS Code's own default for that kind of theme, which
// can follow another color as it is in this theme.
class VsCodeColors
{
public:
    explicit VsCodeColors(VsCodeTheme theme)
        : m_theme(std::move(theme))
    {
    }

    // Nothing where VS Code shows nothing. It can have an opacity.
    std::optional<QColor> color(const QString &name) const;
    // The first of these that gives a color. "=35% NAME": with that part of its opacity, for what VS Code draws as a frame and this program as a
    // background.
    std::optional<QColor> first(const QStringList &names) const;

private:
    std::optional<QColor> valueOf(const QJsonValue &rule) const;

    VsCodeTheme m_theme;
};

} // namespace chrono_text
