// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsSection, a page of the Settings window of every Chrono program.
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

#include "shared/sections_window/c_settings_part.h"

#include <QWidget>

#include <vector>

class QAbstractButton;
class QBoxLayout;
class QLabel;
class QVBoxLayout;

// --- Version ------------------------------------------------------------
// c_settings_section.h 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: A whole group can be left out
// v0.2.109: The title of the question before Restore Defaults
// v0.1.68: A group can have a dropdown as its heading
// v0.1.66: Pages are parts; a page can ask for an export
// v0.1.63: Two groups can stand side by side
// v0.1.58: A page can ask its own question before Restore Defaults
// v0.1.57: A group can fill the page
// v0.1.43: canRestoreDefaults
// v0.0.36: A group without a heading; titleChanged
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

// A page of the Settings window (application-requirements.md, sections 4 and 5): a column of groups, each a heading
// over a rounded frame. Every control takes effect at once; the section keeps what was last saved so the window can
// save, put back or restore the defaults.
class CSettingsSection : public QWidget, public CSettingsPart
{
    Q_OBJECT

public:
    explicit CSettingsSection(QWidget *parent = nullptr);

    // The name in the window's list, in the language in use.
    virtual QString title() const = 0;
    // Shows every default at once; nothing is saved.
    virtual void restoreDefaults() = 0;
    // Whether the page has a setting that can be changed; without one, Restore Defaults is grey.
    virtual bool canRestoreDefaults() const { return true; }
    // The question before Restore Defaults, for a page where more goes than its settings; empty: the usual one.
    virtual QString restoreDefaultsText() const { return {}; }
    virtual QString restoreDefaultsTitle() const { return {}; }

    // Adds a group at the bottom of the page: the heading, and a frame whose layout takes the group's controls.
    QVBoxLayout *addGroup(const QString &heading);
    // Adds a group before group `index`.
    QVBoxLayout *insertGroup(int index, const QString &heading);
    int groupCount() const;
    // Gives group `index` the room that is left in the height of the page.
    void letGroupGrow(int index);
    // Puts group `index` and the one after it side by side, together as high as the room that is left; the second one gets the width that is
    // left. Only after the last group of the page was added.
    void putSideBySide(int index);
    // Adds a round button or tick box to a group's layout, as high as its words, so the gaps between rows are exact.
    static void addChoice(QBoxLayout *group, QAbstractButton *choice);
    // The heading of group `index`, for a change of language.
    QLabel *groupHeading(int index) const;
    // Changes the heading of the group that holds `control`.
    void setGroupHeading(const QWidget *control, const QString &heading);
    // Leaves the heading of group `index` out, with its room.
    void hideGroupHeading(int index);
    // Leaves group `index` out altogether: its heading, its frame and the room around them.
    void hideGroup(int index);
    // Puts a widget in the place of the heading, such as a dropdown that chooses what the group shows.
    void replaceGroupHeading(int index, QWidget *widget);

signals:
    // A value changed on this page.
    void changed();
    // The user wants to export all settings from here; the window has done it, or has said why not, when the signal comes back.
    void exportAsked();
    // title() gives another name, other than by a change of language alone.
    void titleChanged();

private:
    struct Group {
        QWidget *spaceAbove;
        QLabel *heading;
        QWidget *spaceBetween;
        QWidget *frame;
    };

    void fitSpaces();

    QVBoxLayout *m_groups;
    std::vector<Group> m_list;
};
