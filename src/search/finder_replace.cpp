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

#include "search/finder.h"

#include "search/regular_expression.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "search/match_counter.h"
#include "search/text_replace.h"
#include "search/wait_cursor.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// finder_replace.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Replacements of a macro are recorded and played
// v0.2.74: Replace in Files
// v0.2.69: Select and Find, and Find (Volatile)
// v0.1.57: Replacing without a question or without going on; backward with a regular expression
// v0.1.52: Whether a text may change comes from its document
// v0.1.50: Regular expressions
// v0.1.49: Initial release

namespace chrono_text {

// The part of the Finder that replaces.

namespace {

using text_search::Position;
using text_search::Range;

bool mayChange(const Document *document)
{
    return document != nullptr && document->mayChange();
}

} // namespace

void Finder::showMayReplace()
{
    if (isOpen())
        m_window->setMayReplace(mayChange(m_tabs->current()));
}

bool Finder::startReplacing()
{
    m_counter->stop();
    clearResult();
    if (m_options.text.isEmpty()) {
        m_window->startTyping();
        return false;
    }
    rememberReplacement();
    return true;
}

bool Finder::refusesReplacement(const Document *document, const QByteArray &replacement)
{
    if (encodings::canHold(replacement, document->encoding()))
        return false;
    tellRefusedReplacement(document);
    return true;
}

void Finder::tellRefusedReplacement(const Document *document)
{
    showResult(ResultLine::Kind::Problem, tr("Replace: can't replace with non-ANSI text in ANSI document"),
               tr("The encoding of this document, %1, can't hold every character of \"Replace with\".").arg(document->encoding()));
}

text_replace::Outcome Finder::replaceAllIn(const Document *document, const SearchOptions &options, const text_search::Query &query,
                                           const std::vector<Range> &ranges)
{
    const auto canHold = [document](const QByteArray &text) { return encodings::canHold(text, document->encoding()); };
    if (query.expression != nullptr)
        return text_replace::replaceAllMatches(document->textArea(), *query.expression, options.replacement, ranges, canHold);
    const QByteArray replacement = text_search::replacementFor(options);
    if (!canHold(replacement))
        return {.isRefused = true};
    return text_replace::replaceAll(document->textArea(), query, replacement, ranges);
}

void Finder::replace()
{
    const Document *document = m_tabs->current();
    if (!mayChange(document)) {
        showMayReplace();
        return;
    }
    const text_search::Query query = text_search::queryFor(m_options);
    if (!startReplacing() || refusesExpression(query))
        return;
    // The new text of a regular expression is known when its match is.
    QByteArray replacement = query.expression == nullptr ? text_search::replacementFor(m_options) : QByteArray();
    if (refusesReplacement(document, replacement))
        return;
    note(SearchStep::Action::Replace);
    ScintillaEditBase *text = document->textArea();
    constexpr Position largeFile = 10'000'000;
    const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile || query.expression != nullptr);
    const Range selected = text_search::selection(text);
    const bool isBackward = m_options.searchesBackward();
    // The first click shows what will be replaced; only a selected match is replaced.
    bool isReplacing = false;
    try {
        if (query.expression != nullptr) {
            // It looks beyond the selection, as it did when it found it. An empty match is one when it was shown.
            if (selected.start < selected.end || isAtEmptyMatch(text)) {
                const std::u32string codes = m_options.replacement.toStdU32String();
                const auto found = query.expression->find(text_search::textIn(text), {selected.start, text->send(SCI_GETLENGTH)},
                                                          {.isOnlyAtStart = true, .until = {}}, &codes);
                isReplacing = found && found->range == selected;
                if (isReplacing)
                    replacement = found->replacement;
            }
        } else {
            isReplacing = selected.start < selected.end && selected.end - selected.start <= query.longestMatch()
                          && text_search::find(text, query, selected.start, selected.end) == selected;
        }
    } catch (const text_search::TakesTooLong &) {
        showResult(ResultLine::Kind::Problem, tr("Replace: This regular expression takes too long. Nothing was replaced."));
        return;
    }
    if (isReplacing && refusesReplacement(document, replacement))
        return;
    Range putIn;
    if (isReplacing) {
        text_replace::replaceOne(text, selected, replacement);
        putIn = {selected.start, selected.start + replacement.size()};
        text->send(SCI_SETEMPTYSELECTION, static_cast<Scintilla::uptr_t>(isBackward ? putIn.start : putIn.end));
        if (m_findSettings.staysAfterReplace) {
            m_replacedArea = text;
            m_replaced = isBackward ? putIn.start : putIn.end;
            text_search::select(text, {m_replaced, m_replaced});
            showResult(ResultLine::Kind::Information, tr("Replace: 1 occurrence was replaced."));
            return;
        }
    }
    bool isAround = false;
    std::optional<Range> match;
    bool isGivenUp = false;
    try {
        match = nextMatch(text, query, isBackward, !isReplacing && mayBeEmptyHere(text), m_options.wrapsAround, isAround);
    } catch (const text_search::TakesTooLong &) {
        isGivenUp = true;
    }
    // Once around, with nothing left but what was just put in.
    const bool isEmpty = match && match->start == match->end;
    if (isReplacing && isAround && match
        && (isEmpty ? match->start >= putIn.start && match->start <= putIn.end : match->start < putIn.end && match->end > putIn.start))
        match.reset();
    if (match)
        showMatch(text, *match);
    else if (isReplacing)
        text_search::select(text, {putIn.end, putIn.end});
    if (isGivenUp) {
        showResult(ResultLine::Kind::Problem,
                   isReplacing ? tr("Replace: 1 occurrence was replaced. The search for the next one takes too long and was stopped.")
                               : tr("Replace: This regular expression takes too long. Nothing was replaced."));
    } else if (match && isAround) {
        showResult(ResultLine::Kind::Wrapped, isBackward ? tr("Replace: Reached document beginning, started from bottom.")
                                                         : tr("Replace: Reached document end, started from top."));
    } else if (isReplacing) {
        showResult(ResultLine::Kind::Information, match ? tr("Replace: 1 occurrence was replaced. The next occurrence found.")
                                                        : tr("Replace: 1 occurrence was replaced. No more occurrences were found."));
    } else if (!match) {
        showResult(ResultLine::Kind::Problem, tr("Replace: no occurrence was found"), reasonNothingFound(m_options));
    }
}

