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

#include "compare/compare_commands.h"

#include "compare/compare_run.h"
#include "compare/compare_view.h"
#include "compare/comparisons.h"
#include "compare/old_text.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "sounds.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QScopedValueRollback>

#include <algorithm>
#include <limits>

// --- Version ------------------------------------------------------------
// compare_commands.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;
using Kind = Comparison::Kind;

std::ptrdiff_t ask(const ScintillaEditBase *area, unsigned int message, std::ptrdiff_t value = 0)
{
    return static_cast<std::ptrdiff_t>(area->send(message, static_cast<uptr_t>(value)));
}

LineRange allLines(const Document *document)
{
    return {0, ask(document->textArea(), SCI_GETLINECOUNT)};
}

// The lines of the selection, whole; none without one.
std::optional<LineRange> selectedLines(const ScintillaEditBase *area)
{
    const std::ptrdiff_t start = ask(area, SCI_GETSELECTIONSTART);
    const std::ptrdiff_t end = ask(area, SCI_GETSELECTIONEND);
    if (start == end)
        return std::nullopt;
    const std::ptrdiff_t first = ask(area, SCI_LINEFROMPOSITION, start);
    std::ptrdiff_t last = ask(area, SCI_LINEFROMPOSITION, end);
    // Up to the start of a line: nothing of that line is selected.
    if (last > first && ask(area, SCI_POSITIONFROMLINE, last) == end)
        --last;
    return LineRange{first, last - first + 1};
}

// The same of a text that is in no text area; the lines end where that text does.
QByteArray textOf(const QByteArray &text, LineRange &lines)
{
    std::vector<qsizetype> starts{0};
    std::vector<qsizetype> ends;
    for (qsizetype at = 0; at < text.size(); ++at) {
        const bool isReturn = text[at] == '\r';
        if (!isReturn && text[at] != '\n')
            continue;
        ends.push_back(at);
        if (isReturn && at + 1 < text.size() && text[at + 1] == '\n')
            ++at;
        starts.push_back(at + 1);
    }
    ends.push_back(text.size());
    const auto count = static_cast<std::ptrdiff_t>(starts.size());
    lines.first = std::min(lines.first, count - 1);
    lines.count = std::min(lines.count, count - lines.first);
    if (lines.count == 0)
        return {};
    const qsizetype start = starts[static_cast<std::size_t>(lines.first)];
    return text.sliced(start, ends[static_cast<std::size_t>(lines.first + lines.count - 1)] - start);
}

QByteArray textOf(const Document *document, const LineRange &lines)
{
    const ScintillaEditBase *area = document->textArea();
    const std::ptrdiff_t start = ask(area, SCI_POSITIONFROMLINE, lines.first);
    // The last line without its end: behind that a text would have one more, empty line.
    const std::ptrdiff_t end = lines.count == 0 ? start : ask(area, SCI_GETLINEENDPOSITION, lines.first + lines.count - 1);
    const auto *bytes = reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<uptr_t>(start), end - start));
    return {bytes, static_cast<qsizetype>(end - start)};
}

} // namespace

CompareCommands::CompareCommands(const Parts &parts, const std::map<Command, QAction *> &actions)
    : QObject(parts.window)
    , m_parts(parts)
    , m_actions(actions)
    , m_settings(keptCompareSettings(parts.settings))
    , m_ticks(keptCompareTicks(parts.settings))
    , m_comparisons(new Comparisons(parts.tabs, parts.files, parts.styler, this))
{
    for (const Command command : {Command::CompareIgnoreSpaces, Command::CompareIgnoreEmptyLines, Command::CompareIgnoreCase, Command::CompareDetectMoves, Command::CompareNavigationBar})
        m_actions.at(command)->setCheckable(true);
    connect(m_comparisons, &Comparisons::changed, this, &CompareCommands::showUsable);
    connect(m_comparisons, &Comparisons::inViewChanged, this, &CompareCommands::changed);
    connect(m_parts.tabs, &DocumentTabs::currentChanged, this, &CompareCommands::showUsable);
    connect(m_parts.tabs, &DocumentTabs::arrangementChanged, this, &CompareCommands::showUsable);
    showUsable();
}

