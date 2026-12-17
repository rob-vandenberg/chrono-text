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

#include "settings_pages/font_size_list.h"

#include <QComboBox>
#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QTimer>

// --- Version ------------------------------------------------------------
// font_size_list.cpp 0.2.119

// --- Version history ----------------------------------------------------
// v0.2.119: The list holds 5 to 16, 18 to 24 in steps of 2, 28, 36 and 48
// v0.2.115: Initial release

namespace chrono_text {

namespace {

constexpr int typingPause = 600;  // milliseconds after which a typed size counts

} // namespace

FontSizeList::FontSizeList(QComboBox *box, std::function<QString()> first)
    : QObject(box)
    , m_box(box)
    , m_first(std::move(first))
    , m_typed(new QTimer(this))
{
    m_box->setEditable(true);
    m_box->setInsertPolicy(QComboBox::NoInsert);
    m_box->setCompleter(nullptr);
    m_box->installEventFilter(this);
    m_typed->setSingleShot(true);
    m_typed->setInterval(typingPause);
    connect(m_box, &QComboBox::activated, this, &FontSizeList::take);
    connect(m_box->lineEdit(), &QLineEdit::textEdited, m_typed, qOverload<>(&QTimer::start));
    connect(m_typed, &QTimer::timeout, this, &FontSizeList::take);
    connect(m_box->lineEdit(), &QLineEdit::editingFinished, this, [this] {
        if (m_box->lineEdit()->isModified())
            take();
        emit typingEnded();
    });
}

void FontSizeList::show(std::optional<int> size, bool hasFirst)
{
    if (m_typed->isActive())
        return;  // the user is typing it
    hasFirst = hasFirst && m_first;
    m_box->blockSignals(true);
    m_box->clear();
    if (hasFirst)
        m_box->addItem(m_first());
    for (const int each : {5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 22, 24, 28, 36, 48})
        m_box->addItem(QString::number(each));
    // The keys and the wheel start from the place of the size in the list, so a typed one gets its place there too.
    int place = size ? m_box->findText(QString::number(*size)) : 0;
    if (place < 0) {
        place = hasFirst ? 1 : 0;
        while (place < m_box->count() && m_box->itemText(place).toInt() < *size)
            ++place;
        m_box->insertItem(place, QString::number(*size));
    }
    m_box->setCurrentIndex(place);
    m_box->blockSignals(false);
}

void FontSizeList::takeTyped()
{
    if (m_typed->isActive())
        take();
}

void FontSizeList::take()
{
    m_typed->stop();
    const QString typed = m_box->currentText();
    bool isNumber = false;
    const int size = typed.trimmed().toInt(&isNumber);
    if (isNumber && size >= smallest && size <= largest)
        emit taken(size);
    else if (!isNumber && m_first && typed == m_first())
        emit taken(std::nullopt);
}

bool FontSizeList::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_box && m_typed->isActive()) {
        // What goes through the list, or opens it, starts from the size that was just typed.
        const int key = event->type() == QEvent::KeyPress ? static_cast<QKeyEvent *>(event)->key() : 0;
        if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_F4 || event->type() == QEvent::Wheel || event->type() == QEvent::MouseButtonPress)
            take();
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
