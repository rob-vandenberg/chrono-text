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

#include "chrono/sections_window/c_sections_window.h"
#include "theme_editor/edited_theme.h"
#include "theme_editor/theme_target_dialog.h"
#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QComboBox;
class QPushButton;
class QToolButton;

// --- Version ------------------------------------------------------------
// theme_editor_window.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v2.0.196: The Theme Editor asks first for which program a theme is exported
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.2.159: ThemeEditorWindow, before this c_theme_editor.h
// v1.2.155: Exports a theme for this program or for others
// v1.0.133: Uses the Chrono C++ library
// v0.1.68: The list of More... is gone
// v0.1.64: The languages have their names of the Language menu; a new theme says what it is a copy of
// v0.1.63: OK, Apply and Cancel, as in the Settings window
// v0.1.62: The theme at the top right, with New, Rename and Delete; the search finds the names of parts
// v0.1.61: The user's own themes: Save as New Theme, Import, Export and Delete Theme
// v0.1.60: Initial release

class CSettingsButtons;

namespace chrono_text {

class ThemePage;

// The windows that ask for which program a theme is exported, and for its file. The tests put their own in their place.
struct ThemeFileDialogs {
    std::function<std::optional<ThemeTarget>(QWidget *parent)> chooseTarget;  // none: cancelled
    std::function<QString(QWidget *parent, const QString &proposed, ThemeTarget target)> chooseExport;  // empty: cancelled
};

// Settings › Theme Editor...: makes and changes themes. The languages stand in the sidebar, "All languages" first; the theme to
// edit above them. While it is open all tabs show that theme. Save writes it; Cancel undoes everything since the last Save.
class ThemeEditorWindow : public CSectionsWindow
{
    Q_OBJECT

public:
    ThemeEditorWindow(TextStyler &styler, QSettings &settings, QWidget *parent = nullptr);

    EditedTheme &edited() { return m_edited; }
    bool hasChanges() const { return m_edited.hasChanges(); }
    // Whether an import that is not saved yet shows other themes than those of Preferences.
    bool hasImported() const { return m_edited.hasImported(); }
    // Edits these themes from elsewhere, by the names of their files, as changes; `areForTheirModes`: saving them also puts each in use for its mode.
    void showImported(const std::vector<std::pair<QString, LayeredTheme>> &themes, bool areForTheirModes);
    // Opens the page of a language, by its name in the theme files; that of all languages when there is none.
    void showLanguage(const QString &name);
    // The page that is open; null while a search finds nothing.
    ThemePage *currentPage();
    QComboBox *themeList() const { return m_themes; }
    QPushButton *restoreDefaultsButton() const { return m_restoreDefaults; }
    QPushButton *okButton() const;
    QPushButton *applyButton() const;
    QPushButton *cancelButton() const;
    QToolButton *newButton() const { return m_new; }
    QToolButton *renameButton() const { return m_rename; }
    QToolButton *deleteButton() const { return m_delete; }
    QPushButton *importButton() const { return m_import; }
    QPushButton *exportButton() const { return m_export; }
    // Says where a new theme is put in use; hidden else.
    QLabel *newThemeNote() const { return m_newThemeNote; }
    void setFileDialogs(ThemeFileDialogs dialogs) { m_dialogs = std::move(dialogs); }

    // Saves the theme; false, after a message, when that fails.
    bool save();
    // Asks what to do with unsaved changes, and does it; false when the user wants to go on as it was.
    bool settleChanges();
    // Closes the window and forgets every unsaved change, without a question (a factory reset).
    void closeWithoutAsking();

signals:
    // The button Import...: a click on it imports from a file (CImportExport).
    void importAsked();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void addLanguages();
    void addLanguage(const QString &shown, const QString &name);
    // Those of the user, below the others.
    void showUserLanguages();
    void showPage();
    void openTheme(int index);
    void restoreDefaults();
    // Chooses the part that the search found.
    void showFoundPart();
    void makeNewTheme();
    void renameTheme();
    void deleteTheme();
    void exportTheme();
    void showNewTheme(const QString &name);
    void tell(const QString &title, const QString &text);
    QString lastFolder() const;
    void showTexts();
    void showThemes();
    void showButtons();
    void showIcons();

    QSettings &m_settings;
    EditedTheme m_edited;
    ThemeFileDialogs m_dialogs;
    QString m_newTheme;  // made or imported just now, and not in use yet
    QHash<QString, QString> m_fileNames;  // of the languages, in the theme file
    QStringList m_languages;  // for each section, its name in the theme files
    bool m_asksOnClose = true;
    QLabel *m_label;
    QComboBox *m_themes;
    QLabel *m_newThemeNote;
    QToolButton *m_new;
    QToolButton *m_rename;
    QToolButton *m_delete;
    QPushButton *m_restoreDefaults;
    CSettingsButtons *m_buttons;
    QPushButton *m_import;
    QPushButton *m_export;
};

} // namespace chrono_text
