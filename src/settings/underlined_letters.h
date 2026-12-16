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

#include <QObject>
#include <QPointer>
#include <QWidget>

// --- Version ------------------------------------------------------------
// underlined_letters.h 0.2.112

// --- Version history ----------------------------------------------------
// v0.2.112: Initial release

namespace chrono_text {

// The underlines of the letters that Alt works with, on buttons, boxes and labels: they show in the window in use while Alt is held, and are hidden
// otherwise (the owner, decision 180). The letters work all the time. Those of the menus are decided by MenuBarKeys.
class UnderlinedLetters : public QObject
{
    Q_OBJECT

public:
    // Once for the program; more calls do nothing.
    static void follow();
    // Whether the widget shows its underlines now.
    static bool showIn(const QWidget *widget);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit UnderlinedLetters(QObject *parent);
    void show(QWidget *window);

    QPointer<QWidget> m_window;  // where they show; null when Alt isn't held
};

} // namespace chrono_text
