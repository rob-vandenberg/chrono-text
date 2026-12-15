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

#include "main_window.h"
#include "settings/appearance.h"
#include "shared/program_restart/c_program_restart.h"
#include "shared/sections_window/c_settings_window.h"

#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QLocale>
#include <QSettings>

// --- Version ------------------------------------------------------------
// preferences.cpp 0.0.29

// --- Version history ----------------------------------------------------
// v0.0.29: Initial release

namespace chrono_text {

Preferences::Preferences(MainWindow &mainWindow, Appearance &appearance, QSettings &settings)
    : QObject(&mainWindow)
    , m_mainWindow(mainWindow)
    , m_appearance(appearance)
    , m_settings(settings)
{
    connect(&m_mainWindow, &MainWindow::preferencesAsked, this, &Preferences::open);
    m_mainWindow.installEventFilter(this);
}

void Preferences::open()
{
    if (m_window == nullptr) {
        constexpr QSize firstSize(840, 600);
        m_window = new CSettingsWindow(QStringLiteral("Chrono Text"), &m_settings, firstSize, &m_mainWindow);
        m_window->setAttribute(Qt::WA_DeleteOnClose);
        m_window->addSection(new CGeneralSection(*this));
    }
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
    // Only the languages this version carries a translation of; US English is in the code.
    QList<Language> carried;
    for (const Appearance::Language &language : Appearance::languages()) {
        if (language.code == QLatin1String("en_US") || language.code == m_appearance.language()
            || QFile::exists(QStringLiteral(":/i18n/chrono-text_%1.qm").arg(language.code)))
            carried.append({language.code, language.name});
    }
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

void Preferences::factoryReset()
{
    // The main window closes first, and keeps its tabs and unsaved changes as at every Exit. When it stays open
    // (they could not be kept), nothing is reset.
    m_resetting = true;
    const bool closed = m_mainWindow.close();
    m_resetting = false;
    if (!closed)
        return;
    if (m_window != nullptr)
        m_window->closeWithoutAsking();
    CProgramRestart::ask({m_settings.fileName()});
    QApplication::quit();
}

bool Preferences::eventFilter(QObject *watched, QEvent *event)
{
    // Leaving the program with unsaved changes in the Settings window asks about them first, as closing it does.
    if (watched == &m_mainWindow && event->type() == QEvent::Close && m_window != nullptr && !m_resetting && !m_window->close()) {
        event->ignore();
        return true;
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