void CompareCommands::showUsable()
{
    const bool isInView = m_comparisons->inView() != nullptr;
    for (const Command command : {Command::CompareClear, Command::ComparePrevious, Command::CompareNext, Command::CompareFirst, Command::CompareLast})
        m_actions.at(command)->setEnabled(isInView);
    m_actions.at(Command::CompareClearAll)->setEnabled(!m_comparisons->all().empty());
    m_actions.at(Command::CompareSelections)->setEnabled(partner() != nullptr);
    m_actions.at(Command::CompareIgnoreSpaces)->setChecked(m_ticks.ticks.ignoresSpaces);
    m_actions.at(Command::CompareIgnoreEmptyLines)->setChecked(m_ticks.ticks.ignoresEmptyLines);
    m_actions.at(Command::CompareIgnoreCase)->setChecked(m_ticks.ticks.ignoresCase);
    m_actions.at(Command::CompareDetectMoves)->setChecked(m_ticks.ticks.detectsMoves);
    m_actions.at(Command::CompareNavigationBar)->setChecked(m_ticks.showsBar);
    emit changed();
}

void CompareCommands::setSettings(const CompareSettings &settings)
{
    if (m_settings == settings)
        return;
    m_settings = settings;
    emit settingsChanged();
    showUsable();
}

bool CompareCommands::setTicks(const CompareMenuTicks &ticks)
{
    if (m_isRunning) {
        showUsable();
        return false;
    }
    const CompareMenuTicks before = m_ticks;
    m_ticks = ticks;
    if (!(before.ticks == ticks.ticks)) {
        // All of them first: when the user cancels, nothing is changed yet.
        const QScopedValueRollback running(m_isRunning, true);
        struct Result {
            QPointer<Comparison> comparison;
            ComparedLines lines;
        };
        std::vector<Result> results;
        const std::vector<Comparison *> all = m_comparisons->all();
        for (Comparison *comparison : all) {
            const Pair pair{comparison->document(0), comparison->document(1)};
            const std::array<LineRange, 2> ranges = comparison->ranges();
            const std::optional<ComparedLines> lines = compared({textOf(pair[0], ranges[0]), textOf(pair[1], ranges[1])}, {pair[0]->displayName(), pair[1]->displayName()});
            if (!lines) {
                m_ticks = before;
                showUsable();
                return false;
            }
            results.push_back({comparison, *lines});
        }
        for (const Result &result : results) {
            if (result.comparison != nullptr)
                result.comparison->take(result.lines, result.comparison->ranges());
        }
    }
    if (m_parts.settings != nullptr)
        keepCompareTicks(*m_parts.settings, m_ticks);
    showUsable();
    emit ticksChanged();
    return true;
}

std::optional<ComparedLines> CompareCommands::compared(const std::array<QByteArray, 2> &texts, const std::array<QString, 2> &names) const
{
    return runCompare(texts, m_ticks.ticks, names, m_parts.window);
}

void CompareCommands::tell(const QString &text) const
{
    static_cast<void>(m_parts.files->askQuestion({.kind = Question::Kind::Information, .title = tr("Compare"), .text = text, .answers = {Answer::Ok}, .defaultAnswer = Answer::Ok}));
}

// Where the old text goes: the area that stands left or above, or the other one.
int CompareCommands::oldArea() const
{
    constexpr int turnedRound = 2;  // from here on the second area comes first
    const int before = m_parts.tabs->turn() >= turnedRound ? 1 : 0;
    return m_settings.showsOldLast ? 1 - before : before;
}

Document *CompareCommands::partner() const
{
    Document *current = m_parts.tabs->current();
    if (current == nullptr)
        return nullptr;
    if (m_comparisons->first() != nullptr)
        return m_comparisons->first();
    if (const Comparison *comparison = m_comparisons->of(current); comparison != nullptr)
        return comparison->document(1 - comparison->sideOf(current));
    const int other = 1 - m_parts.tabs->areaInUse();
    Document *across = m_parts.tabs->isSplit() ? m_parts.tabs->currentIn(other) : nullptr;
    if (across != nullptr && m_comparisons->of(across) == nullptr)
        return across;
    // Beside it in its row; the old text of another comparison is no file of the user.
    std::vector<Document *> row = m_parts.tabs->documentsHere();
    std::erase_if(row, [](const Document *document) { return document->isTemporary(); });
    const auto place = std::find(row.begin(), row.end(), current);
    if (place != row.end() && row.size() > 1) {
        const bool hasBefore = place != row.begin();
        const bool hasNext = place + 1 != row.end();
        const bool takesNext = hasNext && (m_settings.takesNextTab || !hasBefore);
        return takesNext ? *(place + 1) : *(place - 1);
    }
    // It is alone in its area.
    if (across != nullptr) {
        for (Document *document : m_parts.tabs->documentsIn(other)) {
            if (document != current && !document->isTemporary())
                return document;
        }
    }
    return nullptr;
}

