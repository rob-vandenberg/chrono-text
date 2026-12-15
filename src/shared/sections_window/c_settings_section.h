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

#include <QWidget>

class QLabel;
class QVBoxLayout;

// --- Version ------------------------------------------------------------
// c_settings_section.h 0.0.28

// --- Version history ----------------------------------------------------
// v0.0.28: Initial release

namespace chrono_text {

// A page of the Settings window (application-requirements.md, sections 4 and 5): a column of groups, each a heading
// over a rounded frame. Every control takes effect at once; the section keeps what was last saved so the window can
// save, put back or restore the defaults.
class CSettingsSection : public QWidget
{
    Q_OBJECT

public:
    explicit CSettingsSection(QWidget *parent = nullptr);

    // The name in the window's list, in the language in use.
    virtual QString title() const = 0;
    // Whether anything differs from what was last saved.
    virtual bool hasChanges() const = 0;
    // Keeps the values on the screen as the saved ones.
    virtual void save() = 0;
    // Puts back the saved values, and the program shows them at once.
    virtual void revert() = 0;
    // Shows every default at once; nothing is saved.
    virtual void restoreDefaults() = 0;

    // Adds a group at the bottom of the page: the heading, and a frame whose layout takes the group's controls.
    QVBoxLayout *addGroup(const QString &heading);
    // The heading of group `index`, for a change of language.
    QLabel *groupHeading(int index) const;

signals:
    // A value changed on this page.
    void changed();

private:
    QVBoxLayout *m_groups;
};

} // namespace chrono_text
