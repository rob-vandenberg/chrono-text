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

#include "character_panel/character_panel.h"

#include "character_panel/character_list.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>

#include <QHeaderView>
#include <QKeyEvent>
#include <QTreeWidget>

// --- Version ------------------------------------------------------------
// character_panel.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.78: Initial release

namespace chrono_text {

namespace {

constexpr int smallestWidth = 60;
constexpr int smallestHeight = 40;
constexpr int firstWidth = 400;
constexpr int characterColumn = 2;
constexpr int columnCount = 6;

} // namespace

CharacterPanel::CharacterPanel(DocumentTabs *tabs, std::function<void(const QByteArray &)> insert, QSettings *settings, QMainWindow *window)
    : DockPanel(QStringLiteral("characters"), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea, Qt::RightDockWidgetArea, firstWidth, settings, window)
    , m_tabs(tabs)
    , m_insert(std::move(insert))
    , m_list(new QTreeWidget)
{
    m_list->setColumnCount(columnCount);
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->setAlternatingRowColors(true);
    // A cell is chosen, not a row: Enter puts in what is in that column.
    m_list->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_list->header()->setSectionsMovable(false);
    m_list->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_list->header()->setStretchLastSection(true);
    setScaledMinimumWidth(m_list, smallestWidth);
    setScaledMinimumHeight(m_list, smallestHeight);
    setWidget(m_list);
    showTranslated(this, [this] {
        setWindowTitle(tr("Character Panel"));
        m_list->setHeaderLabels({tr("Value"), tr("Hex"), tr("Character"), tr("HTML Name"), tr("HTML Decimal"), tr("HTML Hexadecimal")});
    });
    m_list->installEventFilter(this);
    connect(m_list, &QTreeWidget::itemDoubleClicked, this, &CharacterPanel::insertAt);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &CharacterPanel::showCharacters);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &CharacterPanel::showCharacters);
    connect(this, &DockPanel::closed, this, [this] { m_tabs->current()->textArea()->setFocus(); });
    showCharacters();
}

void CharacterPanel::showCharacters()
{
    const Document *document = m_tabs->current();
    const QString encoding = listedEncoding(document == nullptr ? QString() : document->encoding());
    if (encoding == m_encoding)
        return;
    m_encoding = encoding;
    const bool isFirst = m_list->topLevelItemCount() == 0;
    for (const ListedCharacter &one : listedCharacters(encoding)) {
        // The rows stay, and with them the chosen one and the place of the list.
        QTreeWidgetItem *row = isFirst ? new QTreeWidgetItem(m_list) : m_list->topLevelItem(one.value);
        const QStringList texts{QString::number(one.value), QStringLiteral("%1").arg(one.value, 2, 16, QLatin1Char('0')).toUpper(), one.shown, one.htmlName, one.htmlDecimal, one.htmlHexadecimal};
        for (int column = 0; column < columnCount; ++column)
            row->setText(column, texts[column]);
        row->setData(characterColumn, Qt::UserRole, one.character);
    }
    if (isFirst)
        m_list->setCurrentItem(m_list->topLevelItem(0), characterColumn);
}

void CharacterPanel::insertAt(const QTreeWidgetItem *row, int column)
{
    if (row == nullptr)
        return;
    const QString text = column == characterColumn ? row->data(column, Qt::UserRole).toString() : row->text(column);
    m_insert(text.toUtf8());
    m_tabs->current()->textArea()->setFocus();
}

bool CharacterPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_list && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            insertAt(m_list->currentItem(), m_list->currentColumn());
            return true;
        }
        if (key == Qt::Key_Escape) {
            m_tabs->current()->textArea()->setFocus();
            return true;
        }
    }
    return DockPanel::eventFilter(watched, event);
}

} // namespace chrono_text