std::optional<CompareCommands::Pair> CompareCommands::pair()
{
    Document *current = m_parts.tabs->current();
    Document *other = partner();
    if (current == nullptr || other == nullptr) {
        tell(tr("Only one file opened - nothing to compare."));
        return std::nullopt;
    }
    if (current == other) {
        tell(tr("File \"%1\" can't be compared with itself.").arg(current->displayName()));
        return std::nullopt;
    }
    // The first one is the old one, unless the user wants that turned round; without a first one the active one is always the new one.
    return m_settings.firstIsNew && m_comparisons->first() != nullptr ? Pair{current, other} : Pair{other, current};
}

bool CompareCommands::mayCompare(const Pair &pair, bool warns)
{
    for (const Document *document : pair) {
        if (document->isForLargeText()) {
            tell(tr("File \"%1\" is too large to be compared.").arg(document->displayName()));
            return false;
        }
    }
    if (!warns || !m_settings.warnsAboutEncodings || pair[0]->encoding() == pair[1]->encoding())
        return true;
    return m_parts.files->askQuestion({.kind = Question::Kind::Information,
                                       .title = tr("Compare"),
                                       .text = tr("The files have different encodings: %1 and %2. Only the texts are compared.").arg(pair[0]->encoding(), pair[1]->encoding()),
                                       .answers = {Answer::Compare, Answer::Cancel},
                                       .defaultAnswer = Answer::Compare})
           == Answer::Compare;
}

void CompareCommands::tellSame(Kind kind, const std::array<QString, 2> &names, const Pair &pair, bool isOfSelections)
{
    const bool ignores = m_ticks.ticks.ignoresSpaces || m_ticks.ticks.ignoresEmptyLines || m_ticks.ticks.ignoresCase;
    if (kind == Kind::LastSave && !ignores && !isOfSelections) {
        tell(tr("File \"%1\" has not been modified since last Save.").arg(names[1]));
        return;
    }
    if ((kind == Kind::Git || kind == Kind::Svn) && !ignores && !isOfSelections) {
        tell(tr("File \"%1\" has no changes against %2.").arg(names[1], kind == Kind::Git ? QStringLiteral("Git") : QStringLiteral("SVN")));
        return;
    }
    QString text;
    if (isOfSelections)
        text = ignores ? tr("The selected lines of \"%1\" and \"%2\" match, apart from what is ignored.") : tr("The selected lines of \"%1\" and \"%2\" match.");
    else
        text = ignores ? tr("Files \"%1\" and \"%2\" match, apart from what is ignored.") : tr("Files \"%1\" and \"%2\" match.");
    text = text.arg(names[0], names[1]);
    if (kind != Kind::Files || isOfSelections) {
        tell(text);
        return;
    }
    const Answer answer = m_parts.files->askQuestion({.kind = Question::Kind::Question, .title = tr("Compare"), .text = text + QStringLiteral("\n\n") + tr("Close compared files?"),
                                                      .answers = {Answer::Yes, Answer::No}, .defaultAnswer = Answer::No});
    if (answer != Answer::Yes)
        return;
    const std::array<QPointer<Document>, 2> documents{pair[0], pair[1]};
    for (const QPointer<Document> &document : documents) {
        if (document != nullptr && !m_parts.files->close(document))
            return;
    }
}

// A file with a tab in both areas has a selection in each: the user means the one that can be seen beside the active tab.
const ScintillaEditBase *CompareCommands::shownArea(const Document *document) const
{
    const int other = 1 - m_parts.tabs->areaInUse();
    const bool isBeside = m_parts.tabs->isSplit() && document != m_parts.tabs->current() && m_parts.tabs->currentIn(other) == document;
    return isBeside ? m_parts.tabs->textAreaOf(document, other) : document->textArea();
}

