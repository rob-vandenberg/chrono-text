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

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// macro_player.h 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: Tells that it takes long
// v0.2.107: Searches, many runs, and Esc stops
// v0.2.106: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class Finder;
class KeyboardCommands;
class PlayGuard;

// Does the steps of a macro in the current tab. All of it is one step for Undo, in every tab it comes to.
class MacroPlayer : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        KeyboardCommands *commands;
        Finder *finder;
        // Whether the command that runs now counts Shift as held, whatever the keyboard says; none: the keyboard says it.
        std::function<void(std::optional<bool> hasShift)> setShift;
    };
    MacroPlayer(Parts parts, QObject *parent);

    bool isPlaying() const { return m_isPlaying; }
    // A step that can't be done is left out. All runs together are the one step for Undo, also what was done when Esc stops them.
    void play(const MacroSteps &steps, const MacroRuns &runs = {});

signals:
    void started();
    // Once, when all runs together take longer than a second.
    void takesLong();
    void ended();

private:
    bool playAll(const MacroSteps &steps, const PlayGuard &guard);
    bool playOne(const MacroStep &step, const PlayGuard &guard);
    RunsUntilEnd::Place place() const;
    void breathe();
    void openUndoStep(Document *document);
    void closeUndoSteps();

    Parts m_parts;
    bool m_isPlaying = false;
    bool m_isOneStep = true;
    QElapsedTimer m_sinceBreath;
    QTimer m_untilLong;
    std::vector<QPointer<Document>> m_opened;  // whose step for Undo is open
};

} // namespace chrono_text
