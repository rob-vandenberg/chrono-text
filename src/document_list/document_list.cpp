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

#include "document_list/document_list.h"

#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "files_on_disk/shown_path.h"
#include "language_switch.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"
#include "tabs/tab_commands.h"

#include <QCollator>
#include <QContextMenuEvent>
#include <QFileInfo>
#include <QHeaderView>
#include <QMenu>
#include <QPainter>
#include <QScrollBar>
#include <QSettings>
#include <QStyledItemDelegate>

#include <algorithm>

// --- Version ------------------------------------------------------------
// document_list.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.1.153: The line between the areas in the colour of separators in a window
// v1.0.133: Uses the Chrono C++ library
// v0.2.101: A tab color that the theme has switched off
// v0.2.84: Initial release

namespace chrono_text {

namespace {

const QString extensionKey = QStringLiteral("document-list/extension");
const QString folderKey = QStringLiteral("document-list/folder");
const QString groupKey = QStringLiteral("document-list/grouped");
const QString widthsKey = QStringLiteral("document-list/widths");
constexpr int tabRole = Qt::UserRole;  // its place in m_rows
constexpr int areaRole = Qt::UserRole + 1;
constexpr int iconSide = 16;     // pixels at 100%
constexpr int lineHeight = 9;    // of the row with the line between the areas
constexpr std::array<int, DocumentList::Columns> firstWidths{130, 45, 120};

// The row between the two areas is a line, and a chosen row shows as chosen.
class RowDrawer : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        if (index.siblingAtColumn(0).data(areaRole).isValid()) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        painter->setPen(coloursOf(option.widget).colour(ColourRole::WindowSeparator));
        painter->drawLine(option.rect.left(), option.rect.center().y(), option.rect.right(), option.rect.center().y());
    }

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        // The library draws a chosen row without the focus as a grey one, and the color of the tab would go over it.
        if (option->state.testFlag(QStyle::State_Selected))
            option->backgroundBrush = QBrush();
    }
};

} // namespace

DocumentList::DocumentList(const ChosenTabs::Parts &parts, TabCommands *commands, QSettings *settings)
    : m_parts(parts)
    , m_commands(commands)
    , m_settings(settings)
{
    setItemDelegate(new RowDrawer(this));
    setColumnCount(Columns);
    setRootIsDecorated(false);
    setAllColumnsShowFocus(true);
    setSelectionMode(ExtendedSelection);
    setTextElideMode(Qt::ElideMiddle);
    setEditTriggers(NoEditTriggers);
    QStringList widths;
    if (m_settings != nullptr) {
        m_hasExtension = m_settings->value(extensionKey, true).toBool();
        m_hasFolder = m_settings->value(folderKey, true).toBool();
        m_isGrouped = m_settings->value(groupKey, true).toBool();
        widths = m_settings->value(widthsKey).toStringList();
    }
    header()->setSectionsMovable(false);
    header()->setSectionsClickable(true);
    header()->setStretchLastSection(true);
    header()->setContextMenuPolicy(Qt::CustomContextMenu);
    whenScaled(this, [this, widths, isFirst = true, scale = programScale()]() mutable {
        m_isShowing = true;
        setIconSize(QSize(scaledSize(iconSide), scaledSize(iconSide)));
        for (int column = 0; column < Columns; ++column) {
            const int kept = isFirst ? widths.value(column).toInt() : 0;
            header()->resizeSection(column, isFirst ? scaledSize(kept > 0 ? kept : firstWidths.at(static_cast<std::size_t>(column)))
                                                    : header()->sectionSize(column) * programScale() / scale);
        }
        isFirst = false;
        scale = programScale();
        m_isShowing = false;
        refresh();
    });
    showTranslated(this, [this] {
        setHeaderLabels({tr("Name"), tr("Ext."), tr("Path")});
        refresh();
    });
    showHead();
    connect(header(), &QHeaderView::sectionClicked, this, &DocumentList::sortBy);
    connect(header(), &QHeaderView::sectionResized, this, &DocumentList::keepWidths);
    connect(header(), &QWidget::customContextMenuRequested, this, [this](const QPoint &place) { showHeadMenu(header()->mapToGlobal(place)); });
    connect(this, &QTreeWidget::itemClicked, this, [this](const QTreeWidgetItem *row) {
        if (QGuiApplication::keyboardModifiers() == Qt::NoModifier)
            openRow(row);
    });
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &DocumentList::refresh);
    connect(m_parts.tabs, &DocumentTabs::arrangementChanged, this, &DocumentList::refresh);
    connect(m_parts.tabs, &DocumentTabs::documentChanged, this, &DocumentList::refresh);
    connect(m_commands, &TabCommands::colorsChanged, this, &DocumentList::refresh);
}

