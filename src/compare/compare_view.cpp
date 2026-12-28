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

#include "compare/compare_view.h"

#include "compare/comparison.h"
#include "documents/line_gaps.h"
#include "documents/line_spacing.h"
#include "documents/text_area.h"
#include "tabs/text_stack.h"
#include <Scintilla.h>

#include <QCoreApplication>
#include <QPainter>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QWheelEvent>

#include <algorithm>
#include <limits>
#include <utility>
// --- Version ------------------------------------------------------------
// compare_view.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr int moment = 0;  // milliseconds: once the change is done

std::int64_t ask(const ScintillaEditBase *area, unsigned int message, std::int64_t value = 0)
{
    return area->send(message, static_cast<uptr_t>(value));
}

// The empty rows above line 1, as far as they are in view.
class SpaceAbove : public QWidget
{
public:
    SpaceAbove(ScintillaEditBase *area, QWidget *parent)
        : QWidget(parent)
        , m_area(area)
    {
        setCursor(Qt::ArrowCursor);
    }
    void setOffset(std::int64_t offset)
    {
        m_offset = offset;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        if (const LineGaps *gaps = LineGaps::find(m_area); gaps != nullptr)
            gaps->paintAbove(painter, rect(), m_offset);
    }

private:
    ScintillaEditBase *m_area;
    std::int64_t m_offset = 0;
};

} // namespace

CompareView::CompareView(Comparison *comparison, QObject *parent)
    : QObject(parent)
    , m_comparison(comparison)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(moment);
    connect(&m_timer, &QTimer::timeout, this, &CompareView::level);
    connect(m_comparison, &Comparison::changed, this, [this] { m_timer.start(); });
    for (const int number : {0, 1}) {
        Side &own = side(number);
        own.area = m_comparison->area(number);
        if (own.area->hasFocus())
            m_lead = number;
        own.area->send(SCI_SETVSCROLLBAR, 0);
        new LineGaps(own.area);
        own.stack = qobject_cast<TextStack *>(own.area->parentWidget());
        own.bar = new QScrollBar(Qt::Vertical, own.stack);
        own.above = new SpaceAbove(own.area, own.stack);
        own.above->hide();
        connect(own.bar, &QScrollBar::valueChanged, this, [this, number](int value) {
            if (m_isBusy)
                return;
            m_lead = number;
            show(value);
        });
        connect(own.area, &ScintillaEditBase::verticalScrolled, this, [this, number](int value) { scrolled(number, value); });
        connect(own.area, &ScintillaEditBase::horizontalScrolled, this, [this, number](int value) { scrolledAcross(number, value); });
        connect(own.area, &ScintillaEditBase::horizontalRangeChanged, this, &CompareView::fitWidths);
        connect(own.area, &ScintillaEditBase::verticalRangeChanged, this, &CompareView::check);
        connect(own.area, &ScintillaEditBase::painted, this, &CompareView::check);
        connect(own.area, &ScintillaEditBase::zoom, this, &CompareView::check);
        connect(own.area, &ScintillaEditBase::resized, this, [this, number] {
            placeAround(number);
            check();
        });
        connect(own.area, &ScintillaEditBase::updateUi, this, [this, number] { frameCaretLine(number); });
        own.area->viewport()->installEventFilter(this);
        own.above->installEventFilter(this);
        own.bar->show();
    }
    level();
}

