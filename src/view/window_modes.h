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

#include "menu_table.h"

#include <QByteArray>
#include <QMargins>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSize>

#include <functional>
#include <map>
#include <optional>
#include <vector>

class QAction;
class QDockWidget;
class QMainWindow;
class QToolButton;

// --- Version ------------------------------------------------------------
// window_modes.h 2.0.201

// --- Version history ----------------------------------------------------
// v2.0.201: The place a window is on its way to
// v0.2.88: The menu bar hides itself
// v0.2.87: The toolbar is gone in every mode
// v0.2.81: Initial release

namespace chrono_text {

class DocumentStatusBar;
class Toolbar;
class MenuBarView;
class DocumentTabs;
class TextStyler;

// The window with more room for the text: Full Screen, Post-It and Distraction Free, one at a time, and Always on Top.
// The same command, Esc and the button at the top right lead back to the window as it was. None of it is kept.
class WindowModes : public QObject
{
    Q_OBJECT

public:
    enum class Mode { None, FullScreen, PostIt, DistractionFree };
    struct Parts {
        QMainWindow *window;
        DocumentTabs *tabs;
        DocumentStatusBar *statusBar;
        Toolbar *toolbar;
        MenuBarView *menuBar;
        const TextStyler *styler;
        std::function<bool()> needsEscape;  // something over the text is open that Esc closes first
    };
    WindowModes(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent);

    // False for a command of another part of the program.
    bool run(Command command);
    Mode mode() const { return m_mode; }
    void leave();
    // Open now, or again after the mode.
    bool isOpen(const QDockWidget *panel) const;
    // Not behind another one at its side.
    bool isInFront(const QDockWidget *panel) const;
    QToolButton *backButton() const { return m_back; }
    // Under Wayland no program can put itself above the others.
    static bool canStayOnTop();

signals:
    // A mode starts that shows only the text.
    void textAlone();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void enter(Mode mode);
    void rememberPlace();
    void end(bool isNewWindow);
    void hidePanels();
    void showPanels();
    void showAround();     // the empty room at both sides, and the button
    void setFlags(Qt::WindowFlags flags, bool isNewWindow = false);
    bool leavesWith(QObject *receiver) const;  // Esc

    Parts m_parts;
    QAction *m_onTop;
    QWidget *m_center;  // known here: a window that is being destroyed has it no longer, and still gets events
    QToolButton *m_back;
    Mode m_mode = Mode::None;
    Qt::WindowFlags m_flags;    // before the mode
    Qt::WindowStates m_states;
    QPoint m_place;             // of the frame
    QRect m_inside;             // without the frame
    QMargins m_frame;           // the title bar and the borders
    std::optional<QRect> m_onItsWay;  // where the window was when it was asked to go back, until it moves
    std::vector<QDockWidget *> m_panels;  // that were open
    std::vector<std::pair<QDockWidget *, QSize>> m_front;  // in front of the others at their side, and how large
};

} // namespace chrono_text
