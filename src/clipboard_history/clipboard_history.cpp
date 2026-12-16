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

#include "clipboard_history/clipboard_history.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>

// --- Version ------------------------------------------------------------
// clipboard_history.cpp 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Initial release

namespace chrono_text {

namespace {

// How password managers on Linux ask to keep a text out of every history.
bool isSecret(const QMimeData &data)
{
    const QString hint = QStringLiteral("x-kde-passwordManagerHint");
    return data.hasFormat(hint) && data.data(hint).trimmed() == "secret";
}

qsizetype bytesOf(const QString &text)
{
    return text.size() * static_cast<qsizetype>(sizeof(QChar));
}

} // namespace

ClipboardHistory::ClipboardHistory(QObject *parent)
    : QObject(parent)
{
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] { take(QGuiApplication::clipboard()->mimeData()); });
}

void ClipboardHistory::take(const QMimeData *data)
{
    if (data == nullptr || !data->hasText() || isSecret(*data))
        return;
    const QString text = data->text();
    if (text.isEmpty() || bytesOf(text) > mostBytes || (!m_texts.isEmpty() && m_texts.first() == text))
        return;
    m_texts.removeAll(text);
    m_texts.prepend(text);
    qsizetype bytes = 0;
    qsizetype kept = 0;
    while (kept < m_texts.size() && kept < mostTexts && bytes + bytesOf(m_texts[kept]) <= mostBytes)
        bytes += bytesOf(m_texts[kept++]);
    m_texts.resize(kept);
    emit changed();
}

void ClipboardHistory::remove(qsizetype index)
{
    if (index < 0 || index >= m_texts.size())
        return;
    m_texts.removeAt(index);
    emit changed();
}

void ClipboardHistory::clear()
{
    m_texts.clear();
    emit changed();
}

} // namespace chrono_text
