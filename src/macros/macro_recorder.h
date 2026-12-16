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

#include <functional>
#include <optional>

class QEvent;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// macro_recorder.h 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Searches
// v0.2.106: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class Finder;
class KeyboardCommands;

// Writes down what the user does with the text, as the steps of a macro.
class MacroRecorder : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        KeyboardCommands *commands;
        Finder *finder;
        // Whether Shift, held now, makes this command do something else.
        std::function<bool(const QString &command)> hasShift;
    };
    MacroRecorder(Parts parts, QObject *parent);

    bool isRecording() const { return m_isRecording; }
    void start();
    MacroSteps stop();
    // While a saved macro plays: nothing of what it does is written down, but afterwards its own steps.
    void setPaused(bool isPaused) { m_isPaused = isPaused; }
    void add(const MacroSteps &steps);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void follow(const Document *document);
    void leave(const Document *document);
    void take(const QString &command);
    void type(const QString &text);
    void settle();

    Parts m_parts;
    bool m_isRecording = false;
    bool m_isPaused = false;
    MacroSteps m_steps;
    // Since a press of the mouse: where the carets were, and in which text area.
    std::optional<MacroStep> m_before;
    ScintillaEditBase *m_pressed = nullptr;
};

} // namespace chrono_text
