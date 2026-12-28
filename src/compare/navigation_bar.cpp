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

#include "compare/navigation_bar.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "compare/compare_commands.h"
#include "compare/compare_look.h"
#include "compare/compare_view.h"
#include "compare/comparisons.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/line_gaps.h"
#include "documents/text_styler.h"
#include "search/match_background.h"

#include <ScintillaEditBase.h>

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QSettings>
#include <QWheelEvent>

#include <algorithm>

// --- Version ------------------------------------------------------------
// navigation_bar.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

const QString widthKey = QStringLiteral("compare/navigation-bar-width");
constexpr int firstWidth = 46;  // at 100%
constexpr int leastWidth = 26;
constexpr int mostWidth = 200;

} // namespace

NavigationBar::NavigationBar(CompareCommands *compare, DocumentTabs *tabs, TextStyler *styler, QSettings *settings)
    : m_compare(compare)
    , m_tabs(tabs)
    , m_styler(styler)
    , m_settings(settings)
    , m_width(settings == nullptr ? firstWidth : std::clamp(settings->value(widthKey, firstWidth).toInt(), leastWidth, mostWidth))
{
    setObjectName(QStringLiteral("navigation-bar"));
    setMouseTracking(true);
    hide();
    connect(m_compare->comparisons(), &Comparisons::changed, this, &NavigationBar::follow);
    connect(m_compare, &CompareCommands::ticksChanged, this, &NavigationBar::follow);
    connect(m_compare, &CompareCommands::settingsChanged, this, qOverload<>(&QWidget::update));
    connect(m_tabs, &DocumentTabs::aloneChanged, this, &NavigationBar::follow);
    connect(m_tabs, &DocumentTabs::splitChanged, this, &NavigationBar::follow);
    connect(m_styler, &TextStyler::themeChanged, this, qOverload<>(&QWidget::update));
    whenScaled(this, [this] { useWidth(); });
    useWidth();
}

void NavigationBar::useWidth()
{
    setFixedWidth(scaledSize(m_width));
}

int NavigationBar::grip() const
{
    constexpr int width = 5;
    return scaledSize(width);
}

void NavigationBar::readAgain()
{
    m_isRead = false;
    update();
}

void NavigationBar::follow()
{
    const CompareView *view = m_compare->comparisons()->view();
    if (view != nullptr) {
        connect(view, &CompareView::leveled, this, &NavigationBar::readAgain, Qt::UniqueConnection);
        connect(view, &CompareView::moved, this, qOverload<>(&QWidget::update), Qt::UniqueConnection);
    }
    readAgain();
    setVisible(view != nullptr && m_compare->ticks().showsBar && !m_tabs->isAlone());
}

void NavigationBar::read()
{
    m_isRead = true;
    m_pieces = {};
    const CompareView *view = m_compare->comparisons()->view();
    if (view == nullptr)
        return;
    const Comparison *comparison = view->comparison();
    constexpr int turnedRound = 2;
    const int firstArea = m_tabs->turn() >= turnedRound ? 1 : 0;
    const int firstSide = m_tabs->textAreaIn(firstArea) == comparison->area(0) ? 0 : 1;
    for (const int number : {0, 1}) {
        const int side = number == 0 ? firstSide : 1 - firstSide;
        std::vector<Piece> &pieces = m_pieces.at(static_cast<std::size_t>(number));
        const auto add = [&pieces](std::int64_t first, std::int64_t end, int color) {
            if (end <= first)
                return;
            if (!pieces.empty() && pieces.back().color == color && pieces.back().end == first)
                pieces.back().end = end;
            else
                pieces.push_back({first, end, color});
        };
        const std::vector<ComparedLine> &lines = comparison->lines(side);
        const LineGaps *gaps = LineGaps::find(comparison->area(side));
        add(0, view->rowOf(side, 0), space);
        std::size_t next = 0;
        for (std::size_t line = 0; line < lines.size(); ++line) {
            const LineKind kind = lines[line].kind;
            const bool hasGap = gaps != nullptr && next < gaps->gaps().size() && gaps->gaps()[next].line == static_cast<std::ptrdiff_t>(line);
            const bool isMarked = kind != LineKind::Equal && kind != LineKind::Ignored;
            if (!isMarked && !hasGap)
                continue;
            const std::int64_t row = view->rowOf(side, static_cast<std::ptrdiff_t>(line));
            const std::int64_t height = view->heightOf(side, static_cast<std::ptrdiff_t>(line));
            using compare_look::Mark;
            if (isMarked)
                add(row, row + height, static_cast<int>(kind == LineKind::Changed ? Mark::Changed : kind == LineKind::Moved ? Mark::Moved : side == 0 ? Mark::Removed : Mark::Added));
            if (hasGap) {
                const LineGap &gap = gaps->gaps()[next++];
                add(row + height, row + height + gap.rows - gap.plainRows, space);
            }
        }
    }
}

