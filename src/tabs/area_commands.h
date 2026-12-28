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

#include "menu_table.h"

#include <QObject>
#include <QPointer>

#include <ScintillaEditBase.h>

#include <array>
#include <map>

class QAction;
class QSettings;

// --- Version ------------------------------------------------------------
// area_commands.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v0.2.121: Synchronize Zoom is gone: the zoom is one level for all
// v0.2.83: Initial release

namespace chrono_text {

class DocumentTabs;

// The commands for two areas of tabs: to the other area, which one is in use, and scrolling and zooming together. It keeps how the areas stand.
class AreaCommands : public QObject
{
    Q_OBJECT

public:
    // `settings` may be null.
    AreaCommands(DocumentTabs *tabs, QSettings *settings, const std::map<Command, QAction *> &actions, QObject *parent);

    bool run(Command command);
    // While a comparison is in view its two texts always scroll together: both items show that, and can't be changed.
    void setCompared(bool isCompared);
private:
    bool isOn(Command command) const;
    void showUsable();
    void follow();
    // Where the two stand now is what stays the same from now on.
    void measure();
    void scrolled(int area, Scintilla::Update updated);
    long long placeOf(int area, bool isVertical) const;
    void moveTo(int area, bool isVertical, long long place);

    DocumentTabs *m_tabs;
    QSettings *m_settings;
    const std::map<Command, QAction *> &m_actions;
    std::array<QPointer<ScintillaEditBase>, 2> m_texts;
    struct Axis {
        long long apart = 0;                         // how much further the second one is
        std::array<long long, 2> last{-1, -1};  // where each stood when it was moved along, or moved the other
    };
    Axis m_vertical;
    Axis m_horizontal;
    bool m_isCompared = false;
    std::map<Command, bool> m_ticksBefore;
};

} // namespace chrono_text
