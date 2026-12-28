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

#include "compare/compared_lines.h"
#include "compare/line_moves.h"
#include "documents/document.h"

#include <ScintillaEditBase.h>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <array>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// comparison.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {
// Some whole lines of a text.
struct LineRange {
    std::ptrdiff_t first = 0;
    std::ptrdiff_t count = 0;
};

// Two open texts and the result of comparing them: 0 is the old one, 1 the new one. It marks the lines in both text areas, and the marks stay with their
// lines when the texts change. Once it is deleted nothing of it is left in them.
class Comparison : public QObject
{
    Q_OBJECT

public:
    enum class Kind { Files, LastSave, Clipboard, Git, Svn };

    // Lines beside each other that differ, in one text or in both, up to the next equal line.
    struct Difference {
        std::array<std::ptrdiff_t, 2> first{};  // where a text has no line of it: the line that stands below it
        std::array<std::ptrdiff_t, 2> count{};
    };
    struct Counts {
        int added = 0;
        int removed = 0;
        int changed = 0;
        int moved = 0;
    };

    Comparison(Kind kind, const std::array<Document *, 2> &documents, const std::array<ScintillaEditBase *, 2> &areas, QObject *parent);
    ~Comparison() override;

    Kind kind() const { return m_kind; }
    Document *document(int side) const { return m_documents.at(static_cast<std::size_t>(side)); }
    ScintillaEditBase *area(int side) const { return m_areas.at(static_cast<std::size_t>(side)); }
    // The side of a document; -1 when it isn't in this comparison.
    int sideOf(const Document *document) const;

    // Shows this result. `ranges`: the lines that were compared.
    void take(const ComparedLines &lines, const std::array<LineRange, 2> &ranges);
    // Only selected lines were compared.
    bool isPart() const { return m_isPart; }
    // The compared lines, as far as they are still there: all lines, also those that came since, unless only selected lines were compared.
    std::array<LineRange, 2> ranges() const;

    const std::vector<ComparedLine> &lines(int side) const;
    // The lines that stand level, one of each text, from top to bottom.
    std::vector<std::array<std::ptrdiff_t, 2>> levels() const;
    const std::vector<Difference> &differences() const;
    const Counts &counts() const;

    // One of the texts was changed after they were compared.
    bool isOutdated() const { return m_isOutdated; }
    void setOutdated();
    // The old text isn't that of the file any more: outdated, also when the same two texts are compared once more.
    void setBehind(bool isBehind);

signals:
    // Other lines stand level, or other lines differ.
    void changed();
    void outdated();

private:
    void follow(int side, bool isInserted, std::ptrdiff_t position, std::ptrdiff_t linesAdded);
    void mark(int side, std::ptrdiff_t line) const;
    // Gives the lines the numbers they have since the texts were changed.
    void settle() const;
    void settle(std::size_t side) const;
    void findDifferences() const;
    Kind m_kind;
    std::array<QPointer<Document>, 2> m_documents;
    std::array<QPointer<ScintillaEditBase>, 2> m_areas;
    mutable ComparedLines m_lines;
    mutable std::array<LineMoves, 2> m_moves;  // what m_lines doesn't have yet
    QTimer m_settling;  // runs while more changes can come at once, as when all matches are replaced
    std::array<LineRange, 2> m_ranges;
    // From before a text was emptied: a file that is read again comes in from its start.
    std::array<std::optional<LineRange>, 2> m_rangesBefore;
    mutable std::vector<Difference> m_differences;
    mutable Counts m_counts;
    bool m_isPart = false;
    bool m_isOutdated = false;
    bool m_isBehind = false;
    bool m_hasMore = false;  // changes that weren't told yet
};

} // namespace chrono_text
