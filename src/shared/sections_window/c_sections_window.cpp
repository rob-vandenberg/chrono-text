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

#include "shared/sections_window/c_sections_window.h"

#include "settings/program_scale.h"
#include "window_place.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QListWidget>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_sections_window.cpp 0.0.28

// --- Version history ----------------------------------------------------
// v0.0.28: Initial release

namespace chrono_text {

namespace {

constexpr int edge = 12;              // between the window edge and the content
constexpr int besideList = 18;        // between the list and the page
constexpr int aboveButtons = 24;      // above the row of buttons
constexpr int betweenButtons = 6;     // between two buttons
constexpr int listWidth = 160;        // the list at least
constexpr int afterLongestName = 12;  // room after the longest name
constexpr int indent = 18;            // a sub-section under its section

constexpr int subSectionRole = Qt::UserRole + 1;

// Draws a sub-section's row indented under its section.
class IndentedRows : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        if (index.data(subSectionRole).toBool())
            option->rect.setLeft(option->rect.left() + scaledSize(indent));
    }
};

// The scrolling page of a section. It leaves PgUp and PgDn to the window, which may use them for the sections.
class PageArea : public QScrollArea
{
public:
    using QScrollArea::QScrollArea;

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_PageUp || event->key() == Qt::Key_PageDown)
            event->ignore();
        else
            QScrollArea::keyPressEvent(event);
    }
};

QBoxLayout *buttonRow()
{
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    return row;
}

} // namespace

CSectionsWindow::CSectionsWindow(QSettings *settings, const QString &placeKey, QSize firstSize, QSize smallestSize, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_list(new QListWidget(this))
    , m_pages(new QStackedWidget(this))
    , m_listButtons(buttonRow())
    , m_pageButtons(buttonRow())
    , m_rightButtons(buttonRow())
{
    m_list->setObjectName(QStringLiteral("sections"));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->installEventFilter(this);
    m_list->setItemDelegate(new IndentedRows(m_list));
    auto *layout = new QGridLayout(this);
    layout->addWidget(m_list, 0, 0);
    layout->addWidget(m_pages, 0, 1);
    layout->addLayout(m_listButtons, 1, 0);
    auto *underPage = new QHBoxLayout;
    underPage->addLayout(m_pageButtons);
    underPage->addStretch(1);
    underPage->addLayout(m_rightButtons);
    layout->addLayout(underPage, 1, 1);
    layout->setColumnStretch(1, 1);
    layout->setRowStretch(0, 1);
    whenScaled(this, [this, layout] {
        layout->setContentsMargins(scaledSize(edge), scaledSize(edge), scaledSize(edge), scaledSize(edge));
        layout->setHorizontalSpacing(scaledSize(besideList));
        layout->setVerticalSpacing(scaledSize(aboveButtons));
        for (QBoxLayout *row : {m_listButtons, m_pageButtons, m_rightButtons})
            row->setSpacing(scaledSize(betweenButtons));
        fitList();
    });
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        setCurrentSection(m_list->item(row)->data(Qt::UserRole).toInt());
    });
    if (settings != nullptr)
        new WindowPlace(this, *settings, placeKey, firstSize, smallestSize);
}

int CSectionsWindow::addSection(const QString &name, QWidget *page, int parentSection)
{
    auto *scroll = new PageArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setWidget(page);
    m_pages->addWidget(scroll);
    const bool isSubSection = parentSection >= 0 && parentSection < sectionCount();
    m_sections.push_back({name, page, scroll, isSubSection ? parentSection : -1});
    showList();
    if (m_current < 0)
        setCurrentSection(sectionCount() - 1);
    return sectionCount() - 1;
}

void CSectionsWindow::setSectionName(int section, const QString &name)
{
    if (section < 0 || section >= sectionCount())
        return;
    m_sections[static_cast<std::size_t>(section)].name = name;
    showList();
}

int CSectionsWindow::sectionCount() const
{
    return static_cast<int>(m_sections.size());
}

int CSectionsWindow::currentSection() const
{
    return m_current;
}

