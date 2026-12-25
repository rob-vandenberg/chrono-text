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

#include "chrono/look/colour_table.h"
#include "chrono/sections_window/c_settings_part.h"

#include <optional>
#include <utility>

// --- Version ------------------------------------------------------------
// custom_colors_part.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

class Appearance;

// The colors that an import brings for the theme Custom. The Preferences window shows them with the other imported settings; General saves them or puts
// the former ones back, with the choice of the theme. No file of Export has them.
class CustomColorsPart : public CSettingsPart
{
public:
    static const QString key;
    static const QString isNew;

    explicit CustomColorsPart(Appearance &appearance) : m_appearance(appearance) {}

    // For the next load() of settings with the key.
    void offer(std::optional<chrono::ColourTable> colors) { m_offered = std::move(colors); }

    bool hasChanges() const override;  // imported and not saved yet
    void save() override {}
    void revert() override {}
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;
    bool isExported() const override { return false; }

private:
    Appearance &m_appearance;
    std::optional<chrono::ColourTable> m_offered;
};

} // namespace chrono_text
