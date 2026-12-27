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

#include "user_folders.h"
#include "application_setup.h"
#include "completion/auto_completion.h"
#include "completion/completion_list.h"
#include "completion/parameter_box.h"
#include "editor_themes/derived_styles.h"
#include "documents/file_commands.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "editor_themes/own_parts.h"
#include "documents/text_styler.h"
#include "editor_themes/theme_export.h"
#include "editor_themes/theme_folder.h"
#include "highlights/text_links.h"
#include "main_window.h"
#include "marks/mark_commands.h"
#include "marks/text_marks.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/theme_choice_page.h"
#include "theme_editor/theme_editor_window.h"
#include "theme_editor/style_names.h"
#include "theme_editor/theme_name_dialog.h"
#include "theme_editor/theme_page.h"
#include "theme_editor/theme_sample.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include "chrono/import_export/export_file.h"

#include <QAbstractButton>
#include <QScrollBar>
#include <QListView>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTimer>
#include <QToolTip>
#include <QtTest>

#include <functional>
#include <memory>
#include <vector>
// --- Version ------------------------------------------------------------
// theme_editor_fixture.h 2.0.196

// --- Version history ----------------------------------------------------
// v2.0.196: The Theme Editor asks first for which program a theme is exported
// v2.0.187: One import and one export for every Chrono program
// v1.2.172: Also runs on Windows
// v1.2.160: Files with clear names and places
// v1.2.159: The Theme Editor is ThemeEditorWindow
// v1.2.156: A theme file is compared without the version of the program that wrote it
// v1.2.155: A color whose box is off is ticked before another one is chosen
// v1.0.133: Uses the Chrono C++ library
// v0.2.103: Initial release (before this version in test_theme_editor.cpp)

using namespace chrono_text;

// The program with an open Theme Editor, for its tests: the user's folder is a temporary one.
class ThemeEditorFixture : public QObject
{
protected:
    static void setUpProgram();
    void start();
    void finish();

    ThemeEditorWindow *window() const { return m_preferences->themeEditor(); }
    ThemePage *page() const { return window()->currentPage(); }
    QString folder() const { return m_folder->filePath(CONFIG_ROOT "chrono-text/"); }
    QByteArray read(const QString &file) const;
    void write(const QString &file, const QByteArray &bytes) const;
    // A theme file, but for the version of the program that wrote it.
    static QString withoutVersion(const QByteArray &theme);
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    int styled(int message, int style) const { return static_cast<int>(area()->send(message, static_cast<Scintilla::uptr_t>(style))); }
    void open();
    // Runs `action` while each step answers the window that comes next; no other window may come.
    static void during(const std::vector<std::function<void(QWidget *asked)>> &steps, const std::function<void()> &action);
    // Chooses a part in the list, by its plain name.
    void choose(const QString &part) const;
    void press(const QPoint &place) const;
    // The middle of the first place of a word in the sample.
    QPoint placeOf(const QByteArray &word) const;
    QString heading() const { return page()->partList()->currentText(); }
    void reopen();
    // What the window that asks for files gives.
    void choosesFiles(const QStringList &imports, const QString &exported = {}) const;
    // Presses Import... of the Theme Editor, or another button. When a file can bring more than one part, `parts` are ticked in the window that asks;
    // without any it doesn't come. `answers` are the buttons of what comes after it. Gives the texts of those.
    QString imports(const QList<chrono::FilePart> &parts, const QStringList &answers = {}, QAbstractButton *button = nullptr) const;
    // Types a name in the window that asks for one and presses its button; gives the sentence there when it stays, and closes it.
    QString name(const QString &typed, const std::function<void()> &action, bool isCopy = false) const;
    // Chooses the theme to edit.
    void edit(const QString &theme) const;
    // Ticks its box first when that is off.
    void choose(ColorChoice *choice, const QColor &color) const;
    // Presses a button of the message that comes, and gives its text.
    QString answer(const QString &button, const std::function<void()> &action) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

constexpr int red = 0x0000FF;  // as Scintilla has it
constexpr int cppWord = 5;     // SCE_C_WORD
const QString keywords = QStringLiteral("Keywords");
