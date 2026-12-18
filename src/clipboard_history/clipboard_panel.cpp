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

#include "clipboard_history/clipboard_panel.h"

#include "clipboard_history/clipboard_history.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>

#include <QClipboard>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QListWidget>
#include <QMenu>
#include <QScrollBar>
#include <QTextDocument>

#include <algorithm>

// --- Version ------------------------------------------------------------
// clipboard_panel.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.78: Initial release

namespace chrono_text {

namespace {

constexpr int smallestWidth = 60;
constexpr int smallestHeight = 40;
constexpr int firstWidth = 280;

// A text of blanks alone shows these as signs, or the line would be empty.
QString lineOf(const QString &text)
{
    constexpr qsizetype longest = 500;  // characters: wider than any panel
    const QString line = text.left(longest).simplified();
    if (!line.isEmpty())
        return line;
    QString signs = text.left(longest);
    return signs.replace(QStringLiteral("\r\n"), QStringLiteral("\u21B5")).replace(u'\n', u'\u21B5').replace(u'\r', u'\u21B5').replace(u'\t', u'\u2192').replace(u' ', u'\u00B7');
}

QString hintOf(const QString &text)
{
    constexpr qsizetype longest = 1000;
    constexpr qsizetype mostLines = 20;
    const QStringList lines = text.left(longest).split(u'\n');
    const QString beginning = lines.mid(0, mostLines).join(u'\n');
    return Qt::convertFromPlainText(beginning.size() < text.size() ? beginning + QStringLiteral("...") : beginning, Qt::WhiteSpacePre);
}

} // namespace

ClipboardPanel::ClipboardPanel(ClipboardHistory *history, DocumentTabs *tabs, std::function<void(const QByteArray &)> paste, QSettings *settings, QMainWindow *window)
    : DockPanel(QStringLiteral("clipboard-history"), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea, Qt::RightDockWidgetArea, firstWidth, settings, window)
    , m_history(history)
    , m_tabs(tabs)
    , m_paste(std::move(paste))
    , m_list(new QListWidget)
{
    m_list->setUniformItemSizes(true);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // a long text is shortened
    m_list->setTextElideMode(Qt::ElideRight);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    setScaledMinimumWidth(m_list, smallestWidth);
    setScaledMinimumHeight(m_list, smallestHeight);
    setWidget(m_list);
    showTranslated(this, [this] { setWindowTitle(tr("Clipboard History")); });
    m_list->installEventFilter(this);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](const QListWidgetItem *item) { pasteRow(m_list->row(item)); });
    connect(m_list, &QWidget::customContextMenuRequested, this, [this](const QPoint &place) { showMenu(m_list->viewport()->mapToGlobal(place)); });
    connect(m_history, &ClipboardHistory::changed, this, &ClipboardPanel::showTexts);
    connect(this, &DockPanel::closed, this, [this] { m_tabs->current()->textArea()->setFocus(); });
    showTexts();
}

void ClipboardPanel::showTexts()
{
    const QStringList &texts = m_history->texts();
    // Who is in the list keeps the chosen text, also when it moves or others come above it; a removed one gives the next. Else the newest is chosen.
    const bool isInUse = isVisible() && window()->focusWidget() == m_list && m_list->currentItem() != nullptr;
    const int row = isInUse ? m_list->currentRow() : 0;
    const qsizetype sameText = isInUse ? texts.indexOf(m_list->currentItem()->data(Qt::UserRole).toString()) : -1;
    const int place = isInUse ? m_list->verticalScrollBar()->value() : 0;
    m_list->clear();
    for (const QString &text : texts) {
        auto *item = new QListWidgetItem(lineOf(text), m_list);
        item->setToolTip(hintOf(text));
        item->setData(Qt::UserRole, text);
    }
    m_list->verticalScrollBar()->setValue(place);
    if (!texts.isEmpty())
        m_list->setCurrentRow(sameText >= 0 ? static_cast<int>(sameText) : std::min(row, static_cast<int>(texts.size()) - 1));
}

void ClipboardPanel::pasteRow(int row)
{
    if (row < 0 || row >= m_history->texts().size())
        return;
    m_paste(m_history->texts()[row].toUtf8());
    m_tabs->current()->textArea()->setFocus();
}

void ClipboardPanel::copyRow(int row) const
{
    if (row >= 0 && row < m_history->texts().size())
        QGuiApplication::clipboard()->setText(m_history->texts()[row]);
}

QMenu *ClipboardPanel::showMenu(const QPoint &place)
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto add = [this, menu](const QString &text, const std::function<void()> &run) {
        QAction *action = menu->addAction(text);
        action->setEnabled(m_list->count() > 0);
        connect(action, &QAction::triggered, this, run);
    };
    add(tr("Copy"), [this] { copyRow(m_list->currentRow()); });
    add(tr("Delete"), [this] { m_history->remove(m_list->currentRow()); });
    menu->addSeparator();
    add(tr("Clear All"), [this] { m_history->clear(); });
    menu->popup(place);
    return menu;
}

bool ClipboardPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_list || (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride))
        return DockPanel::eventFilter(watched, event);
    auto *press = static_cast<QKeyEvent *>(event);
    const bool isDelete = press->key() == Qt::Key_Delete && press->modifiers() == Qt::NoModifier;
    const bool isCopy = press->matches(QKeySequence::Copy);
    if (event->type() == QEvent::ShortcutOverride) {
        // Or the Edit menu takes these for the text.
        if (isDelete || isCopy)
            event->accept();
        return isDelete || isCopy;
    }
    if (isDelete)
        m_history->remove(m_list->currentRow());
    else if (isCopy)
        copyRow(m_list->currentRow());
    else if (press->key() == Qt::Key_Return || press->key() == Qt::Key_Enter)
        pasteRow(m_list->currentRow());
    else if (press->key() == Qt::Key_Escape)
        m_tabs->current()->textArea()->setFocus();
    else
        return DockPanel::eventFilter(watched, event);
    return true;
}

} // namespace chrono_text
