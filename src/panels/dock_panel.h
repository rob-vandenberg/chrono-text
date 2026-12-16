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

#include <QDockWidget>

class QAction;
class QLabel;
class QToolButton;

class QMainWindow;
class QSettings;

// --- Version ------------------------------------------------------------
// dock_panel.h 0.2.88

// --- Version history ----------------------------------------------------
// v0.2.88: A panel can open again at the next start
// v0.2.85: Delete belongs to the panel with the keyboard
// v0.2.78: Panels at the same side share it with tabs; the side is remembered
// v0.2.73: Find in Files: opening without the keyboard
// v0.2.72: Initial release

namespace chrono_text {

// A panel at a side of the window, such as Search Results. It can be made larger and smaller, closed with its x, pulled loose
// into a window of its own and put back; its size and whether it is loose are remembered. What it shows is the widget it gets.
class DockPanel : public QDockWidget
{
    Q_OBJECT

public:
    // `key`: its name in the settings. `size`: its height at the top or the bottom, its width at a side, at 100%.
    DockPanel(const QString &key, Qt::DockWidgetAreas areas, Qt::DockWidgetArea first, int size, QSettings *settings, QMainWindow *window);

    // Shows it and gives it the keyboard.
    void open(bool takesKeyboard = true);
    // The menu item that opens and closes it, with a tick while it is open.
    void followedBy(QAction *item);

    // Whether a panel that was open when the program was left opens again at the next start. Kept only by keepReopens().
    bool reopens() const { return m_reopens; }
    void setReopens(bool reopens) { m_reopens = reopens; }
    void keepReopens();
    void writeReopens(QSettings &settings, bool reopens) const;
    bool isKeptReopening(const QSettings &settings) const;
    // At the end of the program: whether it is open, and in front of others at its side.
    void keepOpen(bool isOpen, bool isInFront);
    // At the next start: whether it has to open again, and whether it was in front of others at its side.
    bool wasOpen() const;
    bool wasInFront() const;

    QToolButton *looseButton() const { return m_loose; }
    QToolButton *closeButton() const { return m_close; }

signals:
    // Closed by its x.
    void closed();

protected:
    bool event(QEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Qt::DockWidgetArea side() const;
    bool isAcross() const;  // at the top or the bottom
    // With the open panels at the same side: they share it with tabs. False when there are none.
    bool joinOthers();
    int shownSize() const;
    void resizeTo(int size);
    void keep();
    void addTitleBar();
    void showIcons();
    QString nameOf(const char *value) const;

    QString m_key;
    int m_size;
    QSettings *m_settings;
    QMainWindow *m_window;
    QLabel *m_title;
    QToolButton *m_loose;
    QToolButton *m_close;
    bool m_isPlaced = false;
    bool m_reopens = false;
    int m_scale = 100;  // the scale its size is for
};

} // namespace chrono_text
