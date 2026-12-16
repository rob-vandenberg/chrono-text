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

#include "settings_pages/shortcuts_part.h"

// --- Version ------------------------------------------------------------
// shortcuts_part.cpp 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: Initial release

namespace chrono_text {

ShortcutsPart::Shortcuts ShortcutsPart::inUse() const
{
    Shortcuts shortcuts{{}, m_program.ownActions()};
    for (const CShortcutProgram::Action &action : m_program.actions())
        shortcuts.keys.insert(action.id, m_program.keys(action.id));
    return shortcuts;
}

void ShortcutsPart::load(const QSettings &settings)
{
    if (!m_before)
        m_before = inUse();
    m_program.load(settings);
    // The same ones are no import to save or take back: the window Keyboard Shortcuts may open and change them.
    if (*m_before == inUse())
        m_before.reset();
}

void ShortcutsPart::save()
{
    if (m_before)
        m_program.saveKeys();
    m_before.reset();
}

void ShortcutsPart::revert()
{
    if (!m_before)
        return;
    m_program.setOwnActions(m_before->own);
    m_program.setKeys(m_before->keys);
    m_before.reset();
}

} // namespace chrono_text
