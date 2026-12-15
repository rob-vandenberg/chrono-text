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

#include "documents/text_styler.h"
#include "shared/sections_window/c_settings_section.h"

#include <QString>

class QComboBox;
class QSettings;

// --- Version ------------------------------------------------------------
// appearance_section.h 0.0.32

// --- Version history ----------------------------------------------------
// v0.0.32: Initial release

namespace chrono_text {

// The themes the settings keep for light and dark mode; the defaults when there are none.
ModeThemes keptModeThemes(const QSettings *settings);

// The Appearance section of the Settings window: how the text in the editor looks, never the program's own windows.
class AppearanceSection : public CSettingsSection
{
    Q_OBJECT

public:
    AppearanceSection(TextStyler &styler, QSettings &settings, QWidget *parent = nullptr);

    QString title() const override;
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;

    QComboBox *lightList() const;
    QComboBox *darkList() const;

protected:
    void changeEvent(QEvent *event) override;

private:
    void use(const ModeThemes &themes);
    void showTexts();

    TextStyler &m_styler;
    QSettings &m_settings;
    ModeThemes m_saved;
    QComboBox *m_light;
    QComboBox *m_dark;
};

} // namespace chrono_text
