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

#include "shared/sections_window/c_row_ends.h"

#include "shared/sections_window/c_window_look.h"

#include <QHBoxLayout>
#include <QHelpEvent>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QToolTip>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// c_row_ends.cpp 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: Initial release

namespace {

// As in Keyboard Shortcuts.
constexpr int nameToText = 18;
constexpr int textToButtons = 24;
constexpr int betweenButtons = 6;
constexpr int betweenRows = 6;
constexpr int buttonSide = 24;

constexpr int hasButtonsRole = Qt::UserRole + 4;

} // namespace

CRowEnds::CRowEnds(QListWidget *list, int indent, Make make, std::function<void(int section)> choose)
    : QStyledItemDelegate(list)
    , m_list(list)
    , m_indent(indent)
    , m_make(std::move(make))
    , m_choose(std::move(choose))
{
}

void CRowEnds::addButtons()
{
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        const int section = item->data(Qt::UserRole).toInt();
        const CRowEnd end = m_make(section);
        if (end.buttons.isEmpty())
            continue;
        // As large as the row and without a colour: the clicks beside the buttons go to the list.
        auto *place = new QWidget;
        auto *line = new QHBoxLayout(place);
        line->addStretch(1);
        for (const CRowEnd::Button &each : end.buttons) {
            auto *button = new QPushButton(each.sign);
            button->setAutoDefault(false);
            button->setFocusPolicy(Qt::TabFocus);  // a click leaves the keyboard where it is
            line->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, section, clicked = each.clicked] {
                m_choose(section);
                clicked();
            });
        }
        CWindowLook::whenScaled(place, [place, line] {
            line->setContentsMargins(0, 0, CWindowLook::scaledSize(betweenButtons), 0);
            line->setSpacing(CWindowLook::scaledSize(betweenButtons));
            for (QPushButton *button : place->findChildren<QPushButton *>())
                button->setFixedSize(CWindowLook::scaledSize(buttonSide), CWindowLook::scaledSize(buttonSide));
        });
        m_list->setItemWidget(item, place);
    }
    refresh();
}

void CRowEnds::refresh()
{
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        const CRowEnd end = m_make(item->data(Qt::UserRole).toInt());
        item->setData(textRole, end.text);
        item->setData(isGrayRole, end.isGray);
        item->setData(hasButtonsRole, !end.buttons.isEmpty());
        const QList<QPushButton *> all = buttons(row);
        for (qsizetype place = 0; place < std::min(all.size(), end.buttons.size()); ++place) {
            all[place]->setEnabled(end.buttons[place].isEnabled);
            // A gray one would swallow a click, which so chooses the row.
            all[place]->setAttribute(Qt::WA_TransparentForMouseEvents, !end.buttons[place].isEnabled);
        }
    }
}

void CRowEnds::measure(int sections)
{
    m_textWidth = 0;
    m_mostButtons = 0;
    m_height = 0;
    for (int section = 0; section < sections; ++section) {
        const CRowEnd end = m_make(section);
        m_textWidth = std::max(m_textWidth, m_list->fontMetrics().horizontalAdvance(end.text));
        m_mostButtons = std::max(m_mostButtons, end.buttons.size());
        m_height += std::max(m_list->fontMetrics().height(), rowHeight(!end.buttons.isEmpty()));
    }
    if (const int height = rowHeight(true); height != m_rowHeight) {
        m_rowHeight = height;
        emit sizeHintChanged({});  // another scaling
    }
    m_list->viewport()->update();
}

int CRowEnds::rowHeight(bool hasButtons)
{
    return CWindowLook::scaledSize(buttonSide) + (hasButtons ? CWindowLook::scaledSize(betweenRows) : 0);
}

int CRowEnds::width() const
{
    return CWindowLook::scaledSize(nameToText) + m_textWidth + CWindowLook::scaledSize(textToButtons)
           + static_cast<int>(m_mostButtons) * (CWindowLook::scaledSize(buttonSide) + CWindowLook::scaledSize(betweenButtons));
}

QList<QPushButton *> CRowEnds::buttons(int row) const
{
    const QWidget *place = m_list->itemWidget(m_list->item(row));
    return place == nullptr ? QList<QPushButton *>() : place->findChildren<QPushButton *>();
}

CRowEnds::Places CRowEnds::places(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QRect row = option.rect;
    if (index.data(isIndentedRole).toBool())
        row.setLeft(row.left() + CWindowLook::scaledSize(m_indent));
    const int buttonsLeft = option.rect.right() + 1 - static_cast<int>(m_mostButtons) * (CWindowLook::scaledSize(buttonSide) + CWindowLook::scaledSize(betweenButtons));
    const int height = std::min(row.height(), QStyledItemDelegate::sizeHint(option, index).height());
    const int top = row.top() + (row.height() - height) / 2;
    Places found;
    found.name = QRect(QPoint(row.left(), top), QPoint(buttonsLeft - CWindowLook::scaledSize(betweenButtons) - 1, top + height - 1));
    found.text = QRect(buttonsLeft - CWindowLook::scaledSize(textToButtons) - m_textWidth, top, m_textWidth, height);
    const int margin = m_list->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, &option, m_list) + 1;
    const int room = found.text.left() - CWindowLook::scaledSize(nameToText) - row.left() - margin;
    found.shown = option.fontMetrics.elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideRight, std::max(0, room));
    return found;
}

void CRowEnds::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem name = option;
    initStyleOption(&name, index);
    const Places found = places(name, index);
    name.rect = found.name;
    name.text = found.shown;
    m_list->style()->drawControl(QStyle::CE_ItemViewItem, &name, painter, m_list);
    const bool isChosen = (option.state & QStyle::State_Selected) != 0;
    const bool isGray = index.data(isGrayRole).toBool();
    const QPalette::ColorGroup group = (option.state & QStyle::State_Active) != 0 ? QPalette::Active : QPalette::Inactive;
    painter->save();
    painter->setFont(name.font);
    painter->setPen(name.palette.color(group, isChosen ? QPalette::HighlightedText : isGray ? QPalette::PlaceholderText : QPalette::Text));
    painter->drawText(found.text, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, index.data(textRole).toString());
    painter->restore();
}

QSize CRowEnds::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QSize size = QStyledItemDelegate::sizeHint(option, index);
    // Never wider than the list: the name ends in dots.
    return {0, std::max(size.height(), rowHeight(index.data(hasButtonsRole).toBool()))};
}

bool CRowEnds::helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    const QString name = index.data(Qt::DisplayRole).toString();
    if (event->type() != QEvent::ToolTip || !index.isValid() || places(option, index).shown == name)
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    QToolTip::showText(event->globalPos(), name.toHtmlEscaped(), view);
    return true;
}
