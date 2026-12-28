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

#include "document_map/map_picture.h"
#include "documents/line_gaps.h"
#include "marks/text_marks.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QStringDecoder>

#include <algorithm>
#include <array>
#include <cmath>

// --- Version ------------------------------------------------------------
// map_picture.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.164: A comment says why its two colors stand in the code
// v0.2.94: Mark
// v0.2.84: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

sptr_t ask(const ScintillaEditBase *area, unsigned int message, sptr_t first = 0, sptr_t second = 0)
{
    return area->send(message, static_cast<uptr_t>(first), second);
}

QRgb colorOf(sptr_t value)
{
    constexpr int byte = 0xFF;
    return qRgb(static_cast<int>(value & byte), static_cast<int>((value >> 8) & byte), static_cast<int>((value >> 16) & byte));
}

QRgb between(QRgb one, QRgb other, float share)
{
    const auto part = [share](int from, int to) { return from + static_cast<int>(std::lround(static_cast<float>(to - from) * share)); };
    return qRgb(part(qRed(one), qRed(other)), part(qGreen(one), qGreen(other)), part(qBlue(one), qBlue(other)));
}

// The text with a style behind each byte.
QByteArray styledText(const ScintillaEditBase *area, sptr_t from, sptr_t to)
{
    QByteArray styled(2 * (to - from) + 2, '\0');
    Sci_TextRangeFull range{{from, to}, styled.data()};
    area->send(SCI_GETSTYLEDTEXTFULL, 0, reinterpret_cast<sptr_t>(&range));
    styled.chop(2);
    return styled;
}

// How many columns a line has before it wraps.
int columnsInView(const ScintillaEditBase *area, double characterWidth)
{
    sptr_t margins = ask(area, SCI_GETMARGINLEFT) + ask(area, SCI_GETMARGINRIGHT);
    for (int margin = 0; margin < ask(area, SCI_GETMARGINS); ++margin)
        margins += ask(area, SCI_GETMARGINWIDTHN, margin);
    return std::max(1, static_cast<int>((area->viewport()->width() - static_cast<int>(margins)) / characterWidth));
}

} // namespace

// What is empty beside a comparison isn't in the map: its rows are those of the text alone.
std::int64_t MapPlace::textRow(const ScintillaEditBase *area, std::int64_t shownRow)
{
    const LineGaps *gaps = LineGaps::find(area);
    return gaps == nullptr ? shownRow : gaps->textRow(shownRow);
}

std::int64_t MapPlace::shownRow(const ScintillaEditBase *area, std::int64_t textRow)
{
    const LineGaps *gaps = LineGaps::find(area);
    return gaps == nullptr ? textRow : gaps->shownRow(textRow);
}

MapPlace MapPlace::of(const ScintillaEditBase *area, int height, int rowHeight)
{
    MapPlace place;
    place.rowHeight = rowHeight;
    place.rows = std::max<std::int64_t>(1, textRow(area, ask(area, SCI_VISIBLEFROMDOCLINE, ask(area, SCI_GETLINECOUNT))));
    const std::int64_t shown = ask(area, SCI_GETFIRSTVISIBLELINE);
    place.firstRow = textRow(area, shown);
    place.rowsInView = std::max<std::int64_t>(1, textRow(area, shown + ask(area, SCI_LINESONSCREEN)) - place.firstRow);
    const bool stopsAtEnd = ask(area, SCI_GETENDATLASTLINE) != 0;
    place.lastFirst = std::max({std::int64_t(0), place.firstRow, stopsAtEnd ? place.rows - place.rowsInView : place.rows - 1});
    const auto beyond = static_cast<double>(place.extent() * rowHeight - height);
    if (beyond > 0 && place.lastFirst > 0)
        place.top = std::round(beyond * static_cast<double>(place.firstRow) / static_cast<double>(place.lastFirst));
    return place;
}

