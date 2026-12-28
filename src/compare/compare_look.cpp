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

#include "compare/compare_look.h"

#include "documents/line_spacing.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/text_theme.h"
#include "tabs/tab_look.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QImage>
#include <QPainter>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// compare_look.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr int firstBackground = 0;  // the numbers of the markers
constexpr int firstSign = 5;
constexpr uptr_t wordsIndicator = 0;

void set(const ScintillaEditBase *area, unsigned int message, sptr_t first, sptr_t second = 0)
{
    area->send(message, static_cast<uptr_t>(first), second);
}

sptr_t number(const QColor &color)
{
    return color.red() | (color.green() << 8) | (color.blue() << 16);
}

QColor colorOf(sptr_t number)
{
    constexpr int byte = 0xFF;
    return {static_cast<int>(number & byte), static_cast<int>((number >> 8) & byte), static_cast<int>((number >> 16) & byte)};
}

} // namespace

compare_look::Colors compare_look::Colors::of(const TextTheme &theme)
{
    Colors colors;
    const std::array<const QString *, marks> parts{&own_parts::compareAdded, &own_parts::compareRemoved, &own_parts::compareChanged, &own_parts::compareMoved};
    for (std::size_t mark = 0; mark < parts.size(); ++mark) {
        colors.sign[mark] = own_parts::text(theme, *parts[mark]);
        colors.background[mark] = own_parts::background(theme, *parts[mark]);
    }
    colors.words = own_parts::background(theme, own_parts::compareWords);
    colors.space = own_parts::background(theme, own_parts::compareSpace);
    colors.pattern = own_parts::text(theme, own_parts::compareSpace);
    return colors;
}

