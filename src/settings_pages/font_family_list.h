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
#include <QString>

class QCheckBox;
class QComboBox;
class QSettings;

// --- Version ------------------------------------------------------------
// font_family_list.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.119: The list is a fixed width
// v0.2.116: Initial release

namespace chrono_text {

// A list of fonts to choose from (Preferences › Text area › Theme and the Theme Editor): one entry for each font, only those that are
// monospaced while that box is ticked, 180 pixels wide when closed and 300 when open. The font in use is always there.
class FontFamilyList : public QObject
{
    Q_OBJECT

public:
    // `onlyMonospaced` is kept in `settings` at once, and is the same in every such list.
    FontFamilyList(QComboBox *list, QCheckBox *onlyMonospaced, QSettings &settings);

    // `first`: an item above the fonts, chosen while `family` is empty, as "Same as normal text"; empty for none.
    void show(const QString &family, const QString &first = {});
    // The chosen font; empty for the first item.
    QString chosen() const;

private:
    void fill();

    QComboBox *m_list;
    QCheckBox *m_onlyMonospaced;
    QString m_family;
    QString m_first;
};

} // namespace chrono_text
