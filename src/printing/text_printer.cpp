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

#include "printing/text_printer.h"

#include "printing/print_line.h"
#include "printing/print_spool.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFontMetricsF>
#include <QPainter>
#include <QPrinter>
#include <QTextLayout>

#include <algorithm>
#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// text_printer.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: A file name that is not given is a cancel
// v1.2.164: A comment says why its two colors stand in the code
// v0.2.91: Initial release

namespace chrono_text {

namespace {

// Never more bytes of one line at once.
constexpr std::int64_t longestPiece = 16 * 1024;

QFont lineFont(const PrintSettings::Line &line, int resolution)
{
    constexpr double pointsInInch = 72.0;
    QFont font(line.font);
    font.setPixelSize(std::max(1, qRound(line.size * resolution / pointsInInch)));
    font.setBold(line.isBold);
    font.setItalic(line.isItalic);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

// The bytes of the character that starts with this one, in UTF-8.
int bytesOf(unsigned char first)
{
    constexpr unsigned char two = 0xC2;
    constexpr unsigned char three = 0xE0;
    constexpr unsigned char four = 0xF0;
    constexpr unsigned char last = 0xF4;
    return first < two || first > last ? 1 : first < three ? 2 : first < four ? 3 : 4;
}

} // namespace

TextPrinter::TextPrinter(Job job, std::function<bool(int)> progress)
    : m_job(std::move(job))
    , m_progress(std::move(progress))
    , m_area(m_job.area)
{
}

std::int64_t TextPrinter::length() const
{
    return m_area.isNull() ? 0 : m_area->send(SCI_GETLENGTH);
}

void TextPrinter::measure()
{
    const int resolution = m_printer->resolution();
    const QFontMetricsF usual(m_styles->format(STYLE_DEFAULT).font());
    m_rowHeight = usual.height();
    m_tabWidth = usual.horizontalAdvance(QLatin1Char(' ')) * static_cast<qreal>(std::max<Scintilla::sptr_t>(1, m_area->send(SCI_GETTABWIDTH)));
    m_room = QRectF(0, 0, m_printer->width(), m_printer->height());
    const auto heightOf = [resolution](const PrintSettings::Line &line) {
        constexpr qreal withRoom = 1.5;  // the line and the room around it
        return line.isEmpty() ? 0 : QFontMetricsF(lineFont(line, resolution)).height() * withRoom;
    };
    // At least one row fits, whatever the settings say.
    m_room.setTop(std::min(heightOf(m_job.settings.header), m_room.height() / 3));
    m_room.setBottom(std::max(m_room.bottom() - heightOf(m_job.settings.footer), m_room.top() + m_rowHeight));
    if (m_job.settings.hasLineNumbers) {
        constexpr int fewestDigits = 4;
        const auto digits = std::max<qsizetype>(fewestDigits, QString::number(m_area->send(SCI_GETLINECOUNT)).size());
        const QFontMetricsF numbers(m_styles->format(STYLE_LINENUMBER).font());
        m_numberWidth = std::min(numbers.horizontalAdvance(QLatin1Char('9')) * static_cast<qreal>(digits + 2), m_room.width() / 2);
    }
}

TextPrinter::Result TextPrinter::print(QPrinter &printer)
{
    QPainter painter;
    PrintSpool spool;
    if (m_area.isNull())
        return Result::Failed;
    if (!spool.begin(painter, printer))
        return spool.isCancelled() ? Result::Cancelled : Result::Failed;
    m_printer = &printer;
    m_painter = &painter;
    m_styles.emplace(m_area, m_job.settings.colors, printer.resolution());
    measure();
    for (const Range &range : m_job.ranges)
        m_size += range.second - range.first;
    bool goesOn = true;
    for (std::size_t index = 0; goesOn && index < m_job.ranges.size(); ++index) {
        goesOn = printRange(m_job.ranges[index]);
        m_done += m_job.ranges[index].second - m_job.ranges[index].first;
    }
    const bool isWhole = (goesOn || m_isPastLast) && !m_hasFailed && !m_area.isNull() && m_hasDrawn;
    if (!isWhole)
        spool.breakOff(printer);
    const bool isComplete = painter.end() && !m_hasFailed && printer.printerState() != QPrinter::Error;
    if (!goesOn && !m_hasFailed && !m_isPastLast && !m_area.isNull())
        return Result::Cancelled;
    if (!isComplete || m_area.isNull())
        return Result::Failed;
    return m_hasDrawn ? Result::Printed : Result::NoSuchPage;
}

TextPrinter::Piece TextPrinter::read(std::int64_t from, std::int64_t end) const
{
    const Scintilla::sptr_t line = m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(from));
    const std::int64_t lineEnd = std::min<std::int64_t>(end, m_area->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(line)));
    const std::int64_t lineAfter = std::min<std::int64_t>(end, m_area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line + 1)));
    std::int64_t to = std::min(lineEnd, from + longestPiece);
    if (to < lineEnd)
        to = std::max<std::int64_t>(m_area->send(SCI_POSITIONBEFORE, static_cast<Scintilla::uptr_t>(to + 1)), from + 1);  // never in a character
    Piece piece;
    // The colors are made only as far as they are needed.
    if (m_area->send(SCI_GETENDSTYLED) < to)
        m_area->send(SCI_COLOURISE, static_cast<Scintilla::uptr_t>(m_area->send(SCI_GETENDSTYLED)), to);
    QByteArray cells(2 * static_cast<qsizetype>(to - from) + 2, '\0');
    Sci_TextRangeFull range{{from, to}, cells.data()};
    m_area->send(SCI_GETSTYLEDTEXTFULL, 0, reinterpret_cast<Scintilla::sptr_t>(&range));
    const auto byteAt = [&cells](std::int64_t place) { return static_cast<unsigned char>(cells[static_cast<qsizetype>(2 * place)]); };
    piece.end = to < lineEnd ? to : lineAfter;
    piece.endsLine = to >= lineEnd;
    bool isWordStart = true;
    for (std::int64_t place = 0; place < to - from;) {
        const unsigned char first = byteAt(place);
        const int style = static_cast<unsigned char>(cells[static_cast<qsizetype>(2 * place + 1)]);
        const int bytes = static_cast<int>(std::min<std::int64_t>(bytesOf(first), to - from - place));
        if (first == '\f' && m_job.settings.formFeedStartsPage) {
            piece.startsPage = true;
            piece.end = from + place + 1;
            // Alone at the end of its line it takes the line ending along.
            piece.endsLine = piece.end >= lineEnd;
            if (piece.endsLine)
                piece.end = lineAfter;
            break;
        }
        QString sign;
        constexpr unsigned char lastControl = 0x20;
        constexpr unsigned char deleted = 0x7F;
        if (first == '\t' || (first >= lastControl && first < deleted)) {
            sign = QLatin1Char(static_cast<char>(first));
        } else if (first > deleted) {
            QByteArray character;
            for (int index = 0; index < bytes; ++index)
                character.append(static_cast<char>(byteAt(place + index)));
            sign = QString::fromUtf8(character);
        }
        if (const char letters = m_styles->caseOf(style); letters != '\0' && !sign.isEmpty()) {
            const bool isUpper = letters == 'U' || (letters == 'C' && isWordStart);
            sign = isUpper ? sign.toUpper() : sign.toLower();
        }
        isWordStart = sign.isEmpty() || !sign.at(0).isLetterOrNumber();
        for (const QChar each : sign) {
            piece.text.append(each);
            piece.places.push_back(from + place);
            piece.styles.push_back(style);
        }
        place += bytes;
    }
    return piece;
}