void DocumentList::showHead()
{
    setColumnHidden(Extension, !m_hasExtension);
    setColumnHidden(Folder, !m_hasFolder);
    header()->setSortIndicatorShown(m_sortedBy >= 0);
    if (m_sortedBy >= 0)
        header()->setSortIndicator(m_sortedBy, m_order);
}

void DocumentList::refresh()
{
    if (m_waits || !isVisible())
        return;
    m_waits = true;
    QMetaObject::invokeMethod(this, &DocumentList::showRows, Qt::QueuedConnection);
}

void DocumentList::showEvent(QShowEvent *event)
{
    QTreeWidget::showEvent(event);
    m_shownCurrent = {};
    refresh();
}

void DocumentList::changeEvent(QEvent *event)
{
    QTreeWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        refresh();
}

QString DocumentList::textOf(const Document *document, int column) const
{
    const QString name = document->displayName();
    const QFileInfo file(name);
    // ".bashrc" is a name, and no extension.
    const bool hasExtension = !document->isNew() && !file.completeBaseName().isEmpty() && !file.suffix().isEmpty();
    switch (column) {
    case Name:
        return m_hasExtension && hasExtension ? file.completeBaseName() : name;
    case Extension:
        return hasExtension ? file.suffix() : QString();
    default:
        return document->isNew() ? QString() : shownPath(QFileInfo(document->path()).absolutePath());
    }
}

std::vector<DocumentList::Tab> DocumentList::sorted(std::vector<Tab> tabs) const
{
    if (m_sortedBy < 0)
        return tabs;
    QCollator order;
    order.setCaseSensitivity(Qt::CaseInsensitive);
    order.setNumericMode(true);  // 2 before 10
    std::stable_sort(tabs.begin(), tabs.end(), [&](const Tab &one, const Tab &other) {
        const int compared = order.compare(textOf(one.first, m_sortedBy), textOf(other.first, m_sortedBy));
        return m_order == Qt::AscendingOrder ? compared < 0 : compared > 0;
    });
    return tabs;
}

QTreeWidgetItem *DocumentList::addRow(const Tab &tab)
{
    const auto &[document, area] = tab;
    auto *row = new QTreeWidgetItem(this);
    row->setData(0, tabRole, static_cast<int>(m_rows.size()));
    m_rows.emplace_back(document, area);
    row->setData(0, areaRole, area);
    const QString whole = document->isNew() ? document->displayName() : shownPath(document->path());
    for (int column = 0; column < Columns; ++column) {
        row->setText(column, textOf(document, column));
        row->setToolTip(column, whole);
        const int number = document->tabColor();
        if (const QColor color = number > 0 ? m_commands->colors().at(static_cast<std::size_t>(number - 1)) : QColor(); color.isValid()) {
            row->setBackground(column, color);
            row->setForeground(column, palette().color(QPalette::WindowText));  // what the colors are made for
        }
    }
    QIcon icon = m_parts.tabs->iconOf(document);
    if (icon.isNull()) {
        // The names stand below each other.
        QPixmap empty(iconSize());
        empty.fill(Qt::transparent);
        icon = QIcon(empty);
    }
    row->setIcon(Name, icon);
    return row;
}