CompareView::~CompareView()
{
    m_isBusy = true;
    for (const int number : {0, 1}) {
        Side &own = side(number);
        if (own.stack != nullptr)
            own.stack->setRoomAbove(0);
        if (own.area == nullptr)
            continue;
        own.area->viewport()->removeEventFilter(this);
        // What stands at the top now is there afterwards.
        const std::int64_t line = ask(own.area, SCI_DOCLINEFROMVISIBLE, ask(own.area, SCI_GETFIRSTVISIBLELINE));
        delete LineGaps::find(own.area);
        delete own.above;
        delete own.bar;
        if (auto *text = qobject_cast<TextArea *>(own.area); text != nullptr)
            text->setRoomBeside(0);
        own.area->send(SCI_SETVSCROLLBAR, 1);
        own.area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        if (own.setWidth != 0 && ask(own.area, SCI_GETSCROLLWIDTH) == own.setWidth)
            own.area->send(SCI_SETSCROLLWIDTH, static_cast<uptr_t>(own.ownWidth));
        own.area->send(SCI_SETCARETLINEFRAME, 0);
        line_spacing::setLeastLine(own.area, 0);
        own.area->send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(ask(own.area, SCI_VISIBLEFROMDOCLINE, line)));
    }
}
CompareView::Signature CompareView::signature() const
{
    Signature now;
    for (const int number : {0, 1}) {
        const auto index = static_cast<std::size_t>(number);
        const ScintillaEditBase *area = side(number).area;
        now.rows[index] = ask(area, SCI_VISIBLEFROMDOCLINE, ask(area, SCI_GETLINECOUNT));
        now.lineHeight[index] = line_spacing::ownLine(area);
        now.height[index] = heightInView(number);
        now.width[index] = area->viewport()->width();
        now.stopsAtEnd[index] = ask(area, SCI_GETENDATLASTLINE) != 0;
    }
    return now;
}

// Of the whole text area, what is empty above line 1 included.
int CompareView::heightInView(int number) const
{
    const Side &own = side(number);
    if (own.stack == nullptr)
        return own.area->viewport()->height();
    // Without the scroll bar below the text.
    return own.stack->inside().height() - (own.area->height() - own.area->viewport()->height());
}

std::int64_t CompareView::rowsInView() const
{
    if (!isWhole())
        return 1;
    std::int64_t least = 0;
    for (const int number : {0, 1}) {
        const std::int64_t rows = std::max<std::int64_t>(1, heightInView(number) / std::max<std::int64_t>(1, ask(side(number).area, SCI_TEXTHEIGHT)));
        least = least == 0 ? rows : std::min(least, rows);
    }
    return least;
}

void CompareView::check()
{
    if (m_isBusy || !isWhole() || m_comparison == nullptr || m_timer.isActive())
        return;
    if (!(signature() == m_leveled))
        m_timer.start();
}

