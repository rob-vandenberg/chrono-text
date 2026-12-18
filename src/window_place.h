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
#include <QPoint>
#include <QSize>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// window_place.h 0.3.127

// --- Version history ----------------------------------------------------
// v0.3.127: setPlace: a window of a tab dragged out of another opens where it was let go
// v0.2.81: pause(), for a window that fills the screen for a while
// v0.1.54: The size and the place apart
// v0.0.7: Copied from Chrono IP Scanner 1.5.148

class QSettings;
class QWidget;

namespace chrono_text {

// A window keeps its size and position (application-requirements.md, section 2.3): it opens where it was left; the
// first time at `first` and centred on the main window. `first` and `smallest` are at 100%, the title bar included,
// and scale; an empty one is the window's own.
class WindowPlace : public QObject
{
public:
    WindowPlace(QWidget* window, QSettings& settings, const QString& key, QSize first = {}, QSize smallest = {});

    // The place of now is kept, and from then on none until the pause ends: for a mode of the window that isn't kept.
    static void pause(QWidget* window, bool isPaused);
    // This run opens with the frame's corner here, not maximized, and whole on the screen there, in place of the kept place.
    void setPlace(const QPoint& where) { m_wanted = where; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void fitSize();
    void place();
    void keep();
    QWidget* m_window;
    QSettings& m_settings;
    QString m_key;
    QSize m_first;
    QSize m_smallest;
    bool m_placed = false;
    std::optional<QPoint> m_wanted;
};

// A size and place kept the old way, as Qt's geometry in screen pixels under `oldKey`, becomes the size at 100% and the
// place a WindowPlace with `key` reads; the old value is removed. Nothing happens when there is none.
void takeOverGeometry(QWidget* window, QSettings& settings, const QString& oldKey, const QString& key);

// The size of the title bar and the frame around the window, now that it shows; nothing before.
QSize frameAround(const QWidget* window);

} // namespace chrono_text