void DocumentList::showRows()
{
    m_waits = false;
    DocumentTabs *tabs = m_parts.tabs;
    const std::vector<Tab> before = chosen();
    const Tab wasAt = tabOf(currentItem());
    const int place = verticalScrollBar()->value();
    const Tab current{tabs->current(), tabs->areaInUse()};
    const bool isOther = std::exchange(m_shownCurrent, current) != current;
    std::array<std::vector<Tab>, 2> groups;
    for (int area = 0; area < 2; ++area) {
        for (Document *document : tabs->documentsIn(area)) {
            if (m_isGrouped)
                groups.at(static_cast<std::size_t>(area)).emplace_back(document, area);
            else if (area == 0 || !tabs->isCloned(document))
                groups[0].emplace_back(document, area);
        }
    }
    m_isShowing = true;
    clear();
    m_rows.clear();
    for (std::size_t group = 0; group < groups.size(); ++group) {
        if (group == 1 && !groups[1].empty()) {
            auto *line = new QTreeWidgetItem(this);
            line->setFlags(Qt::NoItemFlags);
            line->setSizeHint(0, QSize(0, scaledSize(lineHeight)));
            line->setFirstColumnSpanned(true);
        }
        for (const Tab &tab : sorted(groups.at(group))) {
            QTreeWidgetItem *row = addRow(tab);
            if (!isOther && tab == wasAt)
                setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
            if (!isOther && std::find(before.begin(), before.end(), tab) != before.end())
                row->setSelected(true);
        }
    }
    verticalScrollBar()->setValue(place);
    m_isShowing = false;
    if (isOther || selectedItems().isEmpty())
        chooseCurrent();
}

void DocumentList::chooseCurrent()
{
    DocumentTabs *tabs = m_parts.tabs;
    for (int index = 0; index < topLevelItemCount(); ++index) {
        QTreeWidgetItem *row = topLevelItem(index);
        const auto [document, area] = tabOf(row);
        if (document == nullptr || document != tabs->current() || (m_isGrouped && area != tabs->areaInUse()))
            continue;
        setCurrentItem(row, 0, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        scrollToItem(row);
        return;
    }
}

std::pair<Document *, int> DocumentList::tabOf(const QTreeWidgetItem *row) const
{
    if (row == nullptr || !row->data(0, areaRole).isValid())
        return {nullptr, 0};
    const auto &[document, area] = m_rows.at(static_cast<std::size_t>(row->data(0, tabRole).toInt()));
    // It can have closed or moved a moment ago.
    if (document.isNull() || m_parts.tabs->textAreaOf(document, area) == nullptr)
        return {nullptr, 0};
    return {document, area};
}

std::vector<DocumentList::Tab> DocumentList::chosen() const
{
    std::vector<Tab> tabs;
    for (int index = 0; index < topLevelItemCount(); ++index) {
        const QTreeWidgetItem *row = topLevelItem(index);
        if (const Tab tab = tabOf(row); row->isSelected() && tab.first != nullptr)
            tabs.push_back(tab);
    }
    return tabs;
}

void DocumentList::sortBy(int column)
{
    if (column != m_sortedBy) {
        m_sortedBy = column;
        m_order = Qt::AscendingOrder;
    } else if (m_order == Qt::AscendingOrder) {
        m_order = Qt::DescendingOrder;
    } else {
        m_sortedBy = -1;
    }
    showHead();
    refresh();
}

void DocumentList::openRow(const QTreeWidgetItem *row)
{
    const auto [document, area] = tabOf(row);
    if (document == nullptr)
        return;
    const bool isThere = document == m_parts.tabs->current() && area == m_parts.tabs->areaInUse();
    m_parts.tabs->setCurrent(document, m_isGrouped ? area : -1);
    if (isThere)
        chooseCurrent();
    emit left();
}

void DocumentList::keepWidths() const
{
    if (m_isShowing || m_settings == nullptr || !isVisible())
        return;
    QStringList widths = m_settings->value(widthsKey).toStringList();
    widths.resize(Columns);
    const int last = m_hasFolder ? Folder : m_hasExtension ? Extension : Name;
    // The last one fills what is left.
    for (int column = 0; column < last; ++column) {
        if (!isColumnHidden(column))
            widths[column] = QString::number(qRound(header()->sectionSize(column) * 100.0 / programScale()));
    }
    m_settings->setValue(widthsKey, widths);
}

QMenu *DocumentList::showHeadMenu(const QPoint &place)
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName(QStringLiteral("head-menu"));
    const auto add = [this, menu](const QString &text, bool &value, const QString &key) {
        QAction *item = menu->addAction(text);
        item->setCheckable(true);
        item->setChecked(value);
        connect(item, &QAction::toggled, this, [this, &value, key](bool isOn) {
            value = isOn;
            if (m_settings != nullptr)
                m_settings->setValue(key, isOn);
            m_shownCurrent = {};
            showHead();
            if (m_sortedBy >= 0 && isColumnHidden(m_sortedBy)) {
                m_sortedBy = -1;
                showHead();
            }
            refresh();
        });
    };
    add(tr("Ext."), m_hasExtension, extensionKey);
    add(tr("Path"), m_hasFolder, folderKey);
    menu->addSeparator();
    add(tr("Group by View"), m_isGrouped, groupKey);
    menu->popup(place);
    return menu;
}

