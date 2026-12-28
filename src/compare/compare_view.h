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
#include <QPointer>
#include <QTimer>

#include <array>
#include <cstdint>
#include <vector>

// --- Version ------------------------------------------------------------
// compare_view.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

class QScrollBar;
class ScintillaEditBase;

namespace Scintilla {
enum class Update;
}

namespace chrono_text {

class Comparison;
struct LineGap;
class TextStack;
// Two compared texts that are both in view. Before each pair of equal or changed lines the text that stands higher gets as many empty rows as it lacks,
// so these lines stand level, whatever made the difference: missing lines, wrapped lines, or lines that are folded or hidden. Both scroll together, and
// each has a scroll bar for the whole, the empty rows included.
//
// Such rows can stand below a line, but not above the first one: there the whole text area starts lower. All places here are rows of the whole: those
// above line 1 come first.
class CompareView : public QObject
{
    Q_OBJECT

public:
    CompareView(Comparison *comparison, QObject *parent);
    ~CompareView() override;

    Comparison *comparison() const { return m_comparison; }

    // The rows of both texts, equal for both, without what is there only because one area is higher than the other.
    std::int64_t rows() const { return m_rows; }
    std::int64_t rowsInView() const;
    std::int64_t top() const { return m_top; }
    std::int64_t lastTop() const { return m_lastTop; }
    void scrollTo(std::int64_t row);
    // Where a line starts, and how many rows it has: none while it is folded away.
    std::int64_t rowOf(int side, std::ptrdiff_t line) const;
    std::int64_t heightOf(int side, std::ptrdiff_t line) const;

    // Both carets go to it, and it comes into view.
    void goTo(int difference);
    // The one at the caret of this side, or the last one above it; -1 before the first. `isInside`: whether the caret stands in it.
    int differenceAt(int side, bool *isInside = nullptr) const;

signals:
    // Another part is in view.
    void moved();
    // The rows are others.
    void leveled();
    // A caret went to another line.
    void caretMoved();
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Side {
        QPointer<ScintillaEditBase> area;
        QPointer<TextStack> stack;  // where it stands
        QPointer<QScrollBar> bar;
        QPointer<QWidget> above;    // what is empty above line 1
        std::int64_t rowsAbove = 0;
        std::int64_t ownWidth = 0;  // how far it can scroll to the right by itself
        std::int64_t setWidth = 0;  // and with the other one
        std::int64_t caretLine = -1;
        int isFramed = -1;          // whether the line of the caret has a frame in place of its background; -1: not set yet
    };
    // What the leveling depends on; when it changes, the lines are leveled again.
    struct Signature {
        std::array<std::int64_t, 2> rows{};
        std::array<int, 2> lineHeight{};
        std::array<int, 2> height{};
        std::array<int, 2> width{};
        std::array<bool, 2> stopsAtEnd{};
        bool operator==(const Signature &) const = default;
    };
    Side &side(int number) { return m_sides.at(static_cast<std::size_t>(number)); }
    const Side &side(int number) const { return m_sides.at(static_cast<std::size_t>(number)); }
    bool isWhole() const { return side(0).area != nullptr && side(1).area != nullptr; }
    Signature signature() const;
    int heightInView(int number) const;
    void check();
    void level();
    std::array<std::vector<LineGap>, 2> gaps(std::array<std::int64_t, 2> &above, std::int64_t &rows) const;
    void show(std::int64_t top);
    void placeAround(int number);
    void scrolled(int number, int value);
    void scrolledAcross(int number, int value);
    void fitWidths();
    void frameCaretLine(int number);

    QPointer<Comparison> m_comparison;
    std::array<Side, 2> m_sides;
    std::int64_t m_rows = 0;
    std::int64_t m_top = 0;
    std::int64_t m_lastTop = 0;
    int m_lead = 0;        // the text that keeps its place when the rows change
    bool m_isBusy = false;
    Signature m_leveled;
    QTimer m_timer;
};

} // namespace chrono_text
