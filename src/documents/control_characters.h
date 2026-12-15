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

class QKeyEvent;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// control_characters.h 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

// Typing a control character with Ctrl and a letter in one text area. Off at first: the key does nothing.
class ControlCharacters : public QObject
{
    Q_OBJECT

public:
    static ControlCharacters *of(ScintillaEditBase *area);
    void setKeptOut(bool isKeptOut) { m_isKeptOut = isKeptOut; }

private:
    explicit ControlCharacters(ScintillaEditBase *area);
    void take(QKeyEvent *event);
    // A command has the key, also one that is grey now.
    bool isKeyOfCommand(const QKeyEvent *event) const;

    ScintillaEditBase *m_area;
    bool m_isKeptOut = true;
};

} // namespace chrono_text
