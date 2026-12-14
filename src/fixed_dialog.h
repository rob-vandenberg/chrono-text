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

#include <QDialog>

// --- Version ------------------------------------------------------------
// fixed_dialog.h 0.0.7

// --- Version history ----------------------------------------------------
// v0.0.7: Copied from Chrono IP Scanner 0.0.22

namespace chrono_text {

// Centres a window or dialog box on the main window (the window of its parent), or on the desktop when that is not
// visible (application-requirements.md, section 2.5).
void centreOnMainWindow(QWidget* shown);

// A dialog box (application-requirements.md, section 2.5): a fixed size that follows the UI scaling up and down, only a
// close button, and centred on the main window, or on the desktop when that is not visible.
class FixedDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FixedDialog(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void fitAndCentre();
};

} // namespace chrono_text
