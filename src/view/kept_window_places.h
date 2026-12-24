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

#include <QString>

class QAbstractButton;
class QDialog;
class QSettings;
class QWidget;

// --- Version ------------------------------------------------------------
// kept_window_places.h 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: Initial release: every window for files, folders, colors and printing keeps its size and place

namespace chrono_text {

// The windows that are made anew each time they open: those for files, folders, colors and printing. Each kind keeps its own size and place, however it
// is closed, and opens there again, also after a restart.
namespace kept_window_places {

// Where they are kept from now on: the settings of the program. Without settings nothing is kept.
void keepIn(QSettings *settings);
// `kind` is the name of this kind of window in the settings. Called when the window is set up, right before it shows.
void keep(QWidget *window, const QString &kind);
// The same for a window for files that Qt itself opens from `dialog`.
void keepFileWindowOf(QDialog *dialog, const QString &kind);

// `opensMore` opens a part of the window that is closed at first, and closes it again. Left open, it is open the next time too, so what is in the window fits its
// size. Called before keep().
void keepOpened(QAbstractButton *opensMore, const QString &kind);

} // namespace kept_window_places

} // namespace chrono_text
