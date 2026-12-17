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

#include "sounds.h"

#include <QApplication>
#include <QSettings>

// --- Version ------------------------------------------------------------
// sounds.cpp 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: Initial release

namespace chrono_text {

namespace sounds {

namespace {

const QString mutedKey = QStringLiteral("window/mute-sounds");
bool muted = false;

std::function<void()> &beeper()
{
    static std::function<void()> sound = [] { QApplication::beep(); };
    return sound;
}

} // namespace

void beep()
{
    if (!muted)
        beeper()();
}

bool isMuted()
{
    return muted;
}

void setMuted(bool isMuted)
{
    muted = isMuted;
}

void writeMuted(QSettings &settings, bool isMuted)
{
    settings.setValue(mutedKey, isMuted);
}

bool isKeptMuted(const QSettings &settings)
{
    return settings.value(mutedKey, false).toBool();
}

void setBeeper(std::function<void()> sound)
{
    beeper() = std::move(sound);
}

} // namespace sounds

} // namespace chrono_text
