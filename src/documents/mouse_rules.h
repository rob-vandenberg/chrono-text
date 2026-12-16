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

#include "documents/character_pair.h"

#include <QObject>

class QContextMenuEvent;
class ScintillaEditBase;


// --- Version ------------------------------------------------------------
// mouse_rules.h 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.1.43: Initial release

namespace chrono_text {

// What Ctrl + click and a right click do in one text area, where the user can choose and Scintilla cannot be told.
class MouseRules : public QObject
{
    Q_OBJECT

public:
    // The one of this text area, made at the first use; it lives as long as the text area.
    static MouseRules *of(ScintillaEditBase *area);

    void set(bool ctrlClickAddsCaret, bool keepsSelectionOnRightClick, const CharacterPair &pair);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit MouseRules(ScintillaEditBase *area);

    // Ctrl + double click: what stands between the two characters around the mouse, or else the word.
    bool selectBetween(const QPoint &place);
    // Opens the context menu as if the click was inside the selection, which Scintilla leaves alone then.
    bool openMenuInSelection(const QContextMenuEvent &event);

    ScintillaEditBase *m_area;
    CharacterPair m_pair;
    bool m_ctrlClickAddsCaret = true;
    bool m_keepsSelection = false;
    bool m_isOneCaretClick = false;  // a Ctrl + click that adds no caret has just been given to the text area
    bool m_isOpeningMenu = false;
};

} // namespace chrono_text
