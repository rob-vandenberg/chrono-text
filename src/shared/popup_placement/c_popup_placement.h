// SPDX-License-Identifier: AGPL-3.0-only
//
// CPopupPlacement, which opens every menu and dropdown list inside its window.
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
#include <QPoint>
#include <QPointer>
#include <QRect>

#include <optional>

class QComboBox;
class QMenu;
class QWidget;

// --- Version ------------------------------------------------------------
// c_popup_placement.h 0.1.48

// --- Version history ----------------------------------------------------
// v0.1.48: Initial release

// Opens every menu, submenu and dropdown list of the program inside its own window when it fits there; Qt itself looks only
// at the edges of the screen. One object watches the whole application, so a new menu or list follows by itself.
//
// With no room below, a menu at the mouse or a list opens upwards, and with no room on the right to the left. A menu of the
// menu bar or of a button, and a list, then have their right edge at that of the word, the button or the field. A submenu
// opens on the other side of its menu and moves up as far as needed. Both directions are decided apart, and one that fits
// in neither way stays as Qt chose it.
class CPopupPlacement : public QObject
{
    Q_OBJECT

public:
    // Once, after the application is made.
    static void install();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    using QObject::QObject;

    void placeMenu(QMenu *menu);
    void placeList(QWidget *list, const QComboBox *field);
    // The part of the window that is on the screen of `place`.
    QRect roomAt(const QPoint &place) const;

    std::optional<QPoint> m_mouse;   // the last click, or the place a menu was asked for; none after a key
    QPointer<QWidget> m_mouseWindow; // the window it was in
    QPointer<QWidget> m_window;      // the window the open popups belong to
};
