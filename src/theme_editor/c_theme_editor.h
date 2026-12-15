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

#include "shared/sections_window/c_sections_window.h"
#include "theme_editor/edited_theme.h"

class QComboBox;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_theme_editor.h 0.1.60

// --- Version history ----------------------------------------------------
// v0.1.60: Initial release

namespace chrono_text {

class ThemePage;

// Settings › Theme Editor...: makes and changes themes. The languages stand in the sidebar, "All languages" first; the theme to
// edit above them. While it is open all tabs show that theme. Save writes it; Cancel undoes everything since the last Save.
class CThemeEditor : public CSectionsWindow
{
    Q_OBJECT

public:
    CThemeEditor(TextStyler &styler, QSettings &settings, QWidget *parent = nullptr);

    EditedTheme &edited() { return m_edited; }
    bool hasChanges() const { return m_edited.hasChanges(); }
    // Opens the page of a language, by its name in the theme files; that of all languages when there is none.
    void showLanguage(const QString &name);
    // The page that is open; null while a search finds nothing.
    ThemePage *currentPage();
    QComboBox *themeList() const { return m_themes; }
    QPushButton *restoreDefaultsButton() const { return m_restoreDefaults; }
    QPushButton *saveButton() const { return m_save; }
    QPushButton *cancelButton() const { return m_cancel; }

    // Saves the theme; false, after a message, when that fails.
    bool save();
    // Asks what to do with unsaved changes, and does it; false when the user wants to go on as it was.
    bool settleChanges();
    // Closes the window and forgets every unsaved change, without a question (a factory reset).
    void closeWithoutAsking();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void addLanguages();
    void showPage();
    void openTheme(int index);
    void restoreDefaults();
    void showTexts();
    void showThemes();
    void showButtons();
    void showIcons();

    EditedTheme m_edited;
    QStringList m_languages;  // for each section, its name in the theme files
    bool m_isListOpen = false;
    bool m_asksOnClose = true;
    QLabel *m_label;
    QComboBox *m_themes;
    QPushButton *m_restoreDefaults;
    QPushButton *m_save;
    QPushButton *m_cancel;
};

} // namespace chrono_text
