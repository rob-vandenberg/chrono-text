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

#include "marks/text_marks.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <memory>

// --- Version ------------------------------------------------------------
// marker.h 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Initial release

namespace chrono_text {

class Document;

// Marks every match in a text. It searches in a copy of the text, beside the program, and marks in short turns, so that the window never waits. Esc
// stops it, wherever the keyboard is.
class Marker : public QObject
{
    Q_OBJECT

public:
    struct Order {
        text_search::Query query;
        std::vector<text_search::Range> ranges;
        int kind = 1;
        bool hasBookmarks = false;  // the lines with a match get one
        bool purges = false;        // the marks of this kind go first, and with hasBookmarks every bookmark
        text_marks::Palette palette{};
    };

    explicit Marker(QObject *parent = nullptr);
    ~Marker() override;

    // Starts anew. What takes no time that can be noticed is ready before this returns.
    void start(Document *document, Order order);
    // Without an answer; what was marked stays.
    void stop();
    bool isMarking() const { return m_document != nullptr; }

signals:
    void finished(qint64 matches);
    // A regular expression takes too long: nothing was marked.
    void gaveUp();
    // The text changed, or its tab was closed.
    void interrupted();
    // By Esc.
    void stopped();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Job;
    void take();
    void markFor(int milliseconds);

    QPointer<Document> m_document;
    QPointer<ScintillaEditBase> m_area;
    Order m_order;
    std::vector<text_search::Range> m_found;
    std::size_t m_next = 0;
    std::ptrdiff_t m_line = -1;  // the last that got a bookmark
    QTimer m_turn;
    std::unique_ptr<Job> m_job;
    int m_jobNumber = 0;  // of the last one
};

} // namespace chrono_text