std::array<std::vector<LineGap>, 2> CompareView::gaps(std::array<std::int64_t, 2> &above, std::int64_t &rows) const
{
    std::array<std::vector<LineGap>, 2> result;
    // The rows without the empty ones of now, counted on line by line.
    struct Walk {
        const ScintillaEditBase *area = nullptr;
        std::ptrdiff_t next = 0;      // the first line whose empty rows weren't counted
        std::int64_t emptyNow = 0;    // the rows of now up to there
        std::int64_t added = 0;       // the new ones
    };
    std::array<Walk, 2> walks;
    for (const std::size_t number : {std::size_t(0), std::size_t(1)})
        walks[number].area = m_sides[number].area;
    const auto rowBefore = [](Walk &walk, std::ptrdiff_t line) {
        for (; walk.next < line; ++walk.next) {
            const std::int64_t there = ask(walk.area, SCI_ANNOTATIONGETLINES, walk.next);
            walk.emptyNow += there > 0 && ask(walk.area, SCI_GETLINEVISIBLE, walk.next) != 0 ? there : 0;
        }
        return ask(walk.area, SCI_VISIBLEFROMDOCLINE, line) - walk.emptyNow + walk.added;
    };
    const auto add = [&](std::size_t number, std::ptrdiff_t line, std::int64_t missing, bool isPlain) {
        if (missing <= 0)
            return;
        Walk &walk = walks[number];
        // Below the last line above it that shows.
        std::ptrdiff_t before = line - 1;
        while (before >= 0 && ask(walk.area, SCI_GETLINEVISIBLE, before) == 0)
            --before;
        if (before < 0) {
            above[number] += missing;
            walk.added += missing;
            return;
        }
        std::vector<LineGap> &own = result[number];
        if (own.empty() || own.back().line != before)
            own.push_back({before, 0, 0});
        // What is more than a line can have below it comes before the next pair.
        const auto rowsHere = static_cast<int>(std::min<std::int64_t>(missing, LineGaps::most - own.back().rows));
        own.back().rows += rowsHere;
        own.back().plainRows += isPlain ? rowsHere : 0;
        walk.added += rowsHere;
    };
    above = {0, 0};
    for (const std::array<std::ptrdiff_t, 2> &level : m_comparison->levels()) {
        if (ask(walks[0].area, SCI_GETLINEVISIBLE, level[0]) == 0 || ask(walks[1].area, SCI_GETLINEVISIBLE, level[1]) == 0)
            continue;
        const std::int64_t apart = rowBefore(walks[0], level[0]) - rowBefore(walks[1], level[1]);
        add(apart < 0 ? 0 : 1, level[apart < 0 ? 0 : 1], std::abs(apart), false);
    }
    // Both end at the same height.
    std::array<std::ptrdiff_t, 2> ends{};
    std::array<std::int64_t, 2> all{};
    const auto measure = [&] {
        for (const std::size_t number : {std::size_t(0), std::size_t(1)}) {
            ends[number] = static_cast<std::ptrdiff_t>(ask(walks[number].area, SCI_GETLINECOUNT));
            all[number] = rowBefore(walks[number], ends[number]);
        }
    };
    measure();
    add(all[0] < all[1] ? 0 : 1, ends[all[0] < all[1] ? 0 : 1], std::abs(all[0] - all[1]), false);
    measure();
    rows = std::max(all[0], all[1]);
    // And both can scroll equally far, also when one area is higher than the other.
    std::array<std::int64_t, 2> last{};
    for (const int number : {0, 1}) {
        const auto index = static_cast<std::size_t>(number);
        const bool stopsAtEnd = ask(walks[index].area, SCI_GETENDATLASTLINE) != 0;
        const std::int64_t height = std::max<std::int64_t>(1, ask(walks[index].area, SCI_TEXTHEIGHT));
        last[index] = all[index] - (stopsAtEnd ? std::max<std::int64_t>(1, heightInView(number) / height) : 1);
    }
    const std::int64_t furthest = std::max({std::int64_t(0), last[0], last[1]});
    for (const std::size_t number : {std::size_t(0), std::size_t(1)}) {
        if (furthest > 0)
            add(number, ends[number], furthest - last[number], true);
    }
    return result;
}

void CompareView::level()
{
    m_timer.stop();
    if (m_isBusy || !isWhole() || m_comparison == nullptr)
        return;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        // The lines are equally high in both.
        const int height = std::max(line_spacing::ownLine(side(0).area), line_spacing::ownLine(side(1).area));
        for (const int number : {0, 1})
            line_spacing::setLeastLine(side(number).area, height);
        // The line at the top of the text the user works in stays there.
        const Side &lead = side(m_lead);
        const std::int64_t aboveInView = std::max<std::int64_t>(0, lead.rowsAbove - m_top);
        const std::int64_t shown = ask(lead.area, SCI_GETFIRSTVISIBLELINE);
        const std::int64_t line = ask(lead.area, SCI_DOCLINEFROMVISIBLE, shown);
        const std::int64_t inLine = shown - ask(lead.area, SCI_VISIBLEFROMDOCLINE, line);

        std::array<std::int64_t, 2> above{};
        const std::array<std::vector<LineGap>, 2> now = gaps(above, m_rows);
        for (const int number : {0, 1}) {
            Side &own = side(number);
            own.rowsAbove = above.at(static_cast<std::size_t>(number));
            if (LineGaps *spaces = LineGaps::find(own.area); spaces != nullptr)
                spaces->set(now.at(static_cast<std::size_t>(number)));
        }
        m_lastTop = 0;
        for (const int number : {0, 1}) {
            const Side &own = side(number);
            const bool stopsAtEnd = ask(own.area, SCI_GETENDATLASTLINE) != 0;
            const std::int64_t rows = own.rowsAbove + ask(own.area, SCI_VISIBLEFROMDOCLINE, ask(own.area, SCI_GETLINECOUNT));
            m_lastTop = std::max(m_lastTop, rows - (stopsAtEnd ? std::max<std::int64_t>(1, heightInView(number) / std::max(1, height)) : 1));
        }
        const std::int64_t heightOfLine = std::max<std::int64_t>(1, heightOf(m_lead, static_cast<std::ptrdiff_t>(line)) + ask(lead.area, SCI_ANNOTATIONGETLINES, line));
        const std::int64_t place = lead.rowsAbove + ask(lead.area, SCI_VISIBLEFROMDOCLINE, line) + std::min(inLine, heightOfLine - 1);
        show(aboveInView > 0 ? lead.rowsAbove - aboveInView : place);
        m_leveled = signature();
    }
    fitWidths();
    for (const int number : {0, 1})
        frameCaretLine(number);
    emit leveled();
}

