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

#include <functional>

class QSettings;

// --- Version ------------------------------------------------------------
// sounds.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.125: Initial release

namespace chrono_text {

// The program's sounds: a beep when a search finds nothing (Preferences › Window › Toolbar and menus › Sounds).
namespace sounds {

// The desktop's beep, unless the sounds are muted.
void beep();

bool isMuted();
void setMuted(bool isMuted);
void writeMuted(QSettings &settings, bool isMuted);
bool isKeptMuted(const QSettings &settings);

// What makes the sound; tests may count the beeps instead.
void setBeeper(std::function<void()> beeper);

} // namespace sounds

} // namespace chrono_text
