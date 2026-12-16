// SPDX-License-Identifier: AGPL-3.0-only
//
// CRowEnds, what stands at the right of the rows of a list of sections, in every Chrono program.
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
#include <QRect>
#include <QString>
#include <QStyledItemDelegate>

#include <functional>

class QListWidget;
class QListWidgetItem;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_row_ends.h 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: Initial release

// What stands at the right of one row: a text, in one column for all rows, and small buttons with a sign.
struct CRowEnd {
    struct Button {
        QString sign;
        bool isEnabled;
        std::function<void()> clicked;
    };
    QString text;
    bool isGray = false;
    QList<Button> buttons;
};

// Draws the rows of a list with their ends. A name that has no room ends in dots and has the whole name in its hint. The end of a row belongs to
// its section, the number in Qt::UserRole.
class CRowEnds : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using Make = std::function<CRowEnd(int section)>;
    // Whether the row is indented.
    static constexpr int isIndentedRole = Qt::UserRole + 1;
    // The text at its right, and whether it is gray.
    static constexpr int textRole = Qt::UserRole + 2;
    static constexpr int isGrayRole = Qt::UserRole + 3;

    // `choose` opens the section of a button before the button does its work.
    CRowEnds(QListWidget *list, int indent, Make make, std::function<void(int section)> choose);

    // Gives every row its buttons, which do what make() says; after the list was made again.
    void addButtons();
    // Shows the ends as they are now; the buttons stay the same ones.
    void refresh();
    // Makes the columns as wide as the widest end of all `sections` sections, at the scaling and the font in use.
    void measure(int sections);
    // What a row needs besides its name.
    int width() const;
    // That of all the sections together.
    int height() const { return m_height; }
    QList<QPushButton *> buttons(int row) const;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override;

private:
    struct Places {
        QRect name;  // the part that is coloured when the row is chosen: the name and the text
        QRect text;
        QString shown;  // the name as far as it fits
    };
    static int rowHeight(bool hasButtons);
    Places places(const QStyleOptionViewItem &option, const QModelIndex &index) const;

    QListWidget *m_list;
    int m_indent;  // at 100%
    Make m_make;
    std::function<void(int section)> m_choose;
    int m_textWidth = 0;
    qsizetype m_mostButtons = 0;
    int m_height = 0;
    int m_rowHeight = 0;
};
