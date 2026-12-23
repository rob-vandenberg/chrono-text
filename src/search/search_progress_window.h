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

#include "chrono/dialog/c_dialog_box.h"
#include "chrono_library.h"

class QLabel;
class QProgressBar;

// --- Version ------------------------------------------------------------
// search_progress_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The shared CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

// The small window of a search through files that takes a while: where it is, how much it found, and Cancel.
class SearchProgressWindow : public CDialogBox
{
    Q_OBJECT

public:
    // `hitsLabel`: what is counted.
    SearchProgressWindow(const QString &title, const QString &hitsLabel, QWidget *parent);

    // `files` 0: their number isn't known yet. `hits` is ready to show.
    void showProgress(const QString &folder, const QString &file, const QString &hits, int done, int files);

signals:
    void cancelled();

private:
    QLabel *m_folder;
    QLabel *m_file;
    QLabel *m_hits;
    QProgressBar *m_bar;
};

} // namespace chrono_text
