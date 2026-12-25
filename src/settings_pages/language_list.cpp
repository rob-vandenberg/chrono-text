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

#include "settings_pages/language_list.h"

#include "chrono/look/program_scale.h"
#include "chrono/look/scaled_sizes.h"
#include "documents/languages.h"
#include "language_switch.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFontMetricsF>
#include <QMouseEvent>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QtMath>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// language_list.cpp 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: A row can be gray
// v1.3.176: A list as wide as the names of the languages
// v0.1.63: A click on a tick box can leave the chosen language as it is; Normal Text has no tick box
// v0.1.57: Initial release

namespace chrono_text {

using chrono::scaledSize;
using chrono::whenScaled;

namespace {

constexpr int grayRole = Qt::UserRole + 1;

class RowDrawer : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        if (index.data(grayRole).toBool())
            option->state &= ~QStyle::State_Enabled;
    }
};

} // namespace

LanguageList::LanguageList(bool hasNormalText, Qt::CheckState state)
{
    setItemDelegate(new RowDrawer(this));
    for (const LanguageInfo &language : languages::all()) {
        if (language.name == languages::normal && !hasNormalText)
            continue;
        auto *item = new QListWidgetItem(this);
        item->setData(Qt::UserRole, language.name);
        if (language.name != languages::normal)  // always in the menu
            item->setCheckState(state);
    }
    nameLanguages();
}

void LanguageList::changeEvent(QEvent *event)
{
    QListWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        nameLanguages();
}

void LanguageList::setGray(QListWidgetItem *item, bool isGray)
{
    item->setData(grayRole, isGray);
    item->setFlags(item->flags().setFlag(Qt::ItemIsUserCheckable, !isGray));
}

bool LanguageList::isGray(const QListWidgetItem *item)
{
    return item->data(grayRole).toBool();
}

QRect LanguageList::tickBox(const QListWidgetItem *item) const
{
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.rect = visualItemRect(item);
    option.features |= QStyleOptionViewItem::HasCheckIndicator | QStyleOptionViewItem::HasDisplay;
    option.text = item->text();
    return style()->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &option, this);
}

QListWidgetItem *LanguageList::itemWithTickBoxAt(const QPoint &place) const
{
    QListWidgetItem *item = m_areTicksApart ? itemAt(place) : nullptr;
    return item != nullptr && item->data(Qt::CheckStateRole).isValid() && item->flags().testFlag(Qt::ItemIsUserCheckable) && tickBox(item).contains(place) ? item : nullptr;
}

void LanguageList::mousePressEvent(QMouseEvent *event)
{
    m_pressed = event->button() == Qt::LeftButton ? itemWithTickBoxAt(event->position().toPoint()) : nullptr;
    if (m_pressed == nullptr)
        QListWidget::mousePressEvent(event);
}

void LanguageList::mouseReleaseEvent(QMouseEvent *event)
{
    QListWidgetItem *pressed = std::exchange(m_pressed, nullptr);
    if (pressed == nullptr)
        QListWidget::mouseReleaseEvent(event);
    else if (itemWithTickBoxAt(event->position().toPoint()) == pressed)
        pressed->setCheckState(pressed->checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked);
}

void LanguageList::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && itemWithTickBoxAt(event->position().toPoint()) != nullptr)
        mousePressEvent(event);  // two quick clicks are two clicks
    else
        QListWidget::mouseDoubleClickEvent(event);
}

void LanguageList::nameLanguages()
{
    const QSignalBlocker quiet(this);  // another name is no other choice
    for (int row = 0; row < count(); ++row)
        item(row)->setText(QCoreApplication::translate("Menu", languages::find(item(row)->data(Qt::UserRole).toString())->menuText));
}

void fitToLanguageNames(QListWidget *list, int least, int most)
{
    const auto fit = [list, least, most] {
        const QFontMetricsF metrics(list->font(), list);
        qreal widestName = 0;
        for (const LanguageInfo &language : languages::all())
            widestName = std::max(widestName, metrics.horizontalAdvance(QCoreApplication::translate("Menu", language.menuText)));
        const int widest = qCeil(widestName);
        const QStyle *style = list->style();
        const int besideText = style->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, list) + 1;
        const bool hasTicks = dynamic_cast<LanguageList *>(list) != nullptr;
        const int tick = hasTicks ? style->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, list) + 2 * besideText : 0;
        const int needed = widest + 2 * besideText + tick + 2 * list->frameWidth() + list->verticalScrollBar()->sizeHint().width();
        list->setMinimumWidth(std::clamp(needed, scaledSize(least), scaledSize(most)));
        list->setMaximumWidth(scaledSize(most));
    };
    whenScaled(list, fit);
    showTranslated(list, fit);
}

} // namespace chrono_text
