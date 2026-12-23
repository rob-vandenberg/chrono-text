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

#include "tabs/tab_switcher.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QHeaderView>
#include <QKeyEvent>
#include <QPixmap>
#include <QScrollBar>
#include <QTreeWidget>
#include <QWindow>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// tab_switcher.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Our own modal in place of Qt's
// v1.1.153: The chosen tab shows as chosen while the text has the focus
// v1.0.133: Uses the Chrono C++ library
// v0.2.82: Initial release

namespace chrono_text {

namespace {

constexpr int iconSide = 16;    // pixels at 100%
constexpr int columnGap = 24;
constexpr int widest = 800;
constexpr double largestPart = 0.8;  // of the window

} // namespace

TabSwitcher::TabSwitcher(DocumentTabs *tabs, QWidget *window, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_window(window)
    , m_list(new QTreeWidget(window))
{
    m_list->hide();
    m_list->setFocusPolicy(Qt::NoFocus);  // the keys keep going to the text area, and from there to this object
    m_list->setProperty("chronoShowsFocus", true);  // the library then shows the row as focused
    m_list->setColumnCount(2);
    m_list->header()->hide();
    m_list->header()->setStretchLastSection(true);
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setAllColumnsShowFocus(true);
    m_list->setTextElideMode(Qt::ElideMiddle);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(m_list, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) {
        m_place = m_list->indexOfTopLevelItem(item);
        finish(true);
    });
    const auto use = [this](Document *document) {
        if (!m_order.empty())
            return;
        std::erase_if(m_recent, [document](const QPointer<Document> &each) { return each.isNull() || each == document; });
        m_recent.insert(m_recent.begin(), document);
    };
    connect(m_tabs, &DocumentTabs::currentChanged, this, use);
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, [this] {
        if (!m_order.empty())
            finish(false);  // another tab came or went
    });
    if (m_tabs->current() != nullptr)
        use(m_tabs->current());
    qApp->installEventFilter(this);
}

std::vector<Document *> TabSwitcher::order() const
{
    const std::vector<Document *> all = m_tabs->documents();
    if (!m_tabs->settings().switchesToRecent)
        return all;
    std::vector<Document *> order;
    for (const QPointer<Document> &each : m_recent) {
        if (!each.isNull())
            order.push_back(each);
    }
    for (Document *each : all) {
        if (std::find(order.begin(), order.end(), each) == order.end())
            order.push_back(each);
    }
    return order;
}

bool TabSwitcher::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type == QEvent::WindowDeactivate && watched == m_window && !m_order.empty())
        finish(false);
    if (type != QEvent::KeyPress && type != QEvent::KeyRelease && type != QEvent::ShortcutOverride)
        return false;
    const auto *widget = qobject_cast<const QWidget *>(watched);
    const bool isHere = watched == m_window->windowHandle() || (widget != nullptr && widget->window() == m_window);
    if (!isHere || QApplication::activePopupWidget() != nullptr || CWindowBlocker::current() != nullptr)
        return false;
    const auto &key = *static_cast<QKeyEvent *>(event);
    if (type == QEvent::ShortcutOverride) {
        // While the list is open its keys are no shortcuts.
        if (m_order.empty())
            return false;
        event->accept();
        return true;
    }
    if (type == QEvent::KeyRelease) {
        if (key.key() == Qt::Key_Control && !m_order.empty())
            finish(true);
        return false;
    }
    return takeKey(key);
}

bool TabSwitcher::takeKey(const QKeyEvent &key)
{
    const bool isTab = key.key() == Qt::Key_Tab || key.key() == Qt::Key_Backtab;
    if (isTab && (key.modifiers() & ~Qt::ShiftModifier) == Qt::ControlModifier) {
        step(key.key() == Qt::Key_Backtab || key.modifiers().testFlag(Qt::ShiftModifier) ? -1 : 1);
        return true;
    }
    if (!m_list->isVisible())
        return false;
    switch (key.key()) {
    case Qt::Key_Down:
    case Qt::Key_Right:
        step(1);
        break;
    case Qt::Key_Up:
    case Qt::Key_Left:
        step(-1);
        break;
    case Qt::Key_Escape:
        finish(false);
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        finish(true);
        break;
    default:
        break;
    }
    return true;
}

void TabSwitcher::step(int by)
{
    if (m_order.empty()) {
        const std::vector<Document *> all = order();
        if (all.size() < 2)
            return;
        m_order.assign(all.begin(), all.end());
        m_place = static_cast<int>(std::find(all.begin(), all.end(), m_tabs->current()) - all.begin());
        emit started();
        if (m_tabs->settings().switchesWithList)
            showList();
    }
    const int count = static_cast<int>(m_order.size());
    choose((m_place + by + count) % count);
}

void TabSwitcher::choose(int place)
{
    m_place = place;
    if (m_list->isVisible()) {
        m_list->setCurrentItem(m_list->topLevelItem(place));
        return;
    }
    if (Document *document = m_order[static_cast<std::size_t>(place)])
        m_tabs->setCurrent(document);
}

void TabSwitcher::finish(bool isTaken)
{
    const std::vector<QPointer<Document>> all = std::exchange(m_order, {});
    const bool hadList = m_list->isVisible();
    m_list->hide();
    Document *chosen = hadList && !isTaken ? nullptr : all[static_cast<std::size_t>(m_place)].data();
    if (chosen == nullptr)
        return;
    if (chosen != m_tabs->current()) {
        m_tabs->setCurrent(chosen);
        return;
    }
    // Without the list it is there already: now it is the one used last.
    std::erase_if(m_recent, [chosen](const QPointer<Document> &each) { return each.isNull() || each == chosen; });
    m_recent.insert(m_recent.begin(), chosen);
}

void TabSwitcher::showList()
{
    m_list->clear();
    m_list->setIconSize(QSize(scaledSize(iconSide), scaledSize(iconSide)));
    QPixmap nothing(m_list->iconSize());  // the names stay below each other
    nothing.fill(Qt::transparent);
    for (const QPointer<Document> &document : m_order) {
        const QString folder = document->isNew() ? QString() : QDir::toNativeSeparators(QFileInfo(document->path()).path());
        auto *row = new QTreeWidgetItem(m_list, {document->displayName(), folder});
        const QIcon icon = m_tabs->iconOf(document);
        row->setIcon(0, icon.isNull() ? QIcon(nothing) : icon);
    }
    const QSize room = m_window->size() * largestPart;
    m_list->resizeColumnToContents(0);
    m_list->resizeColumnToContents(1);
    const int most = std::min(room.width(), scaledSize(widest));
    const int names = std::min(m_list->columnWidth(0) + scaledSize(columnGap), most * 2 / 3);
    const int frame = 2 * m_list->frameWidth();
    const int rowHeight = m_list->visualItemRect(m_list->topLevelItem(0)).height();
    const int wanted = static_cast<int>(m_order.size()) * rowHeight + frame;
    const int height = std::min(wanted, room.height());
    const int bar = wanted > height ? m_list->verticalScrollBar()->sizeHint().width() : 0;
    const int width = std::min(most, names + m_list->columnWidth(1) + scaledSize(columnGap) + frame + bar);
    m_list->setColumnWidth(0, names);
    m_list->resize(width, height);
    m_list->move((m_window->width() - width) / 2, (m_window->height() - height) / 2);
    m_list->show();
    m_list->raise();
}

} // namespace chrono_text
