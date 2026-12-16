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

#include "shared/sections_window/pages/c_general_section.h"

#include <QObject>
#include <QPointer>

#include <vector>

class CSettingsPart;
class CSettingsWindow;
class MainWindow;
class QSettings;

// --- Version ------------------------------------------------------------
// preferences.h 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: Toolbar Settings opens the page
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.66: Export and Import of the settings
// v0.1.60: Opens the Theme Editor
// v0.0.32: The text of the factory reset warning
// v0.0.29: Initial release

namespace chrono_text {

class Appearance;
enum class Theme;
class CThemeEditor;

// Settings › Preferences...: opens the Settings window with Chrono Text's sections, and hands the program's language,
// theme and UI scaling to its General section. Settings › Theme Editor... opens the Theme Editor.
class Preferences : public QObject, public CGeneralProgram
{
    Q_OBJECT

public:
    Preferences(MainWindow &mainWindow, Appearance &appearance, QSettings &settings);

    // Opens the Settings window, or brings the open one to the front.
    void open();
    // Settings › Search, at the search engine.
    void openSearchEngine();
    void openToolbarSettings();
    // The open Settings window; null when none is.
    CSettingsWindow *window() const;
    // The same for the Theme Editor, which opens at the language of the current tab.
    void openThemeEditor();
    CThemeEditor *themeEditor() const;

    QList<Language> languages() const override;
    QString language() const override;
    QString defaultLanguage() const override;
    void setLanguage(const QString &code) override;
    Theme theme() const override;
    void setTheme(Theme theme) override;
    int scale() const override;
    void setScale(int percent) override;
    void save() override;
    void write(QSettings &settings) const override;
    Values read(const QSettings &settings) const override;
    QString factoryResetText() const override;
    // Deletes the settings file only: the open tabs and their unsaved changes come back after the restart.
    void factoryReset() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static Theme themeOf(chrono_text::Theme theme);
    // What Export and Import take along besides the pages.
    void addParts();
    // An import shows other themes, which an open Theme Editor would hide: it closes, after its question about unsaved changes.
    bool closeThemeEditor();
    // The Theme Editor works on the files of the themes: imported ones are saved first, after a question.
    bool settleImportedThemes();

    MainWindow &m_mainWindow;
    Appearance &m_appearance;
    QSettings &m_settings;
    QPointer<CSettingsWindow> m_window;
    QPointer<CThemeEditor> m_themeEditor;
    std::vector<const CSettingsPart *> m_themeParts;  // of the open Settings window
    bool m_resetting = false;
};

} // namespace chrono_text