std::int64_t MapPlace::dragged(std::int64_t from, double distance, int height) const
{
    if (lastFirst <= 0)
        return 0;
    // While the text goes on one line, the box goes on this much: the map moves the other way.
    const double beyond = std::max(0.0, static_cast<double>(extent() * rowHeight - height));
    const double step = rowHeight - beyond / static_cast<double>(lastFirst);
    constexpr double least = 0.001;
    return std::clamp<std::int64_t>(from + std::llround(distance / std::max(step, least)), 0, lastFirst);
}

std::vector<MapPicture::Cell> MapPicture::cellsOf(const QByteArray &styled, int tabWidth, const std::vector<Mark> &marks)
{
    std::size_t next = 0;
    std::vector<Cell> cells;
    cells.reserve(static_cast<std::size_t>(styled.size() / 2));
    for (qsizetype at = 0; at < styled.size(); at += 2) {
        const auto byte = static_cast<unsigned char>(styled[at]);
        const auto style = static_cast<unsigned char>(styled[at + 1]);
        while (next < marks.size() && marks[next].end <= at / 2)
            ++next;
        const Mark mark = next < marks.size() ? marks[next] : Mark();
        if (byte == '\t') {
            do
                cells.push_back({U' ', style, mark.color, mark.border});
            while (cells.size() % static_cast<std::size_t>(tabWidth) != 0);
        } else if (byte < 0x80) {
            cells.push_back({byte < U' ' ? U' ' : static_cast<char32_t>(byte), style, mark.color, mark.border});
        } else {
            const int length = byte >= 0xF0 ? 4 : byte >= 0xE0 ? 3 : 2;
            constexpr std::array<int, 5> firstBits{0, 0, 0x1F, 0x0F, 0x07};
            char32_t character = byte & static_cast<unsigned>(firstBits.at(static_cast<std::size_t>(length)));
            for (int next = 1; next < length && at + 2 < styled.size() && (static_cast<unsigned char>(styled[at + 2]) & 0xC0) == 0x80; ++next) {
                at += 2;
                character = (character << 6) | (static_cast<unsigned char>(styled[at]) & 0x3FU);
            }
            cells.push_back({character, style, mark.color, mark.border});
        }
    }
    return cells;
}

std::vector<MapPicture::Mark> MapPicture::marksOf(const ScintillaEditBase *area, std::ptrdiff_t from, std::ptrdiff_t to)
{
    std::vector<Mark> marks;
    for (std::ptrdiff_t place = from; place < to;) {
        const text_marks::Shown shown = text_marks::shownAt(area, place);
        place = shown.end;
        const auto seen = [](const std::optional<int> &color) { return color ? std::optional(colorOf(*color)) : std::nullopt; };
        marks.push_back({place - from, seen(shown.color), seen(shown.border)});
    }
    return marks;
}

// Where each line of the screen starts in a wrapped line: before a word, as in the text area. There it goes by pixels, here by columns.
std::vector<std::size_t> MapPicture::rowsOf(const std::vector<Cell> &cells, int columns, int rows)
{
    std::vector<std::size_t> starts{0};
    const auto width = static_cast<std::size_t>(columns);
    while (static_cast<int>(starts.size()) < rows && starts.back() + width < cells.size()) {
        std::size_t next = starts.back() + width;
        while (next > starts.back() && !(cells[next - 1].character == U' ' && cells[next].character != U' '))
            --next;
        starts.push_back(next == starts.back() ? next + width : next);
    }
    return starts;
}

