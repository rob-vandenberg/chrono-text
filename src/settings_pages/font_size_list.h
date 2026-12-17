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
#include <QString>

#include <functional>
#include <optional>

class QComboBox;
class QTimer;

// --- Version ------------------------------------------------------------
// font_size_list.h 0.2.115

// --- Version history ----------------------------------------------------
// v0.2.115: Initial release

namespace chrono_text {

// Makes a list of font sizes of a QComboBox: the keys and the wheel walk through it, a size can be typed, and it counts after a short pause,
// with Enter, or when the field is left. A typed size that isn't in the list stands between its neighbours there while it is in use.
class FontSizeList : public QObject
{
    Q_OBJECT

public:
    static constexpr int smallest = 1;
    static constexpr int largest = 99;

    // `first`: the text of an item before the sizes that stands for no size of its own; without it there is none.
    explicit FontSizeList(QComboBox *box, std::function<QString()> first = {});

    // No size: the first item. Not while a size is being typed.
    void show(std::optional<int> size, bool hasFirst);
    // A size that is being typed counts now.
    void takeTyped();

signals:
    // A size was chosen or typed; none: the first item.
    void taken(std::optional<int> size);
    // The field was left: what was typed and is no size goes.
    void typingEnded();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void take();

    QComboBox *m_box;
    std::function<QString()> m_first;
    QTimer *m_typed;
};

} // namespace chrono_text
