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

#include "chrono/sections_window/c_settings_part.h"

#include <QSettings>

#include <functional>
#include <optional>
#include <utility>

// --- Version ------------------------------------------------------------
// kept_part.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.0.133: Uses the Chrono C++ library
// v0.1.66: Initial release

namespace chrono_text {

// Settings without a page of their own in Settings, such as those a window remembers: they are exported, and an import puts other ones in use, which
// count for good when the Preferences window saves.
template <typename Values>
class KeptPart : public CSettingsPart
{
public:
    struct Ways {
        std::function<Values(const QSettings *)> kept;
        std::function<void(QSettings &, const Values &)> keep;
        // Puts them in use; null when they are read at every use.
        std::function<void(const Values &)> show;
        // Those in use; null when they are always the kept ones, but for an import.
        std::function<Values()> shown;
    };

    KeptPart(QSettings &settings, Ways ways)
        : m_settings(settings)
        , m_ways(std::move(ways))
    {
    }

    bool hasChanges() const override { return m_before && !(*m_before == shown()); }
    void save() override
    {
        if (m_before)
            m_ways.keep(m_settings, shown());
        m_before.reset();
    }
    void revert() override
    {
        if (!m_before)
            return;
        // What showed the imported ones can have kept them too.
        m_ways.keep(m_settings, *m_before);
        if (m_ways.show)
            m_ways.show(*m_before);
        m_before.reset();
    }
    void write(QSettings &settings) const override { m_ways.keep(settings, shown()); }
    void load(const QSettings &settings) override
    {
        if (!m_before)
            m_before = shown();
        m_imported = m_ways.kept(&settings);
        if (m_ways.show)
            m_ways.show(m_imported);
    }

private:
    Values shown() const
    {
        if (m_ways.shown)
            return m_ways.shown();
        return m_before ? m_imported : m_ways.kept(&m_settings);
    }

    QSettings &m_settings;
    Ways m_ways;
    std::optional<Values> m_before;  // since an import that is not saved yet
    Values m_imported{};
};

} // namespace chrono_text
