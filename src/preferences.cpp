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

#include "preferences.h"

#include "documents/text_styler.h"
#include "documents/text_theme.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings_pages/appearance_pages.h"
#include "settings_pages/editing_pages.h"
#include "settings_pages/files_pages.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/printing_page.h"
#include "settings_pages/search_page.h"
#include "settings_pages/window_pages.h"
#include "shared/program_restart/c_program_restart.h"
#include "shared/sections_window/c_settings_window.h"
#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "shared/sections_window/pages/c_localization_section.h"
#include "theme_editor/c_theme_editor.h"

#include <QApplication>
#include <QEvent>
#include <QLocale>
#include <QSettings>
#include <QShortcut>

// --- Version ------------------------------------------------------------
// preferences.cpp 0.1.64

// --- Version history ----------------------------------------------------
// v0.1.64: Delete All Settings names the own keywords and extensions
// v0.1.60: Opens the Theme Editor
// v0.1.58: A factory reset deletes the changes to the themes too
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.53: Preferences... brings back a minimized Settings window
// v0.1.52: The warning of the factory reset names the custom texts
// v0.1.45: The section Search
// v0.1.43: The section Editing; the Localization settings count in the program
// v0.0.40: Appearance in sub-sections
// v0.0.37: The keys of the UI scaling work in the Settings window
// v0.0.36: Keyboard shortcuts in sub-sections; the keys of the Settings window
// v0.0.33: The Localization section
// v0.0.32: The Appearance section; the text of the factory reset warning
// v0.0.31: The Keyboard shortcuts section
// v0.0.30: The languages come from Appearance
// v0.0.29: Initial release

