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

#include "settings_pages/settings_page.h"
#include "view/shown_symbols.h"

// --- Version ------------------------------------------------------------
// special_characters_page.h 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: The settings work
// v0.0.40: Initial release

namespace chrono_text {

class TextStyler;

// Text area › Special characters: how the symbols of View › Show Symbol look.
class SpecialCharactersPage : public SettingsPage
{
    Q_OBJECT

public:
    SpecialCharactersPage(TextStyler &styler, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QButtonGroup *endingsChoice() const { return m_endings; }
    QCheckBox *endingsColorBox() const { return m_endingsColor; }
    QButtonGroup *othersChoice() const { return m_others; }
    QCheckBox *othersColorBox() const { return m_othersColor; }
    QCheckBox *sameBox() const { return m_same; }

private:
    void use(const SymbolsLook &look);
    void take();  // what the controls show

    TextStyler &m_styler;
    QSettings &m_settings;
    SymbolsLook m_saved;
    QButtonGroup *m_endings;
    QCheckBox *m_endingsColor;
    QButtonGroup *m_others;
    QCheckBox *m_othersColor;
    QCheckBox *m_same;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
