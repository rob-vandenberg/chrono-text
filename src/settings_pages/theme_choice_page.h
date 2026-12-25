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

#include "documents/text_font.h"
#include "documents/text_styler.h"
#include "chrono/sections_window/c_scale_slider.h"
#include "settings_pages/settings_page.h"

#include <QVariantMap>
#include <QString>

#include <optional>

class QComboBox;
class QSettings;

// --- Version ------------------------------------------------------------
// theme_choice_page.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.160: Files with clear names and places
// v1.2.155: The names of the themes in a settings file of before
// v1.0.148: Line spacing; showFontFields
// v1.0.147: Font size is a number field
// v1.0.133: Uses the Chrono C++ library
// v0.2.122: Text area scaling has the slider of User-interface scaling
// v0.2.121: The group Text area scaling, under the font group
// v0.2.116: The font group works at once; the list of fonts is a FontFamilyList, with Only monospaced
// v0.2.115: Font family, Font size, Line height and whether themes may override them
// v0.2.101: The color of selected text is chosen in the Theme Editor
// v0.2.97: An import says which theme it doesn't find
// v0.1.66: Import and Export
// v0.1.62: A theme that gets another name
// v0.1.61: The lists follow the themes there are
// v0.1.60: Says that the Theme Editor is open
// v0.0.40: The page Colors, a sub-section of Appearance; the color of selected text
// v0.0.32: Initial release

class QCheckBox;
class QSpinBox;

namespace chrono_text {

class FontFamilyList;

// The themes the settings keep for each mode; the defaults when there are none.
ModeThemes keptModeThemes(const QSettings *settings);
void keepModeThemes(QSettings &settings, const ModeThemes &themes);
// The setting with the theme of a mode.
const QString &themeKeyOf(TextMode mode);
// In the settings of a file of Export: the themes by the names that their files have now.
void nameThemeFiles(QVariantMap &values);
// A theme that is gone is no longer kept: its mode has its default theme again.
void forgetTheme(QSettings &settings, const QString &name);
// A kept theme that has another name now.
void renameKeptTheme(QSettings &settings, const QString &from, const QString &to);

// Text area › Theme: the themes of the text area.
class ThemeChoicePage : public SettingsPage
{
    Q_OBJECT

public:
    ThemeChoicePage(TextStyler &styler, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    QString importNote() const override;
    int importNoteSettings() const override { return static_cast<int>(m_missing.size()); }
    void load(const QSettings &settings) override;

    QComboBox *lightList() const;
    QComboBox *darkList() const;
    QComboBox *highContrastLightList() const { return m_highContrastLight; }
    QComboBox *highContrastDarkList() const { return m_highContrastDark; }
    QComboBox *familyList() const { return m_family; }
    QSpinBox *sizeBox() const { return m_size; }
    QSpinBox *lineSpacingBox() const { return m_lineSpacing; }
    QCheckBox *themesDecideBox() const { return m_themesDecide; }
    QCheckBox *onlyMonospacedBox() const { return m_onlyMonospaced; }
    CScaleSlider *scalingSlider() const { return m_scaling; }
    // Says that the tabs show another theme now, that of the Theme Editor.
    QLabel *editorNote() const { return m_editorNote; }

protected:
    void changeEvent(QEvent *event) override;

private:
    void use(const ModeThemes &themes);
    void setSelectionColor(bool isOn);
    void fillLists();
    void showTexts();
    void addFontGroup();
    // Shows it, and the tabs have it at once.
    void showFont(const TextFont &font);
    // Each field shows the value in use: grey with that of the theme where the theme sets it while themes decide, else Settings' own.
    void showFontFields();
    void takeFont();
    void addScalingGroup();
    // Shows it, and the tabs have it at once, as when the user chose it.
    void showLevel(int level);
    // Only on the slider and its value.
    void showOnSlider(int level);

    TextStyler &m_styler;
    QSettings &m_settings;
    ModeThemes m_saved;
    // Whether selected text has the color of the theme is chosen in the Theme Editor; an import can bring it too. This is what was there before one.
    std::optional<bool> m_selectionBefore;
    QLabel *m_editorNote;
    QStringList m_missing;  // the themes that an import names and that aren't there
    QComboBox *m_light;
    QComboBox *m_dark;
    QComboBox *m_highContrastLight;
    QComboBox *m_highContrastDark;
    TextFont m_shown;  // in the tabs at once
    TextFont m_savedFont;  // until Apply or OK
    QComboBox *m_family;
    FontFamilyList *m_families;
    QCheckBox *m_onlyMonospaced;
    QSpinBox *m_size;
    QSpinBox *m_lineSpacing;
    QCheckBox *m_themesDecide;
    CScaleSlider *m_scaling;
    int m_savedLevel = 0;  // until Apply or OK
    bool m_isSliding = false;
};

} // namespace chrono_text
