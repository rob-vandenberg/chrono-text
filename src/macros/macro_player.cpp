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
#include "text_places.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QCoreApplication>
#include <QInputMethodEvent>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// macro_player.cpp 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Initial release

namespace chrono_text {

MacroPlayer::MacroPlayer(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
}

void MacroPlayer::play(const MacroSteps &steps)
{
    if (m_isPlaying)
        return;
    m_isPlaying = true;
    // Undo inside a step that is still open would take back what came before the macro.
    m_isOneStep = std::none_of(steps.cbegin(), steps.cend(), [](const MacroStep &step) {
        return step.command == QLatin1String("Edit/Undo") || step.command == QLatin1String("Edit/Redo");
    });
    emit started();
    for (const MacroStep &step : MacroSteps(steps)) {
        openUndoStep();
        playOne(step);
    }
    closeUndoSteps();
    m_isPlaying = false;
    emit ended();
}

void MacroPlayer::playOne(const MacroStep &step)
{
    const Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return;
    ScintillaEditBase *textArea = document->textArea();
    if (!step.command.isEmpty()) {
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
}

void MacroPlayer::openUndoStep()
{
    Document *document = m_parts.tabs->current();
    if (!m_isOneStep || document == nullptr || std::find(m_opened.cbegin(), m_opened.cend(), document) != m_opened.cend())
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