void CompareCommands::compareFiles(bool isOfSelections)
{
    Comparison *known = m_comparisons->first() == nullptr ? m_comparisons->of(m_parts.tabs->current()) : nullptr;
    if (known != nullptr && !isOfSelections) {
        compareAgain(known);
        return;
    }
    std::optional<Pair> pair = this->pair();
    if (!pair)
        return;
    if (known != nullptr)
        pair = Pair{known->document(0), known->document(1)};
    std::array<LineRange, 2> ranges{allLines((*pair)[0]), allLines((*pair)[1])};
    if (isOfSelections) {
        for (const std::size_t side : {std::size_t(0), std::size_t(1)}) {
            const std::optional<LineRange> selected = selectedLines(known != nullptr ? known->area(static_cast<int>(side)) : shownArea((*pair)[side]));
            if (!selected) {
                tell(tr("File \"%1\" has no selected lines.").arg((*pair)[side]->displayName()));
                return;
            }
            ranges[side] = *selected;
        }
    }
    if (!mayCompare(*pair, known == nullptr))
        return;
    const QPointer<Document> one = (*pair)[0];
    const QPointer<Document> other = (*pair)[1];
    const std::optional<ComparedLines> lines = compared({textOf(one, ranges[0]), textOf(other, ranges[1])}, {one->displayName(), other->displayName()});
    if (!lines || one == nullptr || other == nullptr)
        return;
    m_comparisons->setFirst(nullptr);
    if (isSame(*lines)) {
        const QPointer<Comparison> before = known;
        if (before != nullptr)
            before->take(*lines, ranges);  // as when comparing again: no mark of before is left behind the message
        tellSame(Kind::Files, {one->displayName(), other->displayName()}, *pair, isOfSelections);
        if (before != nullptr)
            m_comparisons->end(before);
        return;
    }
    Comparison *comparison = known;
    if (comparison == nullptr)
        comparison = m_comparisons->start(Kind::Files, *pair, oldArea());
    comparison->take(*lines, ranges);
    m_comparisons->show(comparison);
    goTo(0);
}

void CompareCommands::compareOld(Kind kind)
{
    Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return;
    // From an old text: of the file it belongs to.
    if (document->isTemporary()) {
        if (const Comparison *own = m_comparisons->of(document); own != nullptr)
            document = own->document(1 - own->sideOf(document));
    }
    if (!mayCompare({document, document}, false))
        return;
    const std::variant<old_text::Text, old_text::Missing> found = old_text::of(*document, kind);
    if (const auto *missing = std::get_if<old_text::Missing>(&found); missing != nullptr) {
        tell(missing->message);
        return;
    }
    const auto &text = std::get<old_text::Text>(found);
    const std::optional<LineRange> selected = kind == Kind::Clipboard ? selectedLines(document->textArea()) : std::nullopt;
    const LineRange range = selected.value_or(allLines(document));
    QByteArray old = text.bytes;
    // Selected lines were copied with the end of the last one: that is no line more.
    if (selected && old.endsWith('\n'))
        old.chop(old.endsWith("\r\n") ? 2 : 1);
    const QString name = old_text::tabName(*document, kind);
    const QPointer<Document> own = document;
    const std::optional<ComparedLines> lines = compared({old, textOf(document, range)}, {name, document->displayName()});
    if (!lines || own == nullptr)
        return;
    if (isSame(*lines)) {
        // What was compared with the same before has no differences left to show.
        if (Comparison *before = m_comparisons->of(document); before != nullptr && before->kind() == kind)
            m_comparisons->end(before);
        tellSame(kind, {name, own->displayName()}, {nullptr, own}, selected.has_value());
        return;
    }
    Document *temporary = m_parts.tabs->createDocument();
    temporary->setTextFromFile(old);
    temporary->setEncoding(text.encoding);
    temporary->setLanguage(document->language());
    temporary->setTemporary(name);
    const int area = oldArea();
    m_parts.tabs->append(temporary, m_parts.tabs->isSplit() ? area : 0);
    m_parts.tabs->setCurrent(document);
    Comparison *comparison = m_comparisons->start(kind, {temporary, document}, area);
    comparison->take(*lines, {allLines(temporary), range});
    goTo(0);
}

void CompareCommands::compareAgain(Comparison *comparison)
{
    const QPointer<Comparison> known = comparison;
    const Kind kind = comparison->kind();
    const Pair pair{comparison->document(0), comparison->document(1)};
    // What the file is compared with can be another text by now; that of the clipboard stays.
    std::optional<old_text::Text> newer;
    if (kind != Kind::Files && kind != Kind::Clipboard && pair[0]->isTemporary()) {
        const std::variant<old_text::Text, old_text::Missing> found = old_text::of(*pair[1], kind);
        if (const auto *missing = std::get_if<old_text::Missing>(&found); missing != nullptr) {
            tell(missing->message);
            return;
        }
        if (const auto &text = std::get<old_text::Text>(found); text.bytes != textOf(pair[0], allLines(pair[0])))
            newer = text;
    }
    std::array<LineRange, 2> ranges = comparison->ranges();
    const bool isOfSelections = comparison->isPart();
    if (newer && ranges[0].count == allLines(pair[0]).count)
        ranges[0] = {0, std::numeric_limits<std::ptrdiff_t>::max()};
    const QByteArray old = newer ? textOf(newer->bytes, ranges[0]) : textOf(pair[0], ranges[0]);
    const std::optional<ComparedLines> lines = compared({old, textOf(pair[1], ranges[1])}, {pair[0]->displayName(), pair[1]->displayName()});
    if (!lines || known == nullptr)
        return;  // the user canceled: also the old text is as it was
    if (newer) {
        pair[0]->setTextFromFile(newer->bytes);
        pair[0]->setEncoding(newer->encoding);
    }
    comparison->setBehind(false);
    if (isSame(*lines)) {
        comparison->take(*lines, ranges);  // no mark is left behind the message
        tellSame(kind, {pair[0]->displayName(), pair[1]->displayName()}, pair, isOfSelections);
        if (known != nullptr)
            m_comparisons->end(known);
        return;
    }
    comparison->take(*lines, ranges);
    m_comparisons->show(comparison);
    if (m_settings.goesToFirstAgain)
        goTo(0);
}

