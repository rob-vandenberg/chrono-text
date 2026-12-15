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

#include "search/history_field.h"

#include <QCompleter>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QWheelEvent>

#include <algorithm>

// --- Version ------------------------------------------------------------
// history_field.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: How many texts it remembers
// v0.1.50: It tells when a text is cut off
// v0.1.45: Initial release

namespace chrono_text {

HistoryField::HistoryField(QWidget *parent)
    : QComboBox(parent)
{
    setEditable(true);
    setInsertPolicy(NoInsert);
    setCompleter(nullptr);  // it would add to what the user types
    setSizeAdjustPolicy(AdjustToMinimumContentsLengthWithIcon);
    constexpr int fewestLetters = 12;
    setMinimumContentsLength(fewestLetters);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    constexpr int seenAtOnce = 20;
    setMaxVisibleItems(seenAtOnce);
    // Typed, pasted or dropped. The field has no rules for what it takes, so that only its length can be the reason.
    connect(lineEdit(), &QLineEdit::inputRejected, this, [this] { emit cutOff(lineEdit()->maxLength()); });
    connect(this, &QComboBox::activated, this, &HistoryField::takeFromHistory);
    connect(this, &QComboBox::currentIndexChanged, this, &HistoryField::takeFromHistory);
}

QString HistoryField::text() const
{
    return lineEdit()->text();
}

void HistoryField::setText(const QString &text)
{
    lineEdit()->setText(text);
    if (text.size() > lineEdit()->maxLength())
        emit cutOff(lineEdit()->maxLength());
}

void HistoryField::setHistory(const QStringList &texts)
{
    m_history.clear();
    for (const QString &text : texts) {
        if (!text.isEmpty() && !m_history.contains(text) && m_history.size() < std::max(m_shown, m_kept))
            m_history.append(text);
    }
    showHistory();
}

void HistoryField::setLimits(int shown, int kept)
{
    m_shown = shown;
    m_kept = kept;
    m_history = m_history.mid(0, std::max(m_shown, m_kept));
    showHistory();
}

void HistoryField::remember()
{
    if (m_shown == 0)
        return;
    const QString newest = text();
    if (newest.isEmpty() || (!m_history.isEmpty() && m_history.first() == newest))
        return;
    m_history.removeAll(newest);
    m_history.prepend(newest);
    m_history = m_history.mid(0, std::max(m_shown, m_kept));
    showHistory();
}

void HistoryField::showHistory()
{
    // Filling the list empties the field: its text, caret and selection come back, and nobody hears of it.
    const QSignalBlocker ownSignals(this);
    const QSignalBlocker fieldSignals(lineEdit());
    const QString kept = text();
    const int caret = lineEdit()->cursorPosition();
    const int selected = lineEdit()->selectionStart();
    const int length = static_cast<int>(lineEdit()->selectedText().size());
    clear();
    for (const QString &each : m_history.mid(0, m_shown))
        addItem(QString(each).replace(QStringLiteral("\r\n"), QStringLiteral(" ")).replace(QLatin1Char('\n'), QLatin1Char(' '))
                    .replace(QLatin1Char('\r'), QLatin1Char(' ')));
    setCurrentIndex(-1);
    lineEdit()->setText(kept);
    lineEdit()->setCursorPosition(caret);
    if (selected >= 0)
        lineEdit()->setSelection(selected, length);
}

void HistoryField::takeFromHistory(int index)
{
    if (index >= 0 && index < m_history.size() && text() != m_history[index])
        setText(m_history[index]);  // the list shows it without its line endings
}

void HistoryField::wheelEvent(QWheelEvent *event)
{
    event->ignore();
}

} // namespace chrono_text
