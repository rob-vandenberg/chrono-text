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

#include "shared/sections_window/c_settings_part.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QVariant>

#include <optional>

// --- Version ------------------------------------------------------------
// shortcuts_part.h 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: Initial release

namespace chrono_text {

// The keyboard shortcuts and the custom texts in the file of Export and Import. The window Keyboard Shortcuts is closed during an import, and after
// one it opens once the Settings window has saved, so the two never change the same keys without knowing it.
class ShortcutsPart : public CSettingsPart
{
public:
    explicit ShortcutsPart(CShortcutProgram &program)
        : m_program(program)
    {
    }

    bool hasChanges() const override { return m_before && !(*m_before == inUse()); }
    void save() override;
    void revert() override;
    void write(QSettings &settings) const override { m_program.write(settings); }
    void load(const QSettings &settings) override;

private:
    struct Shortcuts {
        CShortcutProgram::Keys keys;
        QVariant own;

        bool operator==(const Shortcuts &) const = default;
    };

    Shortcuts inUse() const;

    CShortcutProgram &m_program;
    std::optional<Shortcuts> m_before;  // since an import that is not saved yet
};

} // namespace chrono_text
