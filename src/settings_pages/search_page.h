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

#include "search/find_settings.h"
#include "settings_pages/settings_page.h"

class QSettings;

// --- Version ------------------------------------------------------------
// search_page.h 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

class Finder;

// Search: how Find starts and what it shows; Find in Files and Search on Internet are grey until they exist.
class SearchPage : public SettingsPage
{
    Q_OBJECT

public:
    SearchPage(Finder &finder, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;

    QCheckBox *selectionBox() const { return m_selection; }
    QCheckBox *wordBox() const { return m_word; }
    QSpinBox *longestBox() const { return m_longest; }
    QSpinBox *searchInBox() const { return m_searchIn; }
    QCheckBox *monospacedBox() const { return m_monospaced; }
    QCheckBox *matchesBox() const { return m_matches; }

private:
    void use(const FindSettings &find);
    void take();

    Finder &m_finder;
    QSettings &m_settings;
    FindSettings m_saved;
    QCheckBox *m_selection;
    QCheckBox *m_word;
    QSpinBox *m_longest;
    QSpinBox *m_searchIn;
    QCheckBox *m_monospaced;
    QCheckBox *m_matches;
    bool m_isShowing = false;  // the page itself sets its controls
};

} // namespace chrono_text
