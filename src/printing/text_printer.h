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

#include "printing/print_settings.h"
#include "printing/print_styles.h"
#include "printing/print_variables.h"

#include <QPageRanges>
#include <QPointer>
#include <QRectF>
#include <QString>

#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

class QPainter;
class QPrinter;
class QTextLayout;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_printer.h 0.2.91

// --- Version history ----------------------------------------------------
// v0.2.91: Initial release

namespace chrono_text {

// Puts a text on paper, page by page. It reads only what the next rows need, so a long text, or one long line, takes no more memory
// than a short one.
class TextPrinter
{
public:
    enum class Result { Printed, Cancelled, Failed, NoSuchPage };
    using Range = std::pair<std::int64_t, std::int64_t>;  // from and to, in bytes

    struct Job {
        ScintillaEditBase *area;
        std::vector<Range> ranges;  // the parts to print, each on lines of its own
        PrintSettings settings;
        PrintVariables variables;
        QPageRanges pages;  // empty: all
    };
    // `progress` gets the part that is done, 0 to all, after every page; false stops the printing.
    static constexpr int all = 100000;  // so many, that a progress of a very long text still moves often
    TextPrinter(Job job, std::function<bool(int)> progress);

    Result print(QPrinter &printer);
    // Of the pages the text has, as far as they were made.
    int pageCount() const { return m_page; }

private:
    // A part of a line that is laid out at once.
    struct Piece {
        QString text;
        std::vector<std::int64_t> places;  // where each sign of `text` begins in the document
        std::vector<int> styles;
        std::int64_t end = 0;       // in the document, what comes after it
        bool endsLine = false;
        bool startsPage = false;    // a form feed came after it
    };
    Piece read(std::int64_t from, std::int64_t end) const;
    bool printRange(const Range &range);
    // The rows of a piece; gives where the next one starts.
    std::int64_t printPiece(const Piece &piece, std::int64_t from, std::optional<std::int64_t> line);
    bool makeRoom(qreal height);
    void startPage();
    void drawLine(const PrintSettings::Line &line, bool isHeader);
    void measure();
    bool isWanted(int page) const { return m_job.pages.isEmpty() || m_job.pages.contains(page); }
    std::int64_t length() const;

    Job m_job;
    std::function<bool(int)> m_progress;
    QPointer<ScintillaEditBase> m_area;
    std::optional<PrintStyles> m_styles;
    QPrinter *m_printer = nullptr;
    QPainter *m_painter = nullptr;
    QRectF m_room;             // for the text with its line numbers
    qreal m_numberWidth = 0;
    qreal m_rowHeight = 0;
    qreal m_tabWidth = 0;
    qreal m_y = 0;
    int m_page = 0;
    bool m_hasPage = false;    // one is being filled
    bool m_hasDrawn = false;   // something is on paper
    bool m_hasFailed = false;
    bool m_isPastLast = false; // no page that comes now is wanted
    std::int64_t m_size = 0;   // of all ranges
    std::int64_t m_done = 0;   // of the ranges before this one
    std::int64_t m_rangeStart = 0;
    std::int64_t m_now = 0;
};

} // namespace chrono_text
