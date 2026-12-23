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

#include "search_results/result_list.h"

#include "documents/line_spacing.h"
#include "editor_themes/text_theme.h"
#include "search/text_search.h"
#include "search_results/result_look.h"
#include "text_area_keys.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// result_list.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.148: Uses line_spacing in place of line_height
// v1.0.139: Localization is called Regional Formats
// v0.2.114: The margin is as wide as the letters ask for when the lines are higher
// v0.2.73: Find in Files: how many files were skipped
// v0.2.72: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;
using text_search::Position;
using text_search::Range;

constexpr uptr_t foldMargin = 1;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

sptr_t pointer(const QByteArray &bytes)
{
    return reinterpret_cast<sptr_t>(bytes.constData());
}

// The list may only be changed by the program.
class Writing
{
public:
    explicit Writing(ScintillaEditBase *area) : m_area(area) { m_area->send(SCI_SETREADONLY, 0); }
    ~Writing() { m_area->send(SCI_SETREADONLY, 1); }
    Writing(const Writing &) = delete;
    Writing &operator=(const Writing &) = delete;

private:
    ScintillaEditBase *m_area;
};

// On one line, whatever signs it holds.
QString onOneLine(QString text)
{
    for (QChar &letter : text) {
        if (letter.category() == QChar::Other_Control || letter.category() == QChar::Separator_Line || letter.category() == QChar::Separator_Paragraph)
            letter = u' ';
    }
    return text;
}

// The keys that would change the text in the tab while the list has the keyboard.
bool isEditingKey(const QKeyEvent &event)
{
    return event.matches(QKeySequence::Copy) || event.matches(QKeySequence::SelectAll) || event.matches(QKeySequence::Cut) || event.matches(QKeySequence::Paste)
           || event.matches(QKeySequence::Undo) || event.matches(QKeySequence::Redo) || event.matches(QKeySequence::Delete);
}

bool isEnter(const QKeyEvent &event)
{
    return (event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter) && (event.modifiers() & ~Qt::KeypadModifier) == Qt::NoModifier;
}

} // namespace