void CompareView::show(std::int64_t top)
{
    if (!isWhole())
        return;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        m_top = std::clamp<std::int64_t>(top, 0, m_lastTop);
        for (const int number : {0, 1}) {
            const Side &own = side(number);
            // The room above first: while it goes, more of the text fits.
            if (m_top >= own.rowsAbove)
                placeAround(number);
            own.area->send(SCI_SETFIRSTVISIBLELINE, static_cast<uptr_t>(std::max<std::int64_t>(0, m_top - own.rowsAbove)));
            if (m_top < own.rowsAbove)
                placeAround(number);
            constexpr std::int64_t most = std::numeric_limits<int>::max();
            own.bar->setRange(0, static_cast<int>(std::min(m_lastTop, most)));
            own.bar->setPageStep(static_cast<int>(rowsInView()));
            own.bar->setValue(static_cast<int>(std::min(m_top, most)));
        }
    }
    emit moved();
}

void CompareView::placeAround(int number)
{
    const Side &own = side(number);
    auto *text = qobject_cast<TextArea *>(own.area);
    if (text == nullptr || own.stack == nullptr || own.bar == nullptr || own.above == nullptr)
        return;
    const int height = std::max(1, static_cast<int>(ask(text, SCI_TEXTHEIGHT)));
    const int whole = heightInView(number);
    const std::int64_t rows = std::min<std::int64_t>(std::max<std::int64_t>(0, own.rowsAbove - m_top), whole / height + 1);
    // The text area keeps the height of a line, below or behind the empty rows.
    const int above = std::max(0, std::min(static_cast<int>(rows) * height, whole - height));
    const int width = own.bar->sizeHint().width();
    if (text->roomBeside() != width)
        text->setRoomBeside(width);
    own.stack->setRoomAbove(above);
    const QRect inside = own.stack->inside();
    own.bar->setGeometry(inside.right() + 1 - width, inside.top(), width, whole);
    own.bar->raise();
    own.above->setGeometry(inside.left(), inside.top(), inside.width() - width, std::min(static_cast<int>(rows) * height, whole));
    own.above->setVisible(rows > 0);
    own.above->raise();
    static_cast<SpaceAbove *>(own.above.data())->setOffset(m_top * height);
}

void CompareView::scrolled(int number, int value)
{
    if (m_isBusy || !isWhole())
        return;
    const Side &own = side(number);
    if (value == std::max<std::int64_t>(0, m_top - own.rowsAbove))
        return;
    m_lead = number;
    if (value > 0 || own.rowsAbove == 0) {
        show(own.rowsAbove + value);
        return;
    }
    // Line 1 came to the top. After a jump, as with Ctrl+Home, what is empty above it shows too, as far as half of the area.
    constexpr std::int64_t jump = 3;
    const bool hasJumped = m_top - own.rowsAbove > jump;
    show(hasJumped ? std::max<std::int64_t>(0, own.rowsAbove - rowsInView() / 2) : own.rowsAbove);
}

