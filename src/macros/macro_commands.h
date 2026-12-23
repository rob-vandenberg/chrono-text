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

#include "macro_runs.h"
#include "macro_step.h"
#include "menu_table.h"

#include <QList>
#include <QObject>
#include <QPointer>

#include <functional>
#include <map>
#include <optional>

class QAction;
class QMenu;
class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// macro_commands.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Run a Macro Multiple Times keeps its place
// v0.2.107: Run a Macro Multiple Times, and searches
// v0.2.106: Initial release

namespace chrono_text {

class AutoCompletion;
class DocumentStatusBar;
class DocumentTabs;
class Finder;
class KeyboardCommands;
class MacroPlayer;
class MacroRecorder;
class Macros;
class RunMacroWindow;

// The menu Macro: recording, playing and saving, and the saved macros below them.
class MacroCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        KeyboardCommands *commands;
        Finder *finder;
        AutoCompletion *completion;
        DocumentStatusBar *statusBar;
        QAction *startOrStop;  // the command that no menu has
        std::function<bool(const QString &command)> hasShift;
        std::function<void(std::optional<bool> hasShift)> setShift;
        QWidget *window;
        QSettings *settings;  // null: nothing is kept
    };
    MacroCommands(Parts parts, const std::map<Command, QAction *> &actions);

    // False for a command of another part of the program.
    bool run(Command command);
    const MacroRecorder *recorder() const { return m_recorder; }

private:
    void start();
    void stop();
    void save();
    void openRuns();
    void runMany(const QString &id, const MacroRuns &runs);
    void playSaved(const QString &id);
    void showMacros();
    void showUsable();
    void showRest();

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    Macros *m_macros;
    MacroRecorder *m_recorder;
    MacroPlayer *m_player;
    RunMacroWindow *m_runs = nullptr;  // made when it is first opened
    QMenu *m_menu;
    QAction *m_line;  // between the commands and the macros
    QList<QPointer<QAction>> m_shown;  // a macro can be gone already
    QList<QMenu *> m_submenus;
};

} // namespace chrono_text
