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

#include "documents/all_styles.h"
#include "documents/theme_changes.h"
#include "settings_pages/settings_page.h"

// --- Version ------------------------------------------------------------
// styles_page.h 0.1.59

// --- Version history ----------------------------------------------------
// v0.1.59: Edit theme: it changes the theme in use
// v0.1.58: Colors and fonts can be changed
// v0.1.57: Initial release

class QSettings;

namespace chrono_text {

class TextStyler;

// Text area › Edit theme: the colors and fonts of every style of the theme in use. Keywords and extensions are grey.
class StylesPage : public SettingsPage
{
    Q_OBJECT

public:
    StylesPage(TextStyler &styler, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    bool canRestoreDefaults() const override;
    QString restoreDefaultsText() const override;

    // Says which theme is changed.
    QLabel *themeLabel() const { return m_theme; }
    QComboBox *languageList() const { return m_languages; }
    QComboBox *styleList() const { return m_styles; }
    ColorChoice *textColor() const { return m_foreground; }
    ColorChoice *backgroundColor() const { return m_background; }
    QComboBox *fontList() const { return m_font; }
    QComboBox *sizeList() const { return m_size; }
    QCheckBox *boldBox() const { return m_bold; }
    QCheckBox *italicBox() const { return m_italic; }
    QCheckBox *underlineBox() const { return m_underline; }
    const std::vector<QCheckBox *> &allStylesBoxes() const { return m_all; }
    QLabel *notice() const { return m_notice; }

    // Opens a language of the theme, by its key; the global styles when the theme doesn't have it.
    void showLanguage(const QString &name);

protected:
    void changeEvent(QEvent *event) override;

private:
    QString themeName() const;
    const TextTheme &theme() { return m_changes.theme(themeName()); }
    const std::vector<ThemeStyle> &styles();
    void fillLanguages();
    void fillStyles();
    void showStyle();
    void showFont(const ThemeStyle &style, bool isDefault);
    void showNotice();
    void showAll();
    // Changes the style on the page, at once in the tabs too.
    void change(const std::function<void(ThemeStyle &)> &one);
    void takeFont();
    void takeSize(const QString &typed);
    void takeBits(int bit, bool isOn);
    void takeAll();
    // Again, with the same language and style when the theme has them.
    void showAgain();

    TextStyler &m_styler;
    QSettings &m_settings;
    ThemeChanges m_changes;
    AllStyles m_savedAll;
    QLabel *m_theme;
    QLabel *m_notice;
    QComboBox *m_languages;
    QComboBox *m_styles;
    ColorChoice *m_foreground;
    ColorChoice *m_background;
    QLabel *m_backgroundNote;
    QComboBox *m_font;
    QComboBox *m_size;
    QCheckBox *m_bold;
    QCheckBox *m_italic;
    QCheckBox *m_underline;
    std::vector<QCheckBox *> m_all;
};

} // namespace chrono_text
