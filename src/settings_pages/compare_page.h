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

#include "compare/compare_settings.h"
#include "settings_pages/settings_page.h"

// --- Version ------------------------------------------------------------
// compare_page.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

class CompareCommands;

// Preferences › Compare.
class ComparePage : public SettingsPage
{
    Q_OBJECT

public:
    ComparePage(CompareCommands &compare, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QButtonGroup *firstChoice() const { return m_first; }
    QButtonGroup *placeChoice() const { return m_place; }
    QButtonGroup *tabChoice() const { return m_tab; }
    QCheckBox *encodingsBox() const { return m_encodings; }
    QCheckBox *wrapBox() const { return m_wrap; }
    QCheckBox *againBox() const { return m_again; }
    QCheckBox *compactBox() const { return m_compact; }

private:
    void use(const CompareSettings &compare);
    void take();  // what the controls show

    CompareCommands &m_compare;
    QSettings &m_settings;
    CompareSettings m_saved;
    QButtonGroup *m_first;
    QButtonGroup *m_place;
    QButtonGroup *m_tab;
    QCheckBox *m_encodings;
    QCheckBox *m_wrap;
    QCheckBox *m_again;
    QCheckBox *m_compact;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