double NavigationBar::rowHeight() const
{
    const CompareView *view = m_compare->comparisons()->view();
    if (view == nullptr)
        return 1;
    constexpr int highest = 3;
    const double stretched = static_cast<double>(height()) / static_cast<double>(std::max<std::int64_t>(1, view->rows()));
    return m_compare->settings().hasCompactBar ? std::min<double>(scaledSize(highest), stretched) : stretched;
}

QRect NavigationBar::column(int number) const
{
    const int start = grip();
    const int between = std::max(1, scaledSize(2));
    const int width = (this->width() - start - between) / 2;
    return {number == 0 ? start : start + width + between, 0, width, height()};
}

QRectF NavigationBar::frame() const
{
    const CompareView *view = m_compare->comparisons()->view();
    if (view == nullptr)
        return {};
    constexpr double least = 6;
    const double row = rowHeight();
    const std::int64_t rows = std::min(view->rowsInView(), std::max<std::int64_t>(1, view->rows() - view->top()));
    return {static_cast<double>(grip()), static_cast<double>(view->top()) * row, static_cast<double>(width() - grip()), std::max(least, static_cast<double>(rows) * row)};
}

void NavigationBar::paintEvent(QPaintEvent *)
{
    if (!m_isRead)
        read();
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Window));
    const CompareView *view = m_compare->comparisons()->view();
    if (view == nullptr)
        return;
    const TextTheme &theme = m_styler->theme();
    const compare_look::Colors colors = compare_look::Colors::of(theme);
    const double row = rowHeight();
    const double end = std::min<double>(height(), static_cast<double>(view->rows()) * row);
    for (const int number : {0, 1}) {
        const QRect place = column(number);
        painter.fillRect(QRectF(place.left(), 0, place.width(), end), theme.normalBackground());
        for (const Piece &piece : m_pieces.at(static_cast<std::size_t>(number))) {
            // The sign's color: the background of a line would hardly show so small.
            const bool isSpace = piece.color == space;
            const QColor color = isSpace ? colors.space : colors.sign.at(static_cast<std::size_t>(piece.color));
            const double least = isSpace ? 1 : 2;  // of 100,000 lines one still shows
            const double top = static_cast<double>(piece.first) * row;
            const double high = std::max(least, static_cast<double>(piece.end - piece.first) * row);
            painter.fillRect(QRectF(place.left(), std::min(top, end - least), place.width(), high), color);
        }
    }
    QColor filled = MatchBackground::textColourIn(theme, QStringLiteral("Document map"));
    constexpr int share = 45;  // of 255
    filled.setAlpha(share);
    painter.setPen(QPen(MatchBackground::textColourIn(theme, QStringLiteral("Default Style")), 1));
    painter.setBrush(filled);
    painter.drawRect(frame().adjusted(0.5, 0.5, -0.5, -0.5));
}

void NavigationBar::scrollTo(double y) const
{
    if (CompareView *view = m_compare->comparisons()->view(); view != nullptr)
        view->scrollTo(static_cast<std::int64_t>(y / rowHeight()));
}

void NavigationBar::mousePressEvent(QMouseEvent *event)
{
    const CompareView *view = m_compare->comparisons()->view();
    if (event->button() != Qt::LeftButton || view == nullptr)
        return;
    const QPointF place = event->position();
    if (place.x() < grip()) {
        m_drag = Drag::Width;
        m_dragStart = event->globalPosition().x();
        m_dragFirst = width();
        return;
    }
    if (!frame().contains(place))
        scrollTo(place.y() - static_cast<double>(view->rowsInView()) * rowHeight() / 2);  // the place comes in the middle
    m_drag = Drag::Frame;
    m_dragStart = place.y();
    m_dragFirst = view->top();
}

void NavigationBar::mouseMoveEvent(QMouseEvent *event)
{
    if (m_drag == Drag::None) {
        setCursor(event->position().x() < grip() ? Qt::SplitHCursor : Qt::ArrowCursor);
        return;
    }
    if (m_drag == Drag::Frame) {
        scrollTo(static_cast<double>(m_dragFirst) * rowHeight() + event->position().y() - m_dragStart);
        return;
    }
    const double wide = static_cast<double>(m_dragFirst) - (event->globalPosition().x() - m_dragStart);
    const double whole = scaledSize(1000) / 1000.0;
    m_width = std::clamp(qRound(wide / whole), leastWidth, mostWidth);
    useWidth();
}

void NavigationBar::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    if (m_drag == Drag::Width && m_settings != nullptr)
        m_settings->setValue(widthKey, m_width);
    m_drag = Drag::None;
}

void NavigationBar::wheelEvent(QWheelEvent *event)
{
    if (const Document *current = m_tabs->current(); current != nullptr)
        QApplication::sendEvent(current->textArea()->viewport(), event);
    event->accept();
}

} // namespace chrono_text