void Finder::replaceAll()
{
    const Document *document = m_tabs->current();
    if (!mayChange(document)) {
        showMayReplace();
        return;
    }
    const text_search::Query query = text_search::queryFor(m_options);
    if (!startReplacing() || refusesExpression(query))
        return;
    note(SearchStep::Action::ReplaceAll);
    ScintillaEditBase *text = document->textArea();
    text_replace::Outcome outcome;
    try {
        constexpr Position largeFile = 1'000'000;
        const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile || query.expression != nullptr);
        outcome = replaceAllIn(document, m_options, query, chosenRanges(text));
    } catch (const text_search::TakesTooLong &) {
        showResult(ResultLine::Kind::Problem, tr("Replace All: This regular expression takes too long. Nothing was replaced."));
        return;
    }
    if (outcome.isRefused) {
        tellRefusedReplacement(document);
        return;
    }
    if (outcome.isTooLarge) {
        showResult(ResultLine::Kind::Problem, tr("Replace All: the text would become larger than 2 GB. Nothing was replaced."));
        return;
    }
    showResult(ResultLine::Kind::Information,
               outcome.replaced == 1 ? tr("Replace All: 1 occurrence was replaced")
                                     : tr("Replace All: %1 occurrences were replaced").arg(number(outcome.replaced)),
               outcome.replaced == 0 ? reasonNothingFound(m_options) : QString());
}

QString Finder::replaceInTab(const Document *document, const QString &name, const SearchOptions &options, const text_search::Query &query, qint64 &replaced)
{
    ScintillaEditBase *text = document->textArea();
    const Position length = text->send(SCI_GETLENGTH);
    if (!text_search::find(text, query, 0, length))
        return {};
    if (!mayChange(document))
        return tr("%1: it is read-only.").arg(name);
    const text_replace::Outcome outcome = replaceAllIn(document, options, query, {{0, length}});
    if (outcome.isRefused)
        return tr("%1: its encoding, %2, can't hold the new text.").arg(name, document->encoding());
    if (outcome.isTooLarge)
        return tr("%1: its text would become larger than 2 GB.").arg(name);
    replaced += outcome.replaced;
    return {};
}

void Finder::replaceInAll()
{
    const text_search::Query query = text_search::queryFor(m_options);
    if (!startReplacing() || refusesExpression(query))
        return;
    const Question question{.kind = Question::Kind::Question,
                            .title = tr("Are you sure?"),
                            .text = tr("Are you sure you want to replace all occurrences in all open documents?"),
                            .answers = {Answer::Yes, Answer::No},
                            .defaultAnswer = Answer::No};
    if (m_findSettings.asksBeforeReplacingInAll && ask(question) != Answer::Yes)
        return;
    note(SearchStep::Action::ReplaceInAll);
    const WaitCursor cursor(true);
    qint64 replaced = 0;
    QStringList skipped;
    bool isGivenUp = false;
    for (const Document *document : m_tabs->documents()) {
        // Where it took too long once, it would in the next tabs too.
        if (isGivenUp) {
            skipped += tr("%1: it was not searched any more.").arg(document->displayName());
            continue;
        }
        try {
            if (const QString problem = replaceInTab(document, document->displayName(), m_options, query, replaced); !problem.isEmpty())
                skipped += problem;
        } catch (const text_search::TakesTooLong &) {
            skipped += tr("%1: the regular expression takes too long in it.").arg(document->displayName());
            isGivenUp = true;
        }
    }
    QString reason;
    if (!skipped.isEmpty())
        reason = tr("Skipped:") + QLatin1Char('\n') + skipped.join(QLatin1Char('\n'));
    else if (replaced == 0)
        reason = reasonNothingFound(m_options);
    showResult(ResultLine::Kind::Information,
               replaced == 1 ? tr("Replace in Opened Files: 1 occurrence was replaced")
                             : tr("Replace in Opened Files: %1 occurrences were replaced").arg(number(replaced)),
               reason);
}

} // namespace chrono_text
