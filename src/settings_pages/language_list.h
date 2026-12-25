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

#include <QListWidget>

// --- Version ------------------------------------------------------------
// language_list.h 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: A row can be gray
// v1.3.176: A list as wide as the names of the languages
// v0.1.63: A click on a tick box can leave the chosen language as it is; Normal Text has no tick box
// v0.1.57: Initial release

namespace chrono_text {

// The languages with a tick box each, by their names in the Language menu. Qt::UserRole of an item is its key.
class LanguageList : public QListWidget
{
    Q_OBJECT

public:
    LanguageList(bool hasNormalText, Qt::CheckState state);

    // A click on a tick box only changes that; only a click on the name chooses the language.
    void setTicksApart(bool isApart) { m_areTicksApart = isApart; }
    // A gray row can still be chosen; its tick box shows its state, but no click or key changes it.
    void setGray(QListWidgetItem *item, bool isGray);
    static bool isGray(const QListWidgetItem *item);
    // The tick box of a row, in the viewport.
    QRect tickBox(const QListWidgetItem *item) const;

protected:
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void nameLanguages();
    QListWidgetItem *itemWithTickBoxAt(const QPoint &place) const;

    bool m_areTicksApart = false;
    QListWidgetItem *m_pressed = nullptr;  // on its tick box
};

// Makes a list of the languages as wide as their names, in every language of the program and at every scale: from
// `least` to `most` at 100%.
void fitToLanguageNames(QListWidget *list, int least, int most);

} // namespace chrono_text
