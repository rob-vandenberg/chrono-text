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

#pragma once

#include <QObject>
#include <QStringList>

class QMimeData;

// --- Version ------------------------------------------------------------
// clipboard_history.h 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: Initial release

namespace chrono_text {

// Every text that was on the clipboard since the program started, the newest first. It is never written anywhere.
class ClipboardHistory : public QObject
{
    Q_OBJECT

public:
    static constexpr qsizetype mostTexts = 200;
    static constexpr qsizetype mostBytes = 50'000'000;  // of all texts together

    explicit ClipboardHistory(QObject *parent);

    const QStringList &texts() const { return m_texts; }
    void remove(qsizetype index);
    void clear();

signals:
    void changed();

private:
    void take(const QMimeData *data);

    QStringList m_texts;
};

} // namespace chrono_text