namespace chrono_text {

Preferences::Preferences(MainWindow &mainWindow, Appearance &appearance, QSettings &settings)
    : QObject(&mainWindow)
    , m_mainWindow(mainWindow)
    , m_appearance(appearance)
    , m_settings(settings)
{
    connect(&m_mainWindow, &MainWindow::preferencesAsked, this, &Preferences::open);
    connect(&m_mainWindow, &MainWindow::themeEditorAsked, this, &Preferences::openThemeEditor);
    m_mainWindow.installEventFilter(this);
}

void Preferences::openThemeEditor()
{
    if (m_themeEditor == nullptr) {
        TextStyler &styler = *m_mainWindow.textStyler();
        m_themeEditor = new CThemeEditor(styler, m_settings, &m_mainWindow);
        m_themeEditor->setAttribute(Qt::WA_DeleteOnClose);
        m_themeEditor->showLanguage(styler.currentLanguage());
        // The keys to the search field and the sections, as in the Settings window.
        KeyboardCommands &commands = m_mainWindow.keyboardCommands();
        const auto takeKeys = [editor = m_themeEditor.data(), &commands] { editor->setKeys(commands.settingsWindowKeys()); };
        connect(&commands, &KeyboardCommands::keysChanged, m_themeEditor, takeKeys);
        takeKeys();
    }
    m_themeEditor->setWindowState(m_themeEditor->windowState() & ~Qt::WindowMinimized);
    m_themeEditor->show();
    m_themeEditor->raise();
    m_themeEditor->activateWindow();
}

CThemeEditor *Preferences::themeEditor() const
{
    return m_themeEditor;
}

void Preferences::open()
{
    if (m_window == nullptr) {
        constexpr QSize firstSize(840, 600);
        m_window = new CSettingsWindow(QStringLiteral("Chrono Text"), &m_settings, firstSize, &m_mainWindow);
        m_window->setAttribute(Qt::WA_DeleteOnClose);
        auto *general = new CGeneralSection(*this);
        m_window->addSection(general);
        // Numbers are used everywhere, dates and times in the custom texts; the other groups change nothing yet.
        using Group = CLocalization::Group;
        m_window->addSection(new CLocalizationSection(
            {Group::Date, Group::Time, Group::Numbers, Group::FirstDay, Group::Measurement, Group::Temperature}, m_settings,
            [this](const CLocalization &localization) { m_mainWindow.setLocalization(localization); }));
        addAppearancePages(*m_window, *m_mainWindow.textStyler(), m_settings);
        addEditingPages(*m_window, *m_mainWindow.textEditing(), m_settings);
        addWindowPages(*m_window, m_mainWindow, m_settings);
        addFilesPages(*m_window, m_mainWindow, m_settings);
        m_window->addSection(new SearchPage(*m_mainWindow.finder(), m_settings));
        m_window->addSection(new LanguagesPage(m_mainWindow, m_settings));
        m_window->addSection(new PrintingPage);
        KeyboardCommands &commands = m_mainWindow.keyboardCommands();
        CKeyboardShortcutsSection::addTo(*m_window, commands);
        // A key changed there works in this window at once.
        const auto scaleKey = [window = m_window.data(), general](int direction) {
            auto *shortcut = new QShortcut(window);
            connect(shortcut, &QShortcut::activated, general, [general, direction] { general->stepScale(direction); });
            return shortcut;
        };
        const auto takeKeys = [window = m_window.data(), &commands, larger = scaleKey(1), smaller = scaleKey(-1), standard = scaleKey(0)] {
            window->setKeys(commands.settingsWindowKeys());
            const KeyboardCommands::ScaleKeys scaling = commands.settingsWindowScaleKeys();
            larger->setKeys(scaling.larger);
            smaller->setKeys(scaling.smaller);
            standard->setKeys(scaling.standard);
        };
        connect(&commands, &KeyboardCommands::keysChanged, m_window, takeKeys);
        takeKeys();
    }
    m_window->setWindowState(m_window->windowState() & ~Qt::WindowMinimized);
    m_window->show();
    m_window->raise();
    m_window->activateWindow();
}

CSettingsWindow *Preferences::window() const
{
    return m_window;
}

QList<CGeneralProgram::Language> Preferences::languages() const
{
    QList<Language> carried;
    for (const Appearance::Language &language : Appearance::languages())
        carried.append({language.code, language.name});
    return carried;
}

QString Preferences::language() const
{
    return m_appearance.language();
}

QString Preferences::defaultLanguage() const
{
    return Appearance::defaultLanguage(QLocale::system().name());
}

void Preferences::setLanguage(const QString &code)
{
    m_appearance.setLanguage(code);
}

CGeneralProgram::Theme Preferences::theme() const
{
    switch (m_appearance.theme()) {
    case chrono_text::Theme::Light:
        return Theme::Light;
    case chrono_text::Theme::Dark:
        return Theme::Dark;
    case chrono_text::Theme::System:
        break;
    }
    return Theme::System;
}

void Preferences::setTheme(Theme theme)
{
    switch (theme) {
    case Theme::Light:
        m_appearance.setTheme(chrono_text::Theme::Light);
        break;
    case Theme::Dark:
        m_appearance.setTheme(chrono_text::Theme::Dark);
        break;
    case Theme::System:
        m_appearance.setTheme(chrono_text::Theme::System);
        break;
    }
}

int Preferences::scale() const
{
    return m_appearance.scale();
}

void Preferences::setScale(int percent)
{
    m_appearance.setScale(percent);
}

void Preferences::save()
{
    m_appearance.save();
}

QString Preferences::factoryResetText() const
{
    return tr("Every setting will be deleted, your keyboard shortcuts, custom texts, own keywords and extensions, and your changes to the themes that come with the program included. "
              "Your files, unsaved texts and your own themes are kept. "
              "A factory reset cannot be undone.");
}

void Preferences::factoryReset()
{
    // The changes to a shipped theme go anyway; a theme of the user's own stays, so its changes are asked about.
    if (m_themeEditor != nullptr && !ThemeChanges::hasDefault(m_themeEditor->edited().name()) && !m_themeEditor->settleChanges())
        return;
    // The main window closes first, and keeps its tabs and unsaved changes as at every Exit. When it stays open
    // (they could not be kept), nothing is reset.
    m_resetting = true;
    const bool closed = m_mainWindow.close();
    m_resetting = false;
    if (!closed)
        return;
    if (m_window != nullptr)
        m_window->closeWithoutAsking();
    if (m_themeEditor != nullptr)
        m_themeEditor->closeWithoutAsking();
    CProgramRestart::ask(QStringList(m_settings.fileName()) + text_themes::changedShipped());
    QApplication::quit();
}

bool Preferences::eventFilter(QObject *watched, QEvent *event)
{
    // Leaving the program with unsaved changes in the Settings window or the Theme Editor asks about them first, as closing
    // it does.
    if (watched == &m_mainWindow && event->type() == QEvent::Close && !m_resetting) {
        for (QWidget *window : {static_cast<QWidget *>(m_window.data()), static_cast<QWidget *>(m_themeEditor.data())}) {
            if (window != nullptr && !window->close()) {
                event->ignore();
                return true;
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
