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

#include "macro_player.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "play_guard.h"
#include "search/finder.h"
#include "text_commands.h"
#include "text_places.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QCoreApplication>
#include <QInputMethodEvent>

#include <algorithm>
#include <chrono>
#include <utility>

// --- Version ------------------------------------------------------------
// macro_player.cpp 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: Tells that it takes long
// v0.2.107: Searches, many runs, and Esc stops
// v0.2.106: Initial release

namespace chrono_text {

MacroPlayer::MacroPlayer(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
    using namespace std::chrono_literals;
    m_untilLong.setSingleShot(true);
    m_untilLong.setInterval(1s);
    connect(&m_untilLong, &QTimer::timeout, this, &MacroPlayer::takesLong);
}

void MacroPlayer::play(const MacroSteps &steps, const MacroRuns &runs)
{
    if (m_isPlaying)
        return;
    m_isPlaying = true;
    // Undo inside a step that is still open would take back what came before the macro.
    m_isOneStep = std::none_of(steps.cbegin(), steps.cend(), [](const MacroStep &step) {
        return step.command == QLatin1String("Edit/Undo") || step.command == QLatin1String("Edit/Redo");
    });
    emit started();
    m_untilLong.start();  // its signal comes in breathe(), or while a step asks something
    {
        const PlayGuard guard;
        m_sinceBreath.start();
        m_parts.finder->startRun();
        RunsUntilEnd untilEnd(place());
        for (int run = 0; runs.isUntilEnd || run < runs.times; ++run) {
            if (!playAll(steps, guard) || (runs.isUntilEnd && !untilEnd.goesOn(place())))
                break;
        }
        m_parts.finder->endRun();
    }
    m_untilLong.stop();
    closeUndoSteps();
    m_isPlaying = false;
    emit ended();
}

// False when the user stopped it, or when there is nothing to work on.
bool MacroPlayer::playAll(const MacroSteps &steps, const PlayGuard &guard)
{
    for (const MacroStep &step : steps) {
        if (m_parts.tabs->current() == nullptr)
            return false;
        openUndoStep(m_parts.tabs->current());
        if (step.search && step.search->isInMoreTabs()) {
            for (Document *document : m_parts.tabs->documents())
                openUndoStep(document);
        }
        if (!playOne(step, guard))
            return false;
        breathe();
        if (guard.isStopped())
            return false;
    }
    return true;
}

RunsUntilEnd::Place MacroPlayer::place() const
{
    const Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return {};
    ScintillaEditBase *textArea = document->textArea();
    const auto line = static_cast<uptr_t>(textArea->send(SCI_LINEFROMPOSITION, static_cast<uptr_t>(textArea->send(SCI_GETCURRENTPOS))));
    return {.document = document, .line = static_cast<std::ptrdiff_t>(line), .lines = textArea->send(SCI_GETLINECOUNT),
            .isEmptyLine = textArea->send(SCI_LINELENGTH, line) == 0};
}

// A long macro shows what it does, and hears Esc.
void MacroPlayer::breathe()
{
    constexpr int longEnough = 100;  // milliseconds
    if (m_sinceBreath.elapsed() < longEnough)
        return;
    QCoreApplication::processEvents();
    m_sinceBreath.restart();
}

bool MacroPlayer::playOne(const MacroStep &step, const PlayGuard &guard)
{
    if (step.search)
        return m_parts.finder->play(*step.search, [&guard] { return guard.isStopped(); });
    const Document *document = m_parts.tabs->current();
    ScintillaEditBase *textArea = document->textArea();
    if (const int message = text_commands::messageOf(step.command); message != 0) {
        textArea->send(static_cast<unsigned int>(message));
    } else if (!step.command.isEmpty()) {
        m_parts.setShift(step.hasShift);
        m_parts.commands->run(step.command, textArea);
        m_parts.setShift(std::nullopt);
    } else if (!step.text.isEmpty()) {
        // Not as keys: the text area asks the keyboard itself what is held, and the keys of the macro's own shortcut still are.
        QInputMethodEvent typed;
        typed.setCommitString(step.text);
        QCoreApplication::sendEvent(textArea, &typed);
    } else {
        text_places::show(textArea, step);
    }
    return true;
}

void MacroPlayer::openUndoStep(Document *document)
{
    if (!m_isOneStep || std::find(m_opened.cbegin(), m_opened.cend(), document) != m_opened.cend())
        return;
    document->textArea()->send(SCI_BEGINUNDOACTION);
    m_opened.push_back(document);
}

void MacroPlayer::closeUndoSteps()
{
    for (const QPointer<Document> &document : std::exchange(m_opened, {})) {
        // A file that was read again has forgotten its steps.
        if (document != nullptr && document->textArea()->send(SCI_GETUNDOSEQUENCE) > 0)
            document->textArea()->send(SCI_ENDUNDOACTION);
    }
}

} // namespace chrono_text
