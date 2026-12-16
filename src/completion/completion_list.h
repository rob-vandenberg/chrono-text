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

#include <QColor>
#include <QFrame>
#include <QRect>
#include <QString>

#include <optional>
#include <vector>

class QListView;

// --- Version ------------------------------------------------------------
// completion_list.h 0.2.100

// --- Version history ----------------------------------------------------
// v0.2.100: The place of the chosen one, for the Theme Editor
// v0.2.99: The colors of the theme
// v0.2.79: Initial release

namespace chrono_text {

// One possible text at the caret.
struct Suggestion {
    enum class Kind { Word, Function, File, Folder };
    QString text;
    Kind kind = Kind::Word;
    std::ptrdiff_t start = 0;  // what it replaces starts here and ends at the caret
    bool operator==(const Suggestion &) const = default;
};

// The list at the caret. It is a part of the window, never a window of its own: it can't stick out of it, and it never takes the keyboard.
class CompletionList : public QFrame
{
    Q_OBJECT

public:
    explicit CompletionList(QWidget *window);

    // The colours of the window, and those that the theme has: an empty one stays that of the window.
    struct Colors {
        std::optional<QColor> text;
        std::optional<QColor> background;
        std::optional<QColor> chosenText;
        std::optional<QColor> chosenBackground;
    };
    void setColors(const Colors &colors);
    void showAll(std::vector<Suggestion> suggestions, int chosen);
    // Below `line`, the line of the caret in the window, or above it where there is more room. `taken`: what it may not cover, and can be empty.
    void placeAt(const QRect &line, const QRect &taken);
    const std::vector<Suggestion> &suggestions() const { return m_suggestions; }
    const Suggestion *chosen() const;
    int chosenRow() const;
    void choose(int row);
    int rowsInView() const;
    QRect placeOfChosen() const;

signals:
    void clicked();

private:
    class Rows;
    std::vector<Suggestion> m_suggestions;
    Rows *m_rows;
    QListView *m_view;
    Colors m_colors;
    bool m_isNew = false;  // not placed yet
};

} // namespace chrono_text
