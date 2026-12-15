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

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "search/match_counter.h"
#include "search/text_replace.h"
#include "search/wait_cursor.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// finder_replace.cpp 0.1.49

// --- Version history ----------------------------------------------------
// v0.1.49: Initial release

namespace chrono_text {

// The part of the Finder that replaces.

namespace {

using text_search::Position;
using text_search::Range;

bool mayChange(const Document *document)
{
    return document != nullptr && !document->isReadOnlyOnDisk() && document->textArea()->send(SCI_GETREADONLY) == 0;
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

bool Finder::refusesReplacement(const Document *document)
{
    if (encodings::canHold(text_search::replacementFor(m_options), document->encoding()))
        return false;
    showResult(ResultLine::Kind::Problem, tr("Replace: can't replace with non-ANSI text in ANSI document"),
               tr("The encoding of this document, %1, can't hold every character of \"Replace with\".").arg(document->encoding()));
    return true;
}

void Finder::replace()
{
    const Document *document = m_tabs->current();
    if (!mayChange(document)) {
        showMayReplace();
        return;
    }
    if (!startReplacing() || refusesReplacement(document))
        return;
    ScintillaEditBase *text = document->textArea();
    constexpr Position largeFile = 10'000'000;
    const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile);
    const text_search::Query query = text_search::queryFor(m_options);
    const Range selected = text_search::selection(text);
    const bool isBackward = m_options.isBackward;
    // The first click shows what will be replaced; only a selected match is replaced.
    const bool isReplacing = selected.start < selected.end && selected.end - selected.start <= query.longestMatch()
                             && text_search::find(text, query, selected.start, selected.end) == selected;
    Range putIn;
    if (isReplacing) {
        const QByteArray replacement = text_search::replacementFor(m_options);
        text_replace::replaceOne(text, selected, replacement);
        putIn = {selected.start, selected.start + replacement.size()};
        text->send(SCI_SETEMPTYSELECTION, static_cast<Scintilla::uptr_t>(isBackward ? putIn.start : putIn.end));
    }
    bool isAround = false;
    std::optional<Range> match = nextMatch(text, isBackward, isAround);
    // Once around, with nothing left but what was just put in.
    if (isReplacing && isAround && match && match->start < putIn.end && match->end > putIn.start)
        match.reset();
    if (match)
        text_search::select(text, *match);
    else if (isReplacing)
        text_search::select(text, {putIn.end, putIn.end});
    if (match && isAround) {
        showResult(ResultLine::Kind::Wrapped, isBackward ? tr("Replace: Reached document beginning, started from bottom.")
                                                         : tr("Replace: Reached document end, started from top."));
    } else if (isReplacing) {
        showResult(ResultLine::Kind::Information, match ? tr("Replace: 1 occurrence was replaced. The next occurrence found.")
                                                        : tr("Replace: 1 occurrence was replaced. No more occurrences were found."));
    } else if (!match) {
        showResult(ResultLine::Kind::Problem, tr("Replace: no occurrence was found"), reasonNothingFound());
    }
}

void Finder::replaceAll()
{
    const Document *document = m_tabs->current();
    if (!mayChange(document)) {
        showMayReplace();
        return;
    }
    if (!startReplacing() || refusesReplacement(document))
        return;
    ScintillaEditBase *text = document->textArea();
    text_replace::Outcome outcome;
    {
        constexpr Position largeFile = 1'000'000;
        const WaitCursor cursor(text->send(SCI_GETLENGTH) > largeFile);
        outcome = text_replace::replaceAll(text, text_search::queryFor(m_options), text_search::replacementFor(m_options), chosenRanges(text));
    }
    if (outcome.isTooLarge) {
        showResult(ResultLine::Kind::Problem, tr("Replace All: the text would become larger than 2 GB. Nothing was replaced."));
        return;
    }
    showResult(ResultLine::Kind::Information,
               outcome.replaced == 1 ? tr("Replace All: 1 occurrence was replaced")
                                     : tr("Replace All: %1 occurrences were replaced").arg(number(outcome.replaced)),
               outcome.replaced == 0 ? reasonNothingFound() : QString());
}

void Finder::replaceInAll()
{
    if (!startReplacing())
        return;
    const Question question{.kind = Question::Kind::Question,
                            .title = tr("Are you sure?"),
                            .text = tr("Are you sure you want to replace all occurrences in all open documents?"),
                            .answers = {Answer::Yes, Answer::No},
                            .defaultAnswer = Answer::No};
    if (m_asker(m_window, question) != Answer::Yes)
        return;
    const WaitCursor cursor(true);
    const text_search::Query query = text_search::queryFor(m_options);
    const QByteArray replacement = text_search::replacementFor(m_options);
    qint64 replaced = 0;
    QStringList skipped;
    for (const Document *document : m_tabs->documents()) {
        ScintillaEditBase *text = document->textArea();
        const Position length = text->send(SCI_GETLENGTH);
        if (!text_search::find(text, query, 0, length))
            continue;
        if (!mayChange(document)) {
            skipped += tr("%1: it is read-only.").arg(document->displayName());
        } else if (!encodings::canHold(replacement, document->encoding())) {
            skipped += tr("%1: its encoding, %2, can't hold the new text.").arg(document->displayName(), document->encoding());
        } else {
            const text_replace::Outcome outcome = text_replace::replaceAll(text, query, replacement, {{0, length}});
            if (outcome.isTooLarge)
                skipped += tr("%1: its text would become larger than 2 GB.").arg(document->displayName());
            replaced += outcome.replaced;
        }
    }
    QString reason;
    if (!skipped.isEmpty())
        reason = tr("Skipped:") + QLatin1Char('\n') + skipped.join(QLatin1Char('\n'));
    else if (replaced == 0)
        reason = reasonNothingFound();
    showResult(ResultLine::Kind::Information,
               replaced == 1 ? tr("Replace in Opened Files: 1 occurrence was replaced")
                             : tr("Replace in Opened Files: %1 occurrences were replaced").arg(number(replaced)),
               reason);
}

} // namespace chrono_text