const MapPicture::Glyph &MapPicture::glyphOf(char32_t character, int width, int height)
{
    const auto known = m_glyphs.constFind(character);
    if (known != m_glyphs.constEnd())
        return *known;
    // Drawn large, and made small: so every letter keeps its own shade.
    constexpr int larger = 8;
    constexpr double ofHeight = 0.8;
    QFont font(m_font);
    font.setPixelSize(std::max(1, static_cast<int>(height * larger * ofHeight)));
    const QFontMetricsF metrics(font);
    const QString text = QString::fromUcs4(&character, 1);
    const double letter = metrics.horizontalAdvance(text);
    Glyph glyph;
    glyph.cells = letter > metrics.horizontalAdvance(u'0') * 1.5 ? 2 : 1;
    const int wide = width * glyph.cells;
    QImage large(wide * larger, height * larger, QImage::Format_Grayscale8);
    // A mask: how much ink a letter has. Nobody sees these two colors.
    large.fill(Qt::black);
    QPainter painter(&large);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.scale(large.width() / std::max(1.0, letter), 1);
    painter.drawText(QPointF(0, metrics.ascent()), text);
    painter.end();
    glyph.cover.resize(static_cast<std::size_t>(wide * height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < wide; ++x) {
            int sum = 0;
            for (int row = 0; row < larger; ++row) {
                const uchar *line = large.constScanLine(y * larger + row) + x * larger;
                for (int column = 0; column < larger; ++column)
                    sum += line[column];
            }
            constexpr float stronger = 1.7F;  // a thin letter would hardly show
            glyph.cover[static_cast<std::size_t>(y * wide + x)] = std::min(1.0F, stronger * static_cast<float>(sum) / (255.0F * larger * larger));
        }
    }
    constexpr qsizetype mostGlyphs = 5000;
    if (m_glyphs.size() > mostGlyphs)
        m_glyphs.clear();
    return *m_glyphs.insert(character, std::move(glyph));
}