void DocumentList::showMenu(const QPoint &place)
{
    std::vector<Tab> tabs = chosen();
    if (!m_isGrouped && tabs.size() > 1) {
        // A clone has one row for both.
        for (const Tab &tab : chosen()) {
            if (m_parts.tabs->isCloned(tab.first))
                tabs.emplace_back(tab.first, 1);
        }
    }
    if (tabs.size() > 1) {
        m_commands->openMenu(place, ChosenTabs::menuFor(m_parts, ChosenTabs::Tabs(tabs.begin(), tabs.end())));
        return;
    }
    const auto [document, area] = tabOf(currentItem());
    if (document == nullptr)
        return;
    m_parts.tabs->setCurrent(document, m_isGrouped ? area : -1);
    m_commands->openMenu(place);
}

void DocumentList::contextMenuEvent(QContextMenuEvent *event)
{
    const bool isByKey = event->reason() == QContextMenuEvent::Keyboard;
    const QTreeWidgetItem *row = isByKey ? currentItem() : itemAt(event->pos());
    if (tabOf(row).first == nullptr)
        return;
    showMenu(isByKey ? viewport()->mapToGlobal(visualItemRect(row).bottomLeft()) : event->globalPos());
}

void DocumentList::mousePressEvent(QMouseEvent *event)
{
    m_middle.reset();
    if (event->button() == Qt::MiddleButton) {
        if (const Tab tab = tabOf(itemAt(event->position().toPoint())); tab.first != nullptr)
            m_middle = tab;
        return;  // what is chosen stays
    }
    QTreeWidget::mousePressEvent(event);
}

void DocumentList::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::MiddleButton) {
        QTreeWidget::mouseReleaseEvent(event);
        return;
    }
    const std::optional<Tab> pressed = std::exchange(m_middle, std::nullopt);
    const Tab tab = tabOf(itemAt(event->position().toPoint()));
    if (!pressed.has_value() || tab.first == nullptr || *pressed != tab)
        return;
    // Without the groups a clone has one row for both.
    if (!m_isGrouped && m_parts.tabs->isCloned(tab.first))
        m_parts.files->closeTabs({{tab.first, 0}, {tab.first, 1}});
    else
        m_parts.files->closeTabs({tab});
}

void DocumentList::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && itemAt(event->position().toPoint()) == nullptr) {
        m_parts.files->newFile();
        return;
    }
    QTreeWidget::mouseDoubleClickEvent(event);
}

void DocumentList::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        openRow(currentItem());
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        emit left();
        return;
    }
    if (DocumentTabBar::isMenuKey(*event)) {
        if (const QTreeWidgetItem *row = currentItem(); row != nullptr)
            showMenu(viewport()->mapToGlobal(visualItemRect(row).bottomLeft()));
        return;
    }
    QTreeWidget::keyPressEvent(event);
}

} // namespace chrono_text