void CSectionsWindow::setCurrentSection(int section)
{
    if (section < 0 || section >= sectionCount())
        return;
    // A section with sub-sections opens its first one.
    for (int other = 0; other < sectionCount(); ++other) {
        if (m_sections[static_cast<std::size_t>(other)].parent == section) {
            section = other;
            break;
        }
    }
    const bool changed = section != m_current;
    m_current = section;
    m_pages->setCurrentWidget(m_sections[static_cast<std::size_t>(section)].scroll);
    const int row = rowOf(section);
    if (m_list->currentRow() != row) {
        const QSignalBlocker quiet(m_list);
        m_list->setCurrentRow(row);
    }
    if (changed)
        emit currentSectionChanged(section);
}

void CSectionsWindow::showNextSection(int step)
{
    // A section with sub-sections opens its first one, so moving passes over its own row; going up would else stop there.
    const auto hasSubSections = [this](int section) {
        return std::any_of(m_sections.begin(), m_sections.end(), [section](const Section &other) { return other.parent == section; });
    };
    int row = m_list->currentRow() + step;
    while (row >= 0 && row < m_list->count() && hasSubSections(m_list->item(row)->data(Qt::UserRole).toInt()))
        row += step;
    if (row >= 0 && row < m_list->count())
        setCurrentSection(m_list->item(row)->data(Qt::UserRole).toInt());
}

QWidget *CSectionsWindow::page(int section) const
{
    return section < 0 || section >= sectionCount() ? nullptr : m_sections[static_cast<std::size_t>(section)].page;
}

QBoxLayout *CSectionsWindow::listButtons() const
{
    return m_listButtons;
}

QBoxLayout *CSectionsWindow::pageButtons() const
{
    return m_pageButtons;
}

QBoxLayout *CSectionsWindow::rightButtons() const
{
    return m_rightButtons;
}

QListWidget *CSectionsWindow::sectionList() const
{
    return m_list;
}

bool CSectionsWindow::eventFilter(QObject *watched, QEvent *event)
{
    // In the list, PgUp and PgDn go to the previous and the next section, not a page of rows further, as Up and Down.
    if (watched == m_list && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_PageUp || key == Qt::Key_PageDown || key == Qt::Key_Up || key == Qt::Key_Down) {
            showNextSection(key == Qt::Key_PageUp || key == Qt::Key_Up ? -1 : 1);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CSectionsWindow::showList()
{
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    // Each section, then its sub-sections indented under it; a row is known by its section, never by its words.
    for (int section = 0; section < sectionCount(); ++section) {
        if (m_sections[static_cast<std::size_t>(section)].parent >= 0)
            continue;
        auto *item = new QListWidgetItem(m_sections[static_cast<std::size_t>(section)].name, m_list);
        item->setData(Qt::UserRole, section);
        for (int sub = 0; sub < sectionCount(); ++sub) {
            if (m_sections[static_cast<std::size_t>(sub)].parent != section)
                continue;
            auto *subItem = new QListWidgetItem(m_sections[static_cast<std::size_t>(sub)].name, m_list);
            subItem->setData(Qt::UserRole, sub);
            subItem->setData(subSectionRole, true);
        }
    }
    m_list->setCurrentRow(rowOf(m_current));
    fitList();
}

void CSectionsWindow::fitList()
{
    int longest = 0;
    for (int row = 0; row < m_list->count(); ++row) {
        const QListWidgetItem *item = m_list->item(row);
        const int extra = item->data(subSectionRole).toBool() ? scaledSize(indent) : 0;
        longest = std::max(longest, m_list->fontMetrics().horizontalAdvance(item->text()) + extra);
    }
    // The room the style puts around a row's words, both sides, as the list measures it.
    QStyleOptionViewItem option;
    option.initFrom(m_list);
    const int padding = 2 * (m_list->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, &option, m_list) + 1);
    const int frame = 2 * m_list->frameWidth();
    m_list->setFixedWidth(std::max(scaledSize(listWidth), longest + padding + scaledSize(afterLongestName) + frame));
}

int CSectionsWindow::rowOf(int section) const
{
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->data(Qt::UserRole).toInt() == section)
            return row;
    }
    return -1;
}

} // namespace chrono_text
