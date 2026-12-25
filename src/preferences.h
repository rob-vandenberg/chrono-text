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

#include "chrono/look/theme.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/pages/c_general_section.h"

#include <QHash>
#include <QObject>
#include <QPointer>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

class CSettingsPart;
class CShortcutsWindow;
class CSectionsWindow;
class CSettingsWindow;
class MainWindow;
class QSettings;

// --- Version ------------------------------------------------------------
// preferences.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.162: Comment: the window is called Preferences
// v1.2.159: The Theme Editor is ThemeEditorWindow
// v1.0.135: Check for updates in General: the main window's updater
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: Edit Macros is a window like the others
// v0.2.108: Opens Edit Macros
// v0.2.97: Import and Export of the menu File; each window has files of its own
// v0.2.96: Keyboard Shortcuts is a window of its own
// v0.2.87: Toolbar Settings opens the page
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.66: Export and Import of the settings
// v0.1.60: Opens the Theme Editor
// v0.0.32: The text of the factory reset warning
// v0.0.29: Initial release

namespace chrono_text {

class Appearance;
class ThemeEditorWindow;
class EditMacrosWindow;
class CustomColorsPart;
class ImportAndExport;
struct ColorChoices;
struct ImportedColors;

// Settings › Preferences...: opens the Preferences window with Chrono Text's sections, and hands the program's language,
// theme and UI scaling to its General section. Settings › Keyboard Shortcuts... and Settings › Theme Editor... open their own windows.
class Preferences : public QObject, public CGeneralProgram
{
    Q_OBJECT

public:
    Preferences(MainWindow &mainWindow, Appearance &appearance, QSettings &settings);
    ~Preferences() override;

    // Opens the Preferences window, or brings the open one to the front. False when the Theme Editor has an import that the user wants to go on with
    // first.
    bool open();
    // Preferences › Search, at the search engine.
    void openSearchEngine();
    void openToolbarSettings();
    // The open Preferences window; null when none is.
    CSettingsWindow *window() const;
    // The same for Settings › Keyboard Shortcuts....
    void openShortcuts();
    // The same for Macro › Edit Macros....
    void openMacros();
    EditMacrosWindow *macrosWindow() const;
    CShortcutsWindow *shortcutsWindow() const;
    // The same for the Theme Editor, which opens at the language of the current tab.
    void openThemeEditor();
    ThemeEditorWindow *themeEditor() const;

    // File › Import... and File › Export....
    ImportAndExport &importAndExport() { return *m_importAndExport; }

    QList<Language> languages() const override;
    QString language() const override;
    QString defaultLanguage() const override;
    void setLanguage(const QString &code) override;
    Theme theme() const override;
    void setTheme(Theme theme) override;
    CustomTheme customTheme() const override;
    bool isCustomThemeNew() const override;
    void putBackCustomTheme() override;
    int scale() const override;
    void setScale(int percent) override;
    void save() override;
    void write(QSettings &settings) const override;
    Values read(const QSettings &settings) const override;
    QString factoryResetText() const override;
    // Deletes the settings file only: the open tabs and their unsaved changes come back after the restart.
    void factoryReset() override;
    bool exportFirst(QWidget *parent) override;
    CUpdater *updater() const override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static Theme themeOf(chrono_text::Theme theme);
    // The second: its parts about themes, for settleImported().
    std::pair<CSettingsWindow *, std::vector<const CSettingsPart *>> makeWindow();
    CShortcutsWindow *makeShortcuts();
    // What Export and Import take along besides the pages. Returns those about themes.
    std::vector<const CSettingsPart *> addParts(CSettingsWindow &window);
    // What a file for Import in the Preferences window has, for that window.
    CImportedSettings readFile(const QString &path, ColorChoices choices, CSettingsWindow &window, CustomColorsPart &customColors) const;
    // The settings in use with these colors in their place.
    static CImportedSettings withColors(const ImportedColors &colors, const CSettingsWindow &window, CustomColorsPart &customColors);
    // Opens the Preferences window with the imported colors, as changes that are not saved.
    void showImported(const ImportedColors &colors);
    void giveUiColors(ThemeEditorWindow &editor);
    // An import shows other themes, which the Theme Editor would hide: it closes, after its question about unsaved changes.
    bool closeThemeEditor();
    // Asks about the unsaved changes in every open window, before File › Import... puts others in their place.
    bool settleAll();
    // The window works on what Import brought: that is saved first, after a question. False when the user doesn't want to.
    bool settleImported(const std::vector<const CSettingsPart *> &parts, const QString &question);
    // The keys to the search field and the sections, and those of the UI scaling, are the user's, and a change counts at once.
    void giveKeys(CSectionsWindow &window, const std::function<void(int direction)> &stepScale);

    MainWindow &m_mainWindow;
    Appearance &m_appearance;
    QSettings &m_settings;
    QPointer<CSettingsWindow> m_window;
    QPointer<CShortcutsWindow> m_shortcuts;
    QPointer<ThemeEditorWindow> m_themeEditor;
    QPointer<EditMacrosWindow> m_macros;
    QHash<CSettingsWindow *, CustomColorsPart *> m_customColors;  // of each window there is
    chrono_text::Theme m_beforeImport{};  // the theme before the Theme Editor imported UI colors
    std::vector<const CSettingsPart *> m_themeParts;  // of the open Preferences window
    std::unique_ptr<ImportAndExport> m_importAndExport;
    bool m_resetting = false;
};

} // namespace chrono_text