bool TextPrinter::printRange(const Range &range)
{
    m_rangeStart = range.first;
    std::int64_t from = range.first;
    bool isNewLine = true;
    while (from < range.second) {
        if (m_area.isNull())
            return false;
        // The text can have become shorter meanwhile: another program can change its file.
        const std::int64_t end = std::min(range.second, length());
        if (from >= end)
            break;
        m_now = from;
        const Piece piece = read(from, end);
        std::optional<std::int64_t> line;
        if (isNewLine)
            line = m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(from)) + 1;
        const std::int64_t next = piece.text.isEmpty() && piece.startsPage ? piece.end : printPiece(piece, from, line);
        if (next < 0)
            return false;
        isNewLine = next == piece.end && piece.endsLine;
        from = std::max(next, from + 1);
        if (next == piece.end && piece.startsPage)
            m_hasPage = false;
    }
    return true;
}

std::int64_t TextPrinter::printPiece(const Piece &piece, std::int64_t from, std::optional<std::int64_t> line)
{
    QTextLayout layout(piece.text, m_styles->format(STYLE_DEFAULT).font());
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setTabStopDistance(m_tabWidth);
    option.setUseDesignMetrics(true);
    layout.setTextOption(option);
    QList<QTextLayout::FormatRange> formats;
    const auto signs = static_cast<int>(piece.text.size());
    for (int start = 0; start < signs;) {
        int end = start + 1;
        while (end < signs && piece.styles[static_cast<std::size_t>(end)] == piece.styles[static_cast<std::size_t>(start)])
            ++end;
        formats.append({start, end - start, m_styles->format(piece.styles[static_cast<std::size_t>(start)])});
        start = end;
    }
    layout.setFormats(formats);
    const qreal width = m_room.width() - m_numberWidth;
    layout.beginLayout();
    std::vector<QTextLine> rows;
    for (QTextLine row = layout.createLine(); row.isValid(); row = layout.createLine()) {
        row.setLineWidth(width);
        rows.push_back(row);
    }
    layout.endLayout();
    // The last row of a piece that ends in the middle of a line isn't full: the next piece starts with it.
    const bool leavesLast = !piece.endsLine && !piece.startsPage && rows.size() > 1;
    const std::size_t count = rows.size() - (leavesLast ? 1 : 0);
    for (std::size_t index = 0; index < std::max<std::size_t>(count, 1); ++index) {
        const qreal height = index < rows.size() ? std::max(m_rowHeight, rows[index].height()) : m_rowHeight;
        if (index < rows.size() && rows[index].textStart() < signs)
            m_now = std::max(m_now, piece.places[static_cast<std::size_t>(rows[index].textStart())]);
        if (!makeRoom(height))
            return -1;
        if (isWanted(m_page)) {
            if (index == 0 && line.has_value() && m_numberWidth > 0) {
                const QTextCharFormat &format = m_styles->format(STYLE_LINENUMBER);
                const QString number = QString::number(*line);
                const QFontMetricsF metrics(format.font());
                m_painter->setFont(format.font());
                m_painter->setPen(format.foreground().color());
                const qreal right = m_room.left() + m_numberWidth - metrics.horizontalAdvance(QLatin1Char('9')) * 2;
                const qreal baseline = m_y + (index < rows.size() ? rows[index].ascent() : metrics.ascent());
                m_painter->drawText(QPointF(right - metrics.horizontalAdvance(number), baseline), number);
            }
            if (index < rows.size()) {
                m_painter->setPen(m_styles->format(STYLE_DEFAULT).foreground().color());
                rows[index].draw(m_painter, QPointF(m_room.left() + m_numberWidth - rows[index].x(), m_y - rows[index].y()));
            }
        }
        m_y += height;
    }
    return leavesLast ? std::max(piece.places[static_cast<std::size_t>(rows.back().textStart())], from + 1) : piece.end;
}