void CompareView::scrolledAcross(int number, int value)
{
    if (m_isBusy || !isWhole())
        return;
    ScintillaEditBase *other = side(1 - number).area;
    // Wrapped lines stay where they are.
    if (ask(side(number).area, SCI_GETWRAPMODE) != SC_WRAP_NONE || ask(other, SCI_GETWRAPMODE) != SC_WRAP_NONE)
        return;
    const QScopedValueRollback busy(m_isBusy, true);
    if (ask(other, SCI_GETXOFFSET) != value)
        other->send(SCI_SETXOFFSET, static_cast<uptr_t>(value));
}

// One can scroll as far to the right as the other, and both have the scroll bar for it or none has.
void CompareView::fitWidths()
{
    if (m_isBusy || !isWhole())
        return;
    const bool wraps = ask(side(0).area, SCI_GETWRAPMODE) != SC_WRAP_NONE || ask(side(1).area, SCI_GETWRAPMODE) != SC_WRAP_NONE;
    if (wraps)
        return;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        const std::int64_t width = std::max(ask(side(0).area, SCI_GETSCROLLWIDTH), ask(side(1).area, SCI_GETSCROLLWIDTH));
        bool needsBar = false;
        for (const int number : {0, 1}) {
            ScintillaEditBase *area = side(number).area;
            if (const std::int64_t now = ask(area, SCI_GETSCROLLWIDTH); now != side(number).setWidth)
                side(number).ownWidth = now;  // its own, at first or since a longer line
            side(number).setWidth = width;
            if (ask(area, SCI_GETSCROLLWIDTH) != width)
                area->send(SCI_SETSCROLLWIDTH, static_cast<uptr_t>(width));
            needsBar = needsBar || area->horizontalScrollBar()->maximum() > 0;
        }
        const Qt::ScrollBarPolicy policy = needsBar ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAsNeeded;
        for (const int number : {0, 1}) {
            if (side(number).area->horizontalScrollBarPolicy() != policy)
                side(number).area->setHorizontalScrollBarPolicy(policy);
        }
    }
    check();
}

// The background of the line with the caret would hide that the line is marked.
void CompareView::frameCaretLine(int number)
{
    if (!isWhole() || m_comparison == nullptr)
        return;
    Side &own = side(number);
    const std::int64_t line = ask(own.area, SCI_LINEFROMPOSITION, ask(own.area, SCI_GETCURRENTPOS));
    const std::vector<ComparedLine> &lines = m_comparison->lines(number);
    if (line < 0 || line >= static_cast<std::int64_t>(lines.size()))
        return;
    if (std::exchange(own.caretLine, line) != line)
        emit caretMoved();
    const LineKind kind = lines[static_cast<std::size_t>(line)].kind;
    const int isFramed = kind != LineKind::Equal && kind != LineKind::Ignored ? 1 : 0;
    if (isFramed == own.isFramed)
        return;
    own.isFramed = isFramed;
    constexpr int frame = 2;
    own.area->send(SCI_SETCARETLINEFRAME, isFramed == 1 ? frame : 0);
}

void CompareView::scrollTo(std::int64_t row)
{
    show(row);
}

std::int64_t CompareView::rowOf(int number, std::ptrdiff_t line) const
{
    const Side &own = side(number);
    return own.area == nullptr ? 0 : own.rowsAbove + ask(own.area, SCI_VISIBLEFROMDOCLINE, line);
}

std::int64_t CompareView::heightOf(int number, std::ptrdiff_t line) const
{
    const Side &own = side(number);
    if (own.area == nullptr || ask(own.area, SCI_GETLINEVISIBLE, line) == 0)
        return 0;
    return ask(own.area, SCI_VISIBLEFROMDOCLINE, line + 1) - ask(own.area, SCI_VISIBLEFROMDOCLINE, line) - ask(own.area, SCI_ANNOTATIONGETLINES, line);
}