int CompareCommands::number() const
{
    const CompareView *view = m_comparisons->view();
    if (view == nullptr)
        return 0;
    const Comparison *comparison = view->comparison();
    const int side = comparison->area(1) == m_parts.tabs->textArea(DocumentTabs::Which::InUse) ? 1 : 0;
    return view->differenceAt(side) + 1;
}

void CompareCommands::goTo(int difference)
{
    if (CompareView *view = m_comparisons->view(); view != nullptr)
        view->goTo(difference);
    emit changed();
}

void CompareCommands::goOn(int step)
{
    const CompareView *view = m_comparisons->view();
    if (view == nullptr)
        return;
    const auto count = static_cast<int>(view->comparison()->differences().size());
    const int side = view->comparison()->area(1) == m_parts.tabs->textArea(DocumentTabs::Which::InUse) ? 1 : 0;
    bool isInside = false;
    const int here = view->differenceAt(side, &isInside);
    int next = step > 0 || isInside ? here + step : here;  // between two of them the one above is the previous one
    if (m_settings.wrapsAround && count > 0)
        next = (next + count) % count;
    if (next < 0 || next >= count) {
        sounds::beep();
        return;
    }
    goTo(next);
}

bool CompareCommands::run(Command command)
{
    const auto toggle = [this](bool CompareTicks::*tick) {
        CompareMenuTicks ticks = m_ticks;
        ticks.ticks.*tick = !(ticks.ticks.*tick);
        setTicks(ticks);
        return true;
    };
    switch (command) {
    case Command::CompareSetFirst:
        m_comparisons->setFirst(m_parts.tabs->current());
        showUsable();
        return true;
    case Command::CompareFiles:
    case Command::CompareSelections:
    case Command::CompareLastSave:
    case Command::CompareClipboard:
    case Command::CompareSvn:
    case Command::CompareGit: {
        if (m_isRunning)
            return true;
        const QScopedValueRollback running(m_isRunning, true);
        if (command == Command::CompareFiles || command == Command::CompareSelections)
            compareFiles(command == Command::CompareSelections);
        else
            compareOld(command == Command::CompareLastSave ? Kind::LastSave : command == Command::CompareClipboard ? Kind::Clipboard : command == Command::CompareGit ? Kind::Git : Kind::Svn);
        return true;
    }
    case Command::CompareClear:
        if (Comparison *comparison = m_comparisons->inView(); comparison != nullptr)
            m_comparisons->end(comparison);
        return true;
    case Command::CompareClearAll:
        m_comparisons->endAll();
        return true;
    case Command::CompareIgnoreSpaces:
        return toggle(&CompareTicks::ignoresSpaces);
    case Command::CompareIgnoreEmptyLines:
        return toggle(&CompareTicks::ignoresEmptyLines);
    case Command::CompareIgnoreCase:
        return toggle(&CompareTicks::ignoresCase);
    case Command::CompareDetectMoves:
        return toggle(&CompareTicks::detectsMoves);
    case Command::CompareNavigationBar: {
        CompareMenuTicks ticks = m_ticks;
        ticks.showsBar = !ticks.showsBar;
        setTicks(ticks);
        return true;
    }
    case Command::ComparePrevious:
        goOn(-1);
        return true;
    case Command::CompareNext:
        goOn(1);
        return true;
    case Command::CompareFirst:
        goTo(0);
        return true;
    case Command::CompareLast:
        if (const Comparison *comparison = m_comparisons->inView(); comparison != nullptr)
            goTo(static_cast<int>(comparison->differences().size()) - 1);
        return true;
    default:
        return false;
    }
}

} // namespace chrono_text