bool TextPrinter::makeRoom(qreal height)
{
    if (m_hasPage && m_y + height <= m_room.bottom())
        return true;
    if (m_page > 0) {
        const std::int64_t done = m_done + m_now - m_rangeStart;
        if (!m_progress(static_cast<int>(std::clamp<std::int64_t>(done * all / std::max<std::int64_t>(m_size, 1), 0, all))) || m_area.isNull())
            return false;
        // No page after this one is wanted.
        if (!m_job.pages.isEmpty() && m_page >= m_job.pages.lastPage()) {
            m_isPastLast = true;
            return false;
        }
    }
    startPage();
    return !m_hasFailed;
}

void TextPrinter::startPage()
{
    ++m_page;
    m_hasPage = true;
    m_y = m_room.top();
    if (!isWanted(m_page))
        return;
    if (std::exchange(m_hasDrawn, true) && !m_printer->newPage()) {
        m_hasFailed = true;
        return;
    }
    // Paper is white of itself.
    if (m_styles->paper() != Qt::white)
        m_painter->fillRect(m_room, m_styles->paper());
    drawLine(m_job.settings.header, true);
    drawLine(m_job.settings.footer, false);
}

void TextPrinter::drawLine(const PrintSettings::Line &line, bool isHeader)
{
    if (line.isEmpty())
        return;
    const QFont font = lineFont(line, m_printer->resolution());
    const QFontMetricsF metrics(font);
    const qreal page = m_printer->height();
    const qreal gap = metrics.height() / 4;
    const QRectF place(0, isHeader ? 0 : page - metrics.height(), m_printer->width(), metrics.height());
    std::array<QString, 3> texts;
    std::array<qreal, 3> widths{};
    for (std::size_t index = 0; index < texts.size(); ++index) {
        texts[index] = m_job.variables.replacedIn(line.texts[index], m_page);
        widths[index] = metrics.horizontalAdvance(texts[index]);
    }
    const std::array<qreal, 3> rooms = print_line::roomsOf(widths, place.width(), metrics.horizontalAdvance(QLatin1Char(' ')) * 2);
    m_painter->setFont(font);
    // Black ink on paper, whatever the theme on the screen.
    m_painter->setPen(Qt::black);
    constexpr std::array<Qt::Alignment, 3> sides{Qt::AlignLeft, Qt::AlignHCenter, Qt::AlignRight};
    for (std::size_t index = 0; index < texts.size(); ++index)
        m_painter->drawText(place, static_cast<int>((sides[index] | Qt::AlignVCenter).toInt()) | Qt::TextSingleLine,
                            widths[index] > rooms[index] ? metrics.elidedText(texts[index], Qt::ElideMiddle, rooms[index]) : texts[index]);
    constexpr qreal thickness = 0.5 / 72;  // half a point
    m_painter->setPen(QPen(Qt::black, thickness * m_printer->resolution()));
    const qreal y = isHeader ? place.bottom() + gap : place.top() - gap;
    m_painter->drawLine(QPointF(place.left(), y), QPointF(place.right(), y));
}

} // namespace chrono_text