int CompareView::differenceAt(int number, bool *isInside) const
{
    if (isInside != nullptr)
        *isInside = false;
    if (!isWhole() || m_comparison == nullptr)
        return -1;
    const ScintillaEditBase *area = side(number).area;
    const std::int64_t line = ask(area, SCI_LINEFROMPOSITION, ask(area, SCI_GETCURRENTPOS));
    const std::int64_t last = ask(area, SCI_GETLINECOUNT) - 1;
    const auto index = static_cast<std::size_t>(number);
    const std::vector<Comparison::Difference> &all = m_comparison->differences();
    int found = -1;
    for (std::size_t each = 0; each < all.size() && std::min<std::int64_t>(all[each].first[index], last) <= line; ++each)
        found = static_cast<int>(each);
    if (isInside != nullptr && found >= 0) {
        const Comparison::Difference &there = all[static_cast<std::size_t>(found)];
        *isInside = line < there.first[index] + std::max<std::ptrdiff_t>(1, there.count[index]);
    }
    return found;
}

void CompareView::goTo(int difference)
{
    if (!isWhole() || m_comparison == nullptr || difference < 0 || difference >= static_cast<int>(m_comparison->differences().size()))
        return;
    const Comparison::Difference there = m_comparison->differences()[static_cast<std::size_t>(difference)];
    std::array<std::ptrdiff_t, 2> lines{};
    {
        const QScopedValueRollback busy(m_isBusy, true);
        for (const int number : {0, 1}) {
            const auto index = static_cast<std::size_t>(number);
            ScintillaEditBase *area = side(number).area;
            const auto last = static_cast<std::ptrdiff_t>(ask(area, SCI_GETLINECOUNT)) - 1;
            lines[index] = std::clamp<std::ptrdiff_t>(there.first[index], 0, last);
            for (std::ptrdiff_t line = there.first[index]; line < there.first[index] + there.count[index] && line <= last; ++line)
                area->send(SCI_ENSUREVISIBLE, static_cast<uptr_t>(line));
            area->send(SCI_ENSUREVISIBLE, static_cast<uptr_t>(lines[index]));
            const std::int64_t position = ask(area, SCI_POSITIONFROMLINE, lines[index]);
            area->send(SCI_SETEMPTYSELECTION, static_cast<uptr_t>(position));
            area->send(SCI_CHOOSECARETX);
            area->send(SCI_SETXOFFSET, 0);
        }
    }
    level();
    // The rows of the difference: from the side that has lines of it.
    std::int64_t first = -1;
    std::int64_t end = 0;
    for (const int number : {0, 1}) {
        const auto index = static_cast<std::size_t>(number);
        if (there.count[index] == 0)
            continue;
        const std::int64_t start = rowOf(number, there.first[index]);
        const std::ptrdiff_t last = there.first[index] + there.count[index] - 1;
        first = first < 0 ? start : std::min(first, start);
        end = std::max(end, rowOf(number, last) + heightOf(number, last));
    }
    if (first < 0)
        return;
    constexpr std::int64_t border = 3;
    const std::int64_t page = rowsInView();
    const std::int64_t room = std::min(border, page / 4);
    const bool isInView = first >= m_top + (m_top == 0 ? 0 : room) && std::min(end, first + page / 2) <= m_top + page - room;
    if (!isInView)
        show(first - page / 3);
}

bool CompareView::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Wheel || !isWhole())
        return QObject::eventFilter(watched, event);
    auto *wheel = static_cast<QWheelEvent *>(event);
    // Two fingers that go sideways on a touchpad go up or down a little too: the larger way counts.
    const QPoint way = wheel->angleDelta().isNull() ? wheel->pixelDelta() : wheel->angleDelta();
    if ((wheel->modifiers() & Qt::ControlModifier) != 0 || std::abs(way.x()) > std::abs(way.y()) || way.y() == 0)
        return QObject::eventFilter(watched, event);
    for (const Side &own : m_sides) {
        if (watched == own.area->viewport() || watched == own.above) {
            QCoreApplication::sendEvent(own.bar, wheel);
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
