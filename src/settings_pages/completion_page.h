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

#include "completion/completion_rules.h"
#include "settings_pages/settings_page.h"

#include <array>
#include <vector>


// --- Version ------------------------------------------------------------
// completion_page.h 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: The settings work
// v0.1.44: The name Auto-Completion
// v0.1.43: Initial release

namespace chrono_text {

class AutoCompletion;

// Editing › Auto-Completion: the list at the caret, the parameters of a function, and what closes automatically.
class CompletionPage : public SettingsPage
{
    Q_OBJECT

public:
    CompletionPage(AutoCompletion &completion, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    // In the order of the page: Suggest words, Ignore numbers, Short list, Insert with Tab, Insert with Enter, Show a function's parameters.
    const std::array<QCheckBox *, 6> &typingBoxes() const { return m_typing; }
    QButtonGroup *kindChoice() const { return m_kind; }
    QSpinBox *fromField() const { return m_from; }
    // ( [ { " ' and html/xml tags.
    const std::array<QCheckBox *, 6> &closingBoxes() const { return m_closing; }
    const std::vector<PairFields> &pairFields() const { return m_pairs; }

private:
    void use(const CompletionRules &rules);
    void take();  // what the controls show

    AutoCompletion &m_completion;
    QSettings &m_settings;
    CompletionRules m_saved;
    std::array<QCheckBox *, 6> m_typing{};
    QButtonGroup *m_kind;
    QSpinBox *m_from;
    std::array<QCheckBox *, 6> m_closing{};
    std::vector<PairFields> m_pairs;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
