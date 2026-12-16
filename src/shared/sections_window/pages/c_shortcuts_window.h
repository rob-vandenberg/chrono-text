// SPDX-License-Identifier: AGPL-3.0-only
//
// CShortcutsWindow, the window Keyboard Shortcuts of a Chrono program that gives its shortcuts a window of their own.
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

#include "shared/sections_window/c_settings_window.h"

class CShortcutProgram;

// --- Version ------------------------------------------------------------
// c_shortcuts_window.h 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: Initial release

// The keyboard shortcuts in a window of their own, with their pages as its sections and no section above them. A program has either this window or
// the section in its Settings window (CKeyboardShortcutsSection::addTo). It opens at the page that was open last.
class CShortcutsWindow : public CSettingsWindow
{
    Q_OBJECT

public:
    CShortcutsWindow(const QString &programName, QSettings *settings, CShortcutProgram &program, QSize firstSize, QWidget *parent = nullptr);

protected:
    QString titleText() const override;
    QString closeQuestion() const override;
    int smallestPageHeight() const override;
    void closeEvent(QCloseEvent *event) override;

private:
    void openLastPage();

    QString m_lastPage;
};