QImage compare_look::signPicture(Mark mark, int width, int height, const Colors &colors)
{
    const auto index = static_cast<std::size_t>(mark);
    QImage picture(width, height, QImage::Format_RGBA8888);
    picture.fill(colors.background[index]);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    const double size = std::min(width, height);
    constexpr double thickness = 0.1;
    painter.setPen(QPen(colors.sign[index], std::max(1.5, size * thickness), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.translate(width / 2.0, height / 2.0);
    constexpr double reach = 0.28;  // of the size, from the middle
    const double far = size * reach;
    switch (mark) {
    case Mark::Added:
        painter.drawLine(QPointF(0, -far), QPointF(0, far));
        [[fallthrough]];
    case Mark::Removed:
        painter.drawLine(QPointF(-far, 0), QPointF(far, 0));
        break;
    case Mark::Changed: {
        const double apart = size * 0.11;
        painter.drawLine(QPointF(-far, -apart), QPointF(far, -apart));
        painter.drawLine(QPointF(-far, apart), QPointF(far, apart));
        painter.drawLine(QPointF(-far * 0.55, far), QPointF(far * 0.55, -far));
        break;
    }
    case Mark::Moved: {
        const double head = size * 0.16;
        const double tip = size * 0.36;
        painter.drawLine(QPointF(0, -tip), QPointF(0, tip));
        for (const double way : {-1.0, 1.0})
            painter.drawPolyline(QPolygonF({QPointF(-head, way * (tip - head)), QPointF(0, way * tip), QPointF(head, way * (tip - head))}));
        break;
    }
    }
    painter.end();
    return picture;
}

void compare_look::hide(ScintillaEditBase *area)
{
    for (int mark = 0; mark < marks; ++mark) {
        set(area, SCI_MARKERDEFINE, firstBackground + mark, SC_MARK_EMPTY);
        set(area, SCI_MARKERDEFINE, firstSign + mark, SC_MARK_EMPTY);
    }
    area->send(SCI_INDICSETSTYLE, wordsIndicator, INDIC_HIDDEN);
    set(area, SCI_SETMARGINMASKN, margin, 0);
    set(area, SCI_SETMARGINWIDTHN, margin, 0);
}

void compare_look::clear(ScintillaEditBase *area)
{
    for (int mark = 0; mark < marks; ++mark) {
        set(area, SCI_MARKERDELETEALL, firstBackground + mark);
        set(area, SCI_MARKERDELETEALL, firstSign + mark);
    }
    area->send(SCI_SETINDICATORCURRENT, wordsIndicator);
    area->send(SCI_INDICATORCLEARRANGE, 0, area->send(SCI_GETLENGTH));
}

void compare_look::setMark(ScintillaEditBase *area, std::ptrdiff_t line, Mark mark)
{
    set(area, SCI_MARKERADDSET, line, (sptr_t(1) << (firstBackground + static_cast<int>(mark))) | (sptr_t(1) << (firstSign + static_cast<int>(mark))));
}

void compare_look::clearMark(ScintillaEditBase *area, std::ptrdiff_t line)
{
    const sptr_t there = area->send(SCI_MARKERGET, static_cast<uptr_t>(line));
    for (int mark = 0; mark < marks; ++mark) {
        for (const int marker : {firstBackground + mark, firstSign + mark}) {
            if ((there & (sptr_t(1) << marker)) != 0)
                set(area, SCI_MARKERDELETE, line, marker);
        }
    }
}

void compare_look::light(ScintillaEditBase *area, std::ptrdiff_t position, std::ptrdiff_t length)
{
    area->send(SCI_SETINDICATORCURRENT, wordsIndicator);
    set(area, SCI_INDICATORFILLRANGE, position, length);
}

CompareLook::CompareLook(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    set(m_area, SCI_SETMARGINTYPEN, compare_look::margin, SC_MARGIN_COLOUR);
    connect(m_area, &ScintillaEditBase::zoom, this, &CompareLook::fit);
}

CompareLook::~CompareLook()
{
    if (qobject_cast<ScintillaEditBase *>(parent()) != nullptr)
        compare_look::hide(m_area);
}

void CompareLook::showMarks(const TextTheme &theme)
{
    m_colors = compare_look::Colors::of(theme);
    sptr_t signs = 0;
    for (int mark = 0; mark < compare_look::marks; ++mark) {
        const int marker = firstBackground + mark;
        set(m_area, SCI_MARKERDEFINE, marker, SC_MARK_BACKGROUND);
        set(m_area, SCI_MARKERSETBACK, marker, number(m_colors.background[static_cast<std::size_t>(mark)]));
        signs |= sptr_t(1) << (firstSign + mark);
    }
    set(m_area, SCI_SETMARGINMASKN, compare_look::margin, signs);
    set(m_area, SCI_SETMARGINBACKN, compare_look::margin, m_area->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
    constexpr int opaque = 255;
    m_area->send(SCI_INDICSETSTYLE, wordsIndicator, INDIC_FULLBOX);
    m_area->send(SCI_INDICSETFORE, wordsIndicator, number(m_colors.words));
    m_area->send(SCI_INDICSETALPHA, wordsIndicator, opaque);
    m_area->send(SCI_INDICSETOUTLINEALPHA, wordsIndicator, opaque);
    m_area->send(SCI_INDICSETUNDER, wordsIndicator, 1);
    fit();
}

void CompareLook::show(const TextTheme &theme, bool isHighContrast)
{
    showMarks(theme);
    constexpr double leastInHighContrast = 7;  // WCAG 2, level AAA
    makeReadable(isHighContrast ? leastInHighContrast : tab_look::readableContrast);
}
void CompareLook::makeReadable(double least)
{
    // Without the theme set anew the letters still have the colors from here.
    for (const auto &[style, letters] : m_letters) {
        if (m_area->send(SCI_STYLEGETFORE, static_cast<uptr_t>(style)) == letters[1])
            m_area->send(SCI_STYLESETFORE, static_cast<uptr_t>(style), letters[0]);
    }
    m_letters.clear();
    const QColor paper = colorOf(m_area->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
    std::vector<QColor> backgrounds(m_colors.background.begin(), m_colors.background.end());
    backgrounds.push_back(m_colors.words);
    const auto lowest = [&backgrounds](const QColor &letters) {
        double found = tab_look::contrast(letters, backgrounds.front());
        for (const QColor &background : backgrounds)
            found = std::min(found, tab_look::contrast(letters, background));
        return found;
    };
    const QColor furthest = lowest(Qt::black) > lowest(Qt::white) ? Qt::black : Qt::white;
    for (int style = 0; style <= STYLE_MAX; ++style) {
        const QColor letters = colorOf(m_area->send(SCI_STYLEGETFORE, static_cast<uptr_t>(style)));
        // Never harder to read than on the paper; what the theme itself has pale there stays as pale.
        const double wanted = std::min(least, tab_look::contrast(letters, paper));
        constexpr double hardlyLess = 0.01;
        if (lowest(letters) >= wanted - hardlyLess)
            continue;
        constexpr int steps = 50;
        QColor better = letters;
        for (int step = 1; step <= steps && lowest(better) < wanted; ++step)
            better = tab_look::mixed(letters, furthest, static_cast<double>(step) / steps);
        const auto here = static_cast<uptr_t>(style);
        const sptr_t ofTheme = m_area->send(SCI_STYLEGETFORE, here);
        m_area->send(SCI_STYLESETFORE, here, number(better));
        m_letters[style] = {ofTheme, m_area->send(SCI_STYLEGETFORE, here)};
    }
}

sptr_t CompareLook::lettersOf(const ScintillaEditBase *area, int style)
{
    const sptr_t shown = area->send(SCI_STYLEGETFORE, static_cast<uptr_t>(style));
    const auto *look = area->findChild<CompareLook *>(Qt::FindDirectChildrenOnly);
    if (look == nullptr)
        return shown;
    const auto found = look->m_letters.find(style);
    // Another color than this one gave it: the theme was set again since.
    return found == look->m_letters.end() || found->second[1] != shown ? shown : found->second[0];
}
void CompareLook::fit()
{
    const double ratio = m_area->devicePixelRatioF();
    const int text = line_spacing::ofText(m_area);
    constexpr double percent = 100;
    const auto pixels = [ratio](int size) { return static_cast<int>(std::lround(size * ratio)); };
    set(m_area, SCI_RGBAIMAGESETWIDTH, pixels(text));
    set(m_area, SCI_RGBAIMAGESETHEIGHT, pixels(line_spacing::ofLine(m_area)));
    set(m_area, SCI_RGBAIMAGESETSCALE, std::lround(ratio * percent));
    for (int mark = 0; mark < compare_look::marks; ++mark) {
        const QImage picture = compare_look::signPicture(static_cast<compare_look::Mark>(mark), pixels(text), pixels(line_spacing::ofLine(m_area)), m_colors);
        set(m_area, SCI_MARKERDEFINERGBAIMAGE, firstSign + mark, reinterpret_cast<sptr_t>(picture.constBits()));
    }
    set(m_area, SCI_SETMARGINWIDTHN, compare_look::margin, text);
}

} // namespace chrono_text
