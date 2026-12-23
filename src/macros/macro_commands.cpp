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

#include "macro_commands.h"

#include "completion/auto_completion.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "macro_player.h"
#include "macro_recorder.h"
#include "run_macro_window.h"
#include "save_macro_window.h"

#include <QAction>
#include <QMap>
#include <QMenu>

#include <utility>

// --- Version ------------------------------------------------------------
// macro_commands.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Run a Macro Multiple Times keeps its place
// v0.2.109: The status bar says that a macro runs; a recording can be saved again, and changed in Edit Macros
// v0.2.108: Edit Macros is gray without a saved macro and while recording
// v0.2.107: Run a Macro Multiple Times, and searches
// v0.2.106: Initial release

namespace chrono_text {

MacroCommands::MacroCommands(Parts parts, const std::map<Command, QAction *> &actions)
    : QObject(parts.window)
    , m_parts(std::move(parts))
    , m_actions(actions)
    , m_macros(m_parts.commands->macros())
    , m_recorder(new MacroRecorder({.tabs = m_parts.tabs, .commands = m_parts.commands, .finder = m_parts.finder, .hasShift = m_parts.hasShift}, this))
    , m_player(new MacroPlayer({.tabs = m_parts.tabs, .commands = m_parts.commands, .finder = m_parts.finder, .setShift = m_parts.setShift}, this))
    , m_menu(qobject_cast<QMenu *>(m_actions.at(Command::StartRecording)->parent()))
    , m_line(new QAction(this))
{
    m_line->setSeparator(true);
    connect(m_parts.startOrStop, &QAction::triggered, this, [this] { m_recorder->isRecording() ? stop() : start(); });
    connect(m_parts.statusBar, &DocumentStatusBar::stopAsked, this, &MacroCommands::stop);
    connect(m_macros, &Macros::changed, this, &MacroCommands::showMacros);
    connect(m_macros, &Macros::changed, this, &MacroCommands::showUsable);
    connect(m_macros, &Macros::recordingChanged, this, &MacroCommands::showUsable);
    connect(m_macros, &Macros::chosen, this, &MacroCommands::playSaved);
    connect(m_player, &MacroPlayer::started, this, &MacroCommands::showRest);
    connect(m_player, &MacroPlayer::ended, this, &MacroCommands::showRest);
    connect(m_player, &MacroPlayer::takesLong, m_parts.statusBar, [this] { m_parts.statusBar->setRunning(true); });
    connect(m_player, &MacroPlayer::ended, m_parts.statusBar, [this] { m_parts.statusBar->setRunning(false); });
    showMacros();
    showUsable();
}

bool MacroCommands::run(Command command)
{
    switch (command) {
    case Command::StartRecording:
        start();
        return true;
    case Command::StopRecording:
        stop();
        return true;
    case Command::PlayMacro:
        m_player->play(m_macros->recording());
        return true;
    case Command::RunMacro:
        openRuns();
        return true;
    case Command::SaveMacro:
        save();
        return true;
    default:
        return false;
    }
}

void MacroCommands::start()
{
    if (m_recorder->isRecording() || m_player->isPlaying())
        return;
    m_macros->setRecording({});
    m_recorder->start();
    showUsable();
    showRest();
}

void MacroCommands::stop()
{
    if (!m_recorder->isRecording())
        return;
    const MacroSteps steps = m_recorder->stop();
    showRest();
    m_macros->setRecording(steps);
}

void MacroCommands::save()
{
    const QString id = Macros::newId();
    SaveMacroWindow window(*m_parts.commands, KeyboardCommands::macroCommand(id), m_parts.window);
    if (window.exec() != QDialog::Accepted)
        return;
    const MacroSteps steps = m_macros->recording();
    m_parts.commands->addMacro({id, window.name(), {}, steps}, window.keys());
    m_macros->setRecording(steps, true);
}

void MacroCommands::openRuns()
{
    if (m_runs == nullptr) {
        m_runs = new RunMacroWindow(*m_macros, m_parts.settings, m_parts.window);
        m_runs->setRecording(m_recorder->isRecording());
        connect(m_runs, &RunMacroWindow::runAsked, this, &MacroCommands::runMany);
    }
    m_runs->show();
    m_runs->raise();
    m_runs->activateWindow();
}

void MacroCommands::runMany(const QString &id, const MacroRuns &runs)
{
    const Macro *macro = m_macros->find(id);
    if (m_recorder->isRecording() || (macro == nullptr && !id.isEmpty()))
        return;
    const MacroSteps steps = macro == nullptr ? m_macros->recording() : macro->steps;  // the macro can go while it plays
    m_player->play(steps, runs);
}

void MacroCommands::playSaved(const QString &id)
{
    const Macro *macro = m_macros->find(id);
    if (macro == nullptr || m_player->isPlaying())
        return;
    const MacroSteps steps = macro->steps;  // the macro can go while it plays
    m_recorder->setPaused(true);
    m_player->play(steps);
    m_recorder->setPaused(false);
    if (m_recorder->isRecording())
        m_recorder->add(steps);
}

// What completes by itself rests while a macro is recorded or played, or it would come twice.
void MacroCommands::showRest()
{
    m_parts.completion->setPaused(m_recorder->isRecording() || m_player->isPlaying());
    m_parts.statusBar->setRecording(m_recorder->isRecording());
}

void MacroCommands::showUsable()
{
    const bool isRecording = m_recorder->isRecording();
    const bool hasRecording = !isRecording && !m_macros->recording().isEmpty();
    m_actions.at(Command::StartRecording)->setEnabled(!isRecording);
    m_actions.at(Command::StopRecording)->setEnabled(isRecording);
    m_actions.at(Command::PlayMacro)->setEnabled(hasRecording);
    m_actions.at(Command::SaveMacro)->setEnabled(hasRecording);
    m_actions.at(Command::RunMacro)->setEnabled(hasRecording || (!isRecording && !m_macros->all().isEmpty()));
    m_actions.at(Command::EditMacros)->setEnabled(hasRecording || (!isRecording && !m_macros->all().isEmpty()));
    if (m_runs != nullptr)
        m_runs->setRecording(isRecording);
}

void MacroCommands::showMacros()
{
    for (const QPointer<QAction> &each : std::as_const(m_shown)) {
        if (each != nullptr)
            m_menu->removeAction(each);
    }
    m_shown.clear();
    qDeleteAll(std::exchange(m_submenus, {}));
    if (!m_macros->all().isEmpty()) {
        m_menu->addAction(m_line);
        m_shown.append(m_line);
    }
    QMap<QString, QMenu *> submenus;
    for (const Macro &macro : m_macros->all()) {
        QAction *action = m_macros->action(macro.id);
        if (macro.submenu.isEmpty()) {
            m_menu->addAction(action);
            m_shown.append(action);
            continue;
        }
        QMenu *&submenu = submenus[macro.submenu];
        if (submenu == nullptr) {
            submenu = m_menu->addMenu(QString(macro.submenu).replace(QLatin1Char('&'), QStringLiteral("&&")));
            m_submenus.append(submenu);
            m_shown.append(submenu->menuAction());
        }
        submenu->addAction(action);
    }
}

} // namespace chrono_text
