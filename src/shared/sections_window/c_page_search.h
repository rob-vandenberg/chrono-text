// SPDX-License-Identifier: AGPL-3.0-only
//
// CPageSearch, which finds and marks words on a page of the windows with sections of every Chrono program.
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

#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>

class QWidget;

// --- Version ------------------------------------------------------------
// c_page_search.h 0.0.40

// --- Version history ----------------------------------------------------
// v0.0.40: alsoFindBy
// v0.0.36: matchesWhole
// v0.0.34: Initial release

// Finds words in what a page shows: its headings and labels, the texts of its buttons, round buttons and tick boxes,
// and the items of its dropdowns, whatever their case. What the user typed in a field is not searched.
class CPageSearch
{
public:
    // Keeps a control that names no setting out of every search.
    static void leaveOut(QWidget *control);
    // Finds the page by these names too, which it shows nowhere.
    static void alsoFindBy(QWidget *page, const QStringList &names);
    static bool matches(const QWidget *page, const QString &words);
    // Whether the words are the whole text of a control on the page.
    static bool matchesWhole(const QWidget *page, const QString &words);

    // Marks the words on the page, and takes the marks of before away: a coloured background behind each matching
    // word, a coloured outline round a dropdown with a matching item. Empty words, or no page, leave no mark.
    void mark(const QWidget *page, const QString &words);
    // The marked control nearest the top of the page; one whose whole text is the words goes first, so Ctrl+D is found
    // before Ctrl+Del. Null when none is marked.
    QWidget *first(const QWidget *page) const;

private:
    QString m_words;
    QList<QPointer<QWidget>> m_marks;  // each lies on its control, as its child
};
