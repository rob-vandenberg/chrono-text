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

#include "edited_macros.h"
#include "chrono/sections_window/c_sections_window.h"
#include "step_names.h"

class CSettingsButtons;
class QPushButton;
class QSettings;

// --- Version ------------------------------------------------------------
// edit_macros_window.h 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.110: The keys stand in the list; a sentence above the buttons
// v0.2.109: A window with sections; the last recording can be changed
// v0.2.108: Initial release

namespace chrono_text {

class MacroPage;

// The window of Macro > Edit Macros...: each macro is a section, the last recording first, and the macros of a submenu stand under its name. The list shows
// the key of each, with the buttons that change it. OK
// and Apply put the changes in use and keep them.
class EditMacrosWindow : public CSectionsWindow
{
    Q_OBJECT

public:
    EditMacrosWindow(KeyboardCommands &commands, QSettings *settings, QWidget *parent = nullptr);

    QPushButton *okButton() const;
    QPushButton *applyButton() const;
    QPushButton *cancelButton() const;
    // The open page; null when there is none.
    MacroPage *currentPage() const;

    bool hasChanges() const { return m_edited.hasChanges(); }
    // Asks what to do with unsaved changes, and does it; false when the user wants to go on as it was.
    bool settleChanges();
    // Closes the window and forgets every unsaved change, without a question (a factory reset).
    void closeWithoutAsking();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void showTexts();
    void showMacros();
    void addMacro(const Macro &macro, int submenu);
    // Once for everything that changes at the same moment.
    void queueTakeOver();
    void takeOver();
    void removeMacro();
    // What stands at the right of a macro in the list.
    CRowEnd endOf(int section);
    // The key of a macro, or of Playback for the last recording, as it is written in the list; empty without one.
    QString keyOf(const QString &id) const;
    void askKey(const QString &id);
    void removeKey(const QString &id);
    void apply();
    void check();
    QString problem() const;
    bool hasWords(int section, const QString &words) const;

    KeyboardCommands &m_commands;
    EditedMacros m_edited;
    StepNames m_names;
    CSettingsButtons *m_buttons;
    bool m_isTakeOverQueued = false;
    bool m_asksOnClose = true;
};

} // namespace chrono_text
