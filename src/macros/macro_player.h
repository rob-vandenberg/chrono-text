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

#include "macro_step.h"

#include <QObject>
#include <QPointer>

#include <functional>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// macro_player.h 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class KeyboardCommands;

// Does the steps of a macro in the current tab. All of it is one step for Undo, in every tab it comes to.
class MacroPlayer : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        KeyboardCommands *commands;
        // Whether the command that runs now counts Shift as held, whatever the keyboard says; none: the keyboard says it.
        std::function<void(std::optional<bool> hasShift)> setShift;
    };
    MacroPlayer(Parts parts, QObject *parent);

    bool isPlaying() const { return m_isPlaying; }
    // A step that can't be done is left out.
    void play(const MacroSteps &steps);

signals:
    void started();
    void ended();

private:
    void playOne(const MacroStep &step);
    void openUndoStep();
    void closeUndoSteps();

    Parts m_parts;
    bool m_isPlaying = false;
    bool m_isOneStep = true;
    std::vector<QPointer<Document>> m_opened;  // whose step for Undo is open
};

} // namespace chrono_text
