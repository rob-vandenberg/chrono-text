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

#include "documents/status_bar_sections.h"

#include <QMenu>

#include <utility>
#include <vector>

class QSettings;

// --- Version ------------------------------------------------------------
// status_bar_menu.h 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.54: Settings shows and changes the same boxes
// v0.1.46: Initial release

namespace chrono_text {

// The menu a right click on the status bar opens: a tick box for each section, which shows or hides it at once. It stays
// open while ticking. The choice is kept in `settings` (nothing is kept without them).
class StatusBarMenu : public QMenu
{
    Q_OBJECT

public:
    StatusBarMenu(StatusBarSections *sections, QSettings *settings);

    // In the order of the menu, each with its text in US English, for translation in "StatusBar".
    static const std::vector<std::pair<StatusBarSections::Section, const char *>> &sections();
    bool isShown(StatusBarSections::Section section) const;
    // At once, and kept only by keep().
    void show(StatusBarSections::Section section, bool isShown);
    void keep(StatusBarSections::Section section);
    void write(QSettings &settings, StatusBarSections::Section section) const;
    static bool isKeptShown(const QSettings &settings, StatusBarSections::Section section);

signals:
    // The user ticked or cleared a box in the menu, which is kept.
    void chosen(chrono_text::StatusBarSections::Section section);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void showState();

    StatusBarSections *m_sections;
    QSettings *m_settings;
    QAction *m_pressed = nullptr;
};

} // namespace chrono_text
