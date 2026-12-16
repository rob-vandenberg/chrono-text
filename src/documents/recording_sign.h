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

#include <QLabel>

// --- Version ------------------------------------------------------------
// recording_sign.h 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: Also says that a macro runs
// v0.2.106: Initial release

namespace chrono_text {

// "Recording" in red at the end of the status bar, while a macro is recorded: a click on it stops. While a macro runs, it says that and how to stop.
class RecordingSign : public QLabel
{
    Q_OBJECT

public:
    explicit RecordingSign(QWidget *parent = nullptr);
    void setRunning(bool isRunning);

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    bool m_isRunning = false;
};

} // namespace chrono_text
