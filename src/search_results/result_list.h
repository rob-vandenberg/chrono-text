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

#include "search/search_options.h"
#include "search_results/found_file.h"
#include "search_results/found_text.h"

#include <QWidget>

#include <memory>
#include <optional>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// result_list.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.73: Find in Files: how many files were skipped
// v0.2.72: Initial release

namespace chrono_text {

struct TextTheme;

// A finished search, to be put in the list.
struct FoundResults {
    struct File {
        std::shared_ptr<FoundFile> file;
        FoundText found;
    };
    QString text;    // what was searched
    QString manner;  // "Normal: Case/Word"
    int searched = 0;  // files
    int skipped = 0;   // files and folders
    bool isStopped = false;
    std::vector<File> files;  // those with results
};

// The list of search results, the newest search on top: searches, the files in each, and the lines in those, which can be
// folded. It only holds and shows them; it asks for a result to be opened.
class ResultList : public QWidget
{
    Q_OBJECT

public:
    explicit ResultList(QWidget *parent = nullptr);

    // One match in the list.
    struct Result {
        std::shared_ptr<FoundFile> file;
        int hit = 0;
        int line = 0;       // where it was, from 1
        QByteArray text;    // that of the match, as far as the list shows it
    };

    ScintillaEditBase *textArea() const { return m_area; }
    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }
    void showTheme(const TextTheme &theme);
    void setWrapsLines(bool wraps);

    void add(const FoundResults &results);
    bool isEmpty() const { return m_rows.empty(); }
    // Whether the newest search found something.
    bool hasResults() const { return newestHasResults(); }
    // The next result of the newest search, or the one before, and on from the other side.
    std::optional<Result> next(bool isBackward);
    // Of the search with the caret: the rows that hold a text.
    FoundResults searchedAgain(const SearchOptions &options, const ResultManner &manner) const;

    void foldAll(bool isFolded);
    void copy();
    void selectAll();
    // Of a search or a file that is selected, everything under it belongs to it.
    QString selectedLines() const;
    QStringList selectedPaths() const;
    void removeSelected();
    void clear();

    // "12 hits in 3 files of 40 searched".
    static QString summary(int hits, int files, int searched, const CRegionalFormats &regionalFormats, int skipped = 0);
    static QString mannerOf(const SearchOptions &options);

signals:
    void chosen(const chrono_text::ResultList::Result &result);
    // There are results, or none any more.
    void changed();
    void menuAsked(const QPoint &place);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class Level { Search, File, Line };
    struct Search {
        QString text;
        QString manner;
        int searched = 0;
        int skipped = 0;
        bool isStopped = false;
    };
    struct Row {
        Level level = Level::Line;
        std::shared_ptr<Search> search;   // of a search
        std::shared_ptr<FoundFile> file;  // of the others
        int firstHit = 0;
        int hits = 0;
        int line = 0;
        int prefix = 0;
    };
    // The first and the last row.
    struct Block {
        int first = 0;
        int last = -1;
    };

    int lineOf(text_search::Position place) const;
    int caretLine() const;
    text_search::Position startOf(int line) const;
    QByteArray textOf(int line) const;  // without the line ending
    bool newestHasResults() const;
    int endOf(int line) const;  // behind everything that belongs to the row
    Block selectedRows() const;
    QString headerOf(const Search &search, int hits, int files) const;
    QString headerOf(const FoundFile &file, int hits) const;
    QString hitsText(int hits) const;
    // Writes the numbers of a search or a file again.
    void showHeader(int line);
    void styleLine(int line, char style);
    void remove(Block block);
    Result resultAt(int line, int hit) const;
    void choose(text_search::Position place);
    void goTo(int line, int hit);

    ScintillaEditBase *m_area;
    CRegionalFormats m_regionalFormats;
    std::vector<Row> m_rows;  // one for each line of the list
    int m_hitRow = -1;  // where next() was last, and
    int m_hitInRow = 0;  // at which match there
};

} // namespace chrono_text