ResultList::ResultList(QWidget *parent)
    : QWidget(parent)
    , m_area(new ScintillaEditBase)
{
    auto *inside = new QVBoxLayout(this);
    inside->setContentsMargins(0, 0, 0, 0);
    inside->addWidget(m_area);
    setFocusProxy(m_area);
    const auto send = [this](unsigned int message, uptr_t first = 0, sptr_t second = 0) { m_area->send(message, first, second); };
    send(SCI_SETCODEPAGE, SC_CP_UTF8);
    send(SCI_SETUNDOCOLLECTION, 0);
    send(SCI_USEPOPUP, SC_POPUP_NEVER);
    send(SCI_SETSCROLLWIDTH, 1);
    send(SCI_SETSCROLLWIDTHTRACKING, 1);
    for (uptr_t margin = 0; margin < 3; ++margin)
        send(SCI_SETMARGINWIDTHN, margin, 0);
    send(SCI_SETMARGINTYPEN, foldMargin, SC_MARGIN_SYMBOL);
    send(SCI_SETMARGINMASKN, foldMargin, SC_MASK_FOLDERS);
    send(SCI_SETMARGINSENSITIVEN, foldMargin, 1);
    send(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
    send(SCI_SETREADONLY, 1);
    text_area_keys::follow(m_area);
    m_area->installEventFilter(this);
    m_area->viewport()->installEventFilter(this);
    connect(m_area, &ScintillaEditBase::zoom, this, [this] { m_area->send(SCI_SETMARGINWIDTHN, foldMargin, line_spacing::ofText(m_area)); });
    connect(m_area, &ScintillaEditBase::doubleClick, this, [this](Position place) {
        if (place >= 0)
            choose(place);
    });
}

void ResultList::showTheme(const TextTheme &theme)
{
    result_look::show(m_area, theme);
}

void ResultList::setWrapsLines(bool wraps)
{
    m_area->send(SCI_SETWRAPMODE, wraps ? SC_WRAP_WORD : SC_WRAP_NONE);
}

int ResultList::lineOf(Position place) const
{
    return static_cast<int>(m_area->send(SCI_LINEFROMPOSITION, number(place)));
}

int ResultList::caretLine() const
{
    return lineOf(m_area->send(SCI_GETCURRENTPOS));
}

Position ResultList::startOf(int line) const
{
    return m_area->send(SCI_POSITIONFROMLINE, number(line));
}

QByteArray ResultList::textOf(int line) const
{
    const Position start = startOf(line);
    const Position length = startOf(line + 1) - 1 - start;
    return {reinterpret_cast<const char *>(m_area->send(SCI_GETRANGEPOINTER, number(start), length)), length};
}

int ResultList::endOf(int line) const
{
    const auto size = static_cast<int>(m_rows.size());
    int end = line + 1;
    while (end < size && m_rows[static_cast<std::size_t>(end)].level > m_rows[static_cast<std::size_t>(line)].level)
        ++end;
    return end;
}

bool ResultList::newestHasResults() const
{
    return m_rows.size() > 1 && m_rows[1].level == Level::File;
}

QString ResultList::hitsText(int hits) const
{
    return hits == 1 ? tr("1 hit") : tr("%1 hits").arg(m_regionalFormats.number(hits, 0));
}

QString ResultList::summary(int hits, int files, int searched, const CRegionalFormats &regionalFormats, int skipped)
{
    const auto shown = [&regionalFormats](int value) { return regionalFormats.number(value, 0); };
    const QString first = hits == 1 ? tr("1 hit") : tr("%1 hits").arg(shown(hits));
    const QString second = files == 1 ? tr("in 1 file") : tr("in %1 files").arg(shown(files));
    const QString summary = tr("%1 %2 of %3 searched", "12 hits / in 3 files / 40").arg(first, second, shown(searched));
    return skipped == 0 ? summary : tr("%1, %2 skipped", "12 hits in 3 files of 40 searched / 5").arg(summary, shown(skipped));
}

QString ResultList::mannerOf(const SearchOptions &options)
{
    const QString mode = options.mode == SearchMode::Normal ? tr("Normal") : options.mode == SearchMode::Extended ? tr("Extended") : tr("Regular expression");
    QStringList ticks;
    if (options.matchesCase)
        ticks += tr("Case");
    if (options.searchesWholeWords())
        ticks += tr("Word");
    return ticks.isEmpty() ? mode : mode + QStringLiteral(": ") + ticks.join(u'/');
}

QString ResultList::headerOf(const Search &search, int hits, int files) const
{
    const QString header = tr("Search \"%1\" (%2) [%3]").arg(onOneLine(search.text), summary(hits, files, search.searched, m_regionalFormats, search.skipped), search.manner);
    return search.isStopped ? header + u' ' + tr("(stopped)") : header;
}

QString ResultList::headerOf(const FoundFile &file, int hits) const
{
    return QStringLiteral(" %1 (%2)").arg(onOneLine(file.name()), hitsText(hits));
}

void ResultList::styleLine(int line, char style)
{
    m_area->send(SCI_STARTSTYLING, number(startOf(line)));
    m_area->send(SCI_SETSTYLING, number(startOf(line + 1) - startOf(line)), style);
}

void ResultList::add(const FoundResults &results)
{
    auto search = std::make_shared<Search>(Search{results.text, results.manner, results.searched, results.skipped, results.isStopped});
    QByteArray text;
    QByteArray styles;
    std::vector<Row> rows;
    int hits = 0;
    for (const FoundResults::File &each : results.files)
        hits += each.found.hits();
    const auto addHeader = [&](const QString &header, char style) {
        const QByteArray line = header.toUtf8() + '\n';
        text += line;
        styles += QByteArray(line.size(), style);
    };
    addHeader(headerOf(*search, hits, static_cast<int>(results.files.size())), result_style::search);
    rows.push_back({.level = Level::Search, .search = search, .file = nullptr});
    for (const FoundResults::File &each : results.files) {
        addHeader(headerOf(*each.file, each.found.hits()), result_style::file);
        rows.push_back({.level = Level::File, .search = nullptr, .file = each.file});
        text += each.found.text;
        styles += each.found.styles;
        for (const FoundText::Row &row : each.found.rows)
            rows.push_back({.level = Level::Line, .search = nullptr, .file = each.file, .firstHit = row.firstHit, .hits = row.hits, .line = row.line, .prefix = row.prefix});
    }
    {
        const Writing writing(m_area);
        m_area->send(SCI_SETTARGETRANGE, 0, 0);
        m_area->send(SCI_REPLACETARGET, number(text.size()), pointer(text));
        m_area->send(SCI_STARTSTYLING, 0);
        m_area->send(SCI_SETSTYLINGEX, number(styles.size()), pointer(styles));
        for (std::size_t line = 0; line < rows.size(); ++line) {
            const auto level = static_cast<int>(rows[line].level);
            const bool hasMore = line + 1 < rows.size() && rows[line + 1].level > rows[line].level;
            m_area->send(SCI_SETFOLDLEVEL, line, (SC_FOLDLEVELBASE + level) | (hasMore ? SC_FOLDLEVELHEADERFLAG : 0));
        }
    }
    m_rows.insert(m_rows.begin(), std::make_move_iterator(rows.begin()), std::make_move_iterator(rows.end()));
    m_hitRow = -1;
    m_area->send(SCI_GOTOPOS, 0);
    emit changed();
}

ResultList::Result ResultList::resultAt(int line, int hit) const
{
    const Row &row = m_rows[static_cast<std::size_t>(line)];
    Result result{row.file, row.firstHit + hit, row.line, {}};
    const int at = row.file->shownAt[static_cast<std::size_t>(result.hit)];
    if (at < 0)
        return result;
    // As its color shows: what is cut off isn't there.
    const Position start = startOf(line) + at;
    const Range place = row.file->place(result.hit);
    Position end = start;
    while (end < startOf(line + 1) && m_area->send(SCI_GETSTYLEINDEXAT, number(end)) == result_style::match)
        ++end;
    if (place.start < place.end)
        result.text = textOf(line).mid(at, std::min(end - start, place.end - place.start));
    return result;
}

void ResultList::goTo(int line, int hit)
{
    m_hitRow = line;
    m_hitInRow = hit;
    m_area->send(SCI_ENSUREVISIBLE, number(line));
    m_area->send(SCI_GOTOLINE, number(line));
}

std::optional<ResultList::Result> ResultList::next(bool isBackward)
{
    if (!newestHasResults())
        return std::nullopt;
    const int size = endOf(0);
    const int caret = caretLine();
    int line = caret < size ? caret : 0;
    int hit = 0;
    if (line == m_hitRow) {
        hit = m_hitInRow + (isBackward ? -1 : 1);
        if (hit >= 0 && hit < m_rows[static_cast<std::size_t>(line)].hits) {
            goTo(line, hit);
            return resultAt(line, hit);
        }
    }
    do
        line = (line + (isBackward ? size - 1 : 1)) % size;
    while (m_rows[static_cast<std::size_t>(line)].level != Level::Line);
    hit = isBackward ? m_rows[static_cast<std::size_t>(line)].hits - 1 : 0;
    goTo(line, hit);
    return resultAt(line, hit);
}

void ResultList::choose(Position place)
{
    const int line = lineOf(place);
    if (line >= static_cast<int>(m_rows.size()))
        return;
    m_area->send(SCI_SETEMPTYSELECTION, number(place));
    const Row &row = m_rows[static_cast<std::size_t>(line)];
    if (row.level != Level::Line) {
        m_area->send(SCI_TOGGLEFOLD, number(line));
        return;
    }
    // Of several matches in the line the one at the place, or else the last before it.
    int hit = 0;
    for (int each = 1; each < row.hits; ++each) {
        const int at = row.file->shownAt[static_cast<std::size_t>(row.firstHit + each)];
        if (at >= 0 && startOf(line) + at <= place)
            hit = each;
    }
    m_hitRow = line;
    m_hitInRow = hit;
    emit chosen(resultAt(line, hit));
}

FoundResults ResultList::searchedAgain(const SearchOptions &options, const ResultManner &manner) const
{
    FoundResults results;
    results.text = options.text;
    results.manner = mannerOf(options);
    if (m_rows.empty())
        return results;
    int top = std::min(caretLine(), static_cast<int>(m_rows.size()) - 1);
    while (m_rows[static_cast<std::size_t>(top)].level != Level::Search)
        --top;
    const int bottom = endOf(top);
    const text_search::Query query = text_search::queryFor(options);
    for (int header = top + 1; header < bottom; header = endOf(header)) {
        ++results.searched;
        const std::shared_ptr<FoundFile> &from = m_rows[static_cast<std::size_t>(header)].file;
        // The lines themselves, under each other, are the text that is searched.
        QByteArray text;
        std::vector<Position> starts;
        std::vector<int> lines;
        QByteArray last;
        for (int line = header + 1; line < endOf(header); ++line) {
            const QByteArray shown = textOf(line).mid(m_rows[static_cast<std::size_t>(line)].prefix);
            // A line with two matches can stand there twice.
            if (!lines.empty() && m_rows[static_cast<std::size_t>(lines.back())].line == m_rows[static_cast<std::size_t>(line)].line && shown == last)
                continue;
            starts.push_back(text.size());
            lines.push_back(line);
            text += shown + '\n';
            last = shown;
        }
        FoundText found;
        std::size_t index = 0;
        std::vector<Range> ofLine;
        const auto endRow = [&] {
            if (!ofLine.empty())
                addRow(found, manner, m_rows[static_cast<std::size_t>(lines[index])].line, textOf(lines[index]).mid(m_rows[static_cast<std::size_t>(lines[index])].prefix), ofLine);
            ofLine.clear();
        };
        TextInMemory searched(text, wordCharactersOf(m_area));
        searched.findAll(query, {{0, text.size()}}, [&](const Range &match) {
            if (manner.hasOneHitPerRow || (index + 1 < starts.size() && match.start >= starts[index + 1]))
                endRow();
            while (index + 1 < starts.size() && match.start >= starts[index + 1])
                ++index;
            const Row &row = m_rows[static_cast<std::size_t>(lines[index])];
            const Position inLine = match.start - starts[index];
            ofLine.push_back({inLine, inLine + match.end - match.start});
            // As far from the match of that row in the text as it is in the list.
            const Position place = std::max<Position>(from->place(row.firstHit).start + inLine + row.prefix - from->shownAt[static_cast<std::size_t>(row.firstHit)], 0);
            found.places.push_back(place);
            found.places.push_back(place + match.end - match.start);
            return true;
        });
        endRow();
        if (found.rows.empty())
            continue;
        auto file = std::make_shared<FoundFile>(from->name(), from->path());
        if (from->document() != nullptr)
            file->follow(from->document(), from->isSure());
        file->setPlaces(found.places);
        file->shownAt = found.shownAt;
        results.files.push_back({std::move(file), std::move(found)});
    }
    return results;
}

void ResultList::foldAll(bool isFolded)
{
    m_area->send(SCI_FOLDALL, isFolded ? SC_FOLDACTION_CONTRACT_EVERY_LEVEL | SC_FOLDACTION_CONTRACT : SC_FOLDACTION_EXPAND);
}

void ResultList::copy()
{
    if (text_search::hasSelection(m_area))
        m_area->send(SCI_COPY);
}

void ResultList::selectAll()
{
    m_area->send(SCI_SELECTALL);
}

ResultList::Block ResultList::selectedRows() const
{
    const Range selected = text_search::selection(m_area);
    Block block{lineOf(selected.start), lineOf(selected.end)};
    if (block.last > block.first && startOf(block.last) == selected.end)
        --block.last;  // nothing of this line is selected
    block.last = std::min(block.last, static_cast<int>(m_rows.size()) - 1);
    for (int line = block.first; line <= block.last; ++line)
        block.last = std::max(block.last, endOf(line) - 1);
    return block;
}

QString ResultList::selectedLines() const
{
    QStringList lines;
    const Block block = selectedRows();
    for (int line = block.first; line <= block.last; ++line) {
        if (const Row &row = m_rows[static_cast<std::size_t>(line)]; row.level == Level::Line)
            lines += QString::fromUtf8(textOf(line).mid(row.prefix));
    }
    return lines.join(u'\n');
}

QStringList ResultList::selectedPaths() const
{
    QStringList paths;
    const Block block = selectedRows();
    const FoundFile *last = nullptr;
    for (int line = block.first; line <= block.last; ++line) {
        const FoundFile *file = m_rows[static_cast<std::size_t>(line)].file.get();
        if (file != nullptr && file != last && !file->path().isEmpty() && !paths.contains(file->path()))
            paths += file->path();
        last = file;
    }
    return paths;
}

void ResultList::showHeader(int line)
{
    const Row &row = m_rows[static_cast<std::size_t>(line)];
    int hits = 0;
    int files = 0;
    for (int each = line + 1; each < endOf(line); ++each) {
        hits += m_rows[static_cast<std::size_t>(each)].hits;
        files += m_rows[static_cast<std::size_t>(each)].level == Level::File ? 1 : 0;
    }
    const bool isSearch = row.level == Level::Search;
    const QByteArray header = (isSearch ? headerOf(*row.search, hits, files) : headerOf(*row.file, hits)).toUtf8();
    m_area->send(SCI_SETTARGETRANGE, number(startOf(line)), startOf(line + 1) - 1);
    m_area->send(SCI_REPLACETARGET, number(header.size()), pointer(header));
    styleLine(line, isSearch ? result_style::search : result_style::file);
}

void ResultList::remove(Block block)
{
    const auto levelOf = [this](int line) { return m_rows[static_cast<std::size_t>(line)].level; };
    const auto size = static_cast<int>(m_rows.size());
    // A file or a search that has nothing left goes too.
    while (block.first > 0 && levelOf(block.first - 1) < levelOf(block.first) && (block.last + 1 == size || levelOf(block.last + 1) <= levelOf(block.first - 1)))
        --block.first;
    const Writing writing(m_area);
    m_area->send(SCI_DELETERANGE, number(startOf(block.first)), startOf(block.last + 1) - startOf(block.first));
    m_rows.erase(m_rows.begin() + block.first, m_rows.begin() + block.last + 1);
    m_hitRow = -1;
    // The numbers of the file and the search around it.
    Level wanted = Level::Line;
    for (int line = block.first - 1; line >= 0 && wanted > Level::Search; --line) {
        if (levelOf(line) >= wanted)
            continue;
        wanted = levelOf(line);
        if (endOf(line) >= block.first)
            showHeader(line);
    }
    m_area->send(SCI_GOTOPOS, number(startOf(block.first)));
    emit changed();
}

void ResultList::removeSelected()
{
    const Block block = selectedRows();
    if (block.first <= block.last)
        remove(block);
}

void ResultList::clear()
{
    const Writing writing(m_area);
    m_area->send(SCI_CLEARALL);
    m_area->send(SCI_SETSCROLLWIDTH, 1);
    m_rows.clear();
    m_hitRow = -1;
    emit changed();
}

bool ResultList::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::ShortcutOverride:
        if (watched == m_area && isEditingKey(*static_cast<QKeyEvent *>(event))) {
            event->accept();
            return true;
        }
        return false;
    case QEvent::KeyPress: {
        const auto &key = *static_cast<QKeyEvent *>(event);
        if (watched != m_area || !(isEnter(key) || isEditingKey(key)))
            return false;
        if (isEnter(key))
            choose(m_area->send(SCI_GETCURRENTPOS));
        else if (key.matches(QKeySequence::Copy))
            copy();
        else if (key.matches(QKeySequence::SelectAll))
            selectAll();
        else if (key.matches(QKeySequence::Delete))
            removeSelected();
        return true;
    }
    case QEvent::ContextMenu: {
        const auto &asked = *static_cast<QContextMenuEvent *>(event);
        if (asked.reason() == QContextMenuEvent::Mouse && watched == m_area->viewport()) {
            // The menu is about the line under the mouse, unless that is selected.
            const Position place = m_area->send(SCI_POSITIONFROMPOINT, number(asked.pos().x()), asked.pos().y());
            const Range selected = text_search::selection(m_area);
            if (place < selected.start || place > selected.end)
                m_area->send(SCI_GOTOPOS, number(place));
        }
        emit menuAsked(asked.globalPos());
        return true;
    }
    default:
        return false;
    }
}

} // namespace chrono_text
