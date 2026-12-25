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

#include "documents/text_look.h"
#include "settings_pages/settings_page.h"

class QSettings;

// --- Version ------------------------------------------------------------
// caret_page.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.80: Word wrap works
// v0.1.66: Import and Export
// v0.0.40: Initial release

namespace chrono_text {

class TextStyler;

// Appearance › Caret and lines.
class CaretPage : public SettingsPage
{
    Q_OBJECT

public:
    CaretPage(TextStyler &styler, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QComboBox *shapeList() const { return m_shape; }
    QCheckBox *blinkBox() const { return m_blinks; }
    QSpinBox *blinkRateBox() const { return m_blinkRate; }
    QCheckBox *lineBox() const { return m_highlightsLine; }
    QCheckBox *wrapBox() const { return m_wraps; }
    QButtonGroup *wrapChoice() const { return m_wrapIndent; }
    QSpinBox *frameWidthBox() const { return m_frameWidth; }

private:
    void use(const CaretLook &look);
    void showFrameWidth();
    void take();  // what the controls show

    TextStyler &m_styler;
    QSettings &m_settings;
    CaretLook m_saved;
    QComboBox *m_shape;
    QCheckBox *m_blinks;
    QSpinBox *m_blinkRate;
    QCheckBox *m_highlightsLine;
    QSpinBox *m_frameWidth;
    QCheckBox *m_wraps;
    QButtonGroup *m_wrapIndent;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
