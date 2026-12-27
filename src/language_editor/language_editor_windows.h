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

#include <QObject>
#include <QPointer>

// --- Version ------------------------------------------------------------
// language_editor_windows.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QMainWindow;
class QSettings;

namespace chrono_text {

class DockPanel;
class LanguageEditor;
class TextStyler;
class UserLanguageCommands;

// Language > User Defined Language > Define your language...: the language editor in a window of its own beside the main window, or docked at its right side.
// The next start remembers which of the two, not that it was open.
class LanguageEditorWindows : public QObject
{
    Q_OBJECT

public:
    LanguageEditorWindows(UserLanguageCommands &commands, const TextStyler &styler, QSettings &settings, QMainWindow *window);

    bool isOpen() const;
    bool isDocked() const { return m_isDocked; }
    void open();
    // Closing it saves.
    void close();
    // Null until it was open.
    LanguageEditor *editor() const { return m_editor; }
    DockPanel *panel() const { return m_panel; }
    QWidget *window() const;

signals:
    void openChanged(bool isOpen);
    void importAsked(QWidget *parent);

private:
    class Window;

    void make();
    void show();
    void takeOut();
    void changePlace();
    void showOpacity();
    void showClosed();

    UserLanguageCommands &m_commands;
    const TextStyler &m_styler;
    QSettings &m_settings;
    QMainWindow *m_mainWindow;
    LanguageEditor *m_editor = nullptr;
    Window *m_window = nullptr;
    DockPanel *m_panel = nullptr;
    bool m_isDocked;
    bool m_hasPlace = false;
    bool m_isMoving = false;  // between the two: it isn't closed then
};

} // namespace chrono_text