std::optional<QImage> MapPicture::draw(const ScintillaEditBase *area, QSize size, const MapPlace &place, int width)
{
    QByteArray font(static_cast<qsizetype>(ask(area, SCI_STYLEGETFONT, STYLE_DEFAULT)) + 1, '\0');
    area->send(SCI_STYLEGETFONT, STYLE_DEFAULT, reinterpret_cast<sptr_t>(font.data()));
    font.chop(1);
    if (const QString name = QString::fromUtf8(font); name != m_font || width != m_width) {
        m_glyphs.clear();
        m_font = name;
        m_width = width;
    }
    const int height = place.rowHeight;
    const QRgb background = colorOf(ask(area, SCI_STYLEGETBACK, STYLE_DEFAULT));
    QImage picture(size, QImage::Format_RGB32);
    picture.fill(background);

    const auto firstRow = static_cast<std::int64_t>(place.top / height);
    const std::int64_t endRow = std::min<std::int64_t>(place.rows, firstRow + size.height() / height + 2);
    const sptr_t firstLine = ask(area, SCI_DOCLINEFROMVISIBLE, MapPlace::shownRow(area, firstRow));
    const sptr_t lastLine = ask(area, SCI_DOCLINEFROMVISIBLE, MapPlace::shownRow(area, std::max(firstRow, endRow - 1)));
    // Long lines count as far as they show, lines that are folded away not at all.
    const double characterWidth = std::max<double>(1, static_cast<double>(ask(area, SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<sptr_t>("0000000000")))) / 10;
    const bool isWrapped = ask(area, SCI_GETWRAPMODE) != SC_WRAP_NONE;
    const int firstColumn = isWrapped ? 0 : static_cast<int>(static_cast<double>(ask(area, SCI_GETXOFFSET)) / characterWidth);
    const sptr_t start = ask(area, SCI_POSITIONFROMLINE, firstLine);
    const sptr_t end = ask(area, SCI_GETLINEENDPOSITION, lastLine);
    if (end - start > mostBytes)
        return std::nullopt;
    // The text area colors what it shows; the map can reach further.
    if (const sptr_t styled = ask(area, SCI_GETENDSTYLED); styled < end) {
        const sptr_t from = ask(area, SCI_POSITIONFROMLINE, ask(area, SCI_LINEFROMPOSITION, styled));
        if (end - from > mostBytes)
            return std::nullopt;
        ask(area, SCI_COLOURISE, from, end);
    }

    std::array<std::optional<std::pair<QRgb, QRgb>>, 256> colors;  // of the text and behind it
    const auto colorsOf = [&](unsigned char style) -> const std::pair<QRgb, QRgb> & {
        auto &known = colors.at(style);
        if (!known)
            known = {colorOf(ask(area, SCI_STYLEGETFORE, style)), colorOf(ask(area, SCI_STYLEGETBACK, style))};
        return *known;
    };
    const int tabWidth = std::max(1, static_cast<int>(ask(area, SCI_GETTABWIDTH)));
    const int columns = isWrapped ? columnsInView(area, characterWidth) : 0;
    const int columnsShown = size.width() / width + 1;
    sptr_t shownLine = -1;
    std::int64_t lineRow = 0;
    std::vector<Cell> cells;
    std::vector<std::size_t> starts;
    for (std::int64_t row = firstRow; row < endRow; ++row) {
        const sptr_t line = ask(area, SCI_DOCLINEFROMVISIBLE, MapPlace::shownRow(area, row));
        if (line != shownLine) {
            shownLine = line;
            lineRow = MapPlace::textRow(area, ask(area, SCI_VISIBLEFROMDOCLINE, line));
            const sptr_t lineStart = ask(area, SCI_POSITIONFROMLINE, line);
            const sptr_t lineEnd = ask(area, SCI_GETLINEENDPOSITION, line);
            cells = cellsOf(styledText(area, lineStart, lineEnd), tabWidth, marksOf(area, lineStart, lineEnd));
            starts = isWrapped ? rowsOf(cells, columns, static_cast<int>(ask(area, SCI_WRAPCOUNT, line))) : std::vector<std::size_t>{static_cast<std::size_t>(firstColumn)};
        }
        const auto part = static_cast<std::size_t>(row - lineRow);
        if (part >= starts.size())
            continue;
        const std::size_t until = std::min(part + 1 < starts.size() ? starts[part + 1] : cells.size(), starts[part] + static_cast<std::size_t>(columnsShown));
        const int y = static_cast<int>(static_cast<double>(row * height) - place.top);
        int x = 0;
        for (std::size_t at = starts[part]; at < until; ++at) {
            const auto &[fore, ownBack] = colorsOf(cells[at].style);
            constexpr float covered = text_marks::transparency / 255.0F;
            const QRgb back = cells[at].mark ? between(ownBack, *cells[at].mark, covered) : ownBack;
            const Glyph *glyph = cells[at].character == U' ' ? nullptr : &glyphOf(cells[at].character, width, height);
            const int wide = glyph == nullptr ? width : width * glyph->cells;
            if (glyph != nullptr || back != background) {
                for (int down = std::max(0, -y); down < height && y + down < size.height(); ++down) {
                    auto *pixels = reinterpret_cast<QRgb *>(picture.scanLine(y + down));
                    for (int along = 0; along < wide && x + along < size.width(); ++along)
                        pixels[x + along] = glyph == nullptr ? back : between(back, fore, glyph->cover[static_cast<std::size_t>(down * wide + along)]);
                }
            }
            if (const std::optional<QRgb> &border = cells[at].border) {
                const bool isFirst = at == starts[part] || cells[at - 1].border != border;
                const bool isLast = at + 1 == until || cells[at + 1].border != border;
                for (int down = std::max(0, -y); down < height && y + down < size.height(); ++down) {
                    auto *pixels = reinterpret_cast<QRgb *>(picture.scanLine(y + down));
                    for (int along = 0; along < wide && x + along < size.width(); ++along) {
                        if (down == 0 || down == height - 1 || (isFirst && along == 0) || (isLast && along == wide - 1))
                            pixels[x + along] = *border;
                    }
                }
            }
            x += wide;
            if (x >= size.width())
                break;
        }
    }
    return picture;
}

} // namespace chrono_text
