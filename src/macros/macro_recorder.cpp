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

#include "macro_recorder.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "search/finder.h"
#include "recordable_commands.h"
#include "text_area_keys.h"
#include "text_places.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMouseEvent>

#include <utility>

// --- Version ------------------------------------------------------------
// macro_recorder.cpp 0.2.107

// --- Version history ----------------------------------------------------
// v0.2.107: Searches
// v0.2.106: Initial release

namespace chrono_text {

namespace {

// The command of the text area with this message; empty for one that has no name.
QString nameOf(int message)
{
    const QString group = QStringLiteral("Text area/");
    if (message == SCI_CANCEL)
        return group + QLatin1String(text_area_keys::cancelId);
    for (const text_area_keys::Command &command : text_area_keys::commands()) {
        if (command.message == message)
            return group + QLatin1String(command.id);
    }
    return {};
}

// What the text area types for a key that is no command: nothing with Ctrl or Alt alone.
QString typedBy(const QKeyEvent &press)
{
    const Qt::KeyboardModifiers held = press.modifiers();
    if (held.testFlag(Qt::MetaModifier) || held.testFlag(Qt::ControlModifier) != held.testFlag(Qt::AltModifier))
        return {};
    const QString text = press.text();
    return !text.isEmpty() && text.front().isPrint() ? text : QString();
}

} // namespace

MacroRecorder::MacroRecorder(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
    connect(m_parts.commands, &KeyboardCommands::used, this, &MacroRecorder::take);
    connect(m_parts.finder, &Finder::used, this, [this](const SearchStep &search) {
        if (m_isRecording && !m_isPaused) {
            settle();
            m_steps.append(MacroStep::ofSearch(search));
        }
    });
    connect(m_parts.tabs, &DocumentTabs::documentAdded, this, [this](const Document *document) {
        if (m_isRecording)
            follow(document);
    });
}

void MacroRecorder::start()
{
    m_steps.clear();
    m_before.reset();
    m_isRecording = true;
    for (const Document *document : m_parts.tabs->documents())
        follow(document);
}

MacroSteps MacroRecorder::stop()
{
    settle();
    m_isRecording = false;
    for (const Document *document : m_parts.tabs->documents())
        leave(document);
    return std::exchange(m_steps, {});
}

// The last filter is asked first: before those that do something else with a key.
void MacroRecorder::follow(const Document *document)
{
    for (ScintillaEditBase *textArea : document->textAreas()) {
        textArea->installEventFilter(this);
        textArea->viewport()->installEventFilter(this);
        textArea->send(SCI_SETCURSOR, SC_CURSORREVERSEARROW);
    }
}

void MacroRecorder::leave(const Document *document)
{
    for (ScintillaEditBase *textArea : document->textAreas()) {
        textArea->removeEventFilter(this);
        textArea->viewport()->removeEventFilter(this);
        textArea->send(SCI_SETCURSOR, static_cast<uptr_t>(SC_CURSORNORMAL));
    }
}

bool MacroRecorder::eventFilter(QObject *watched, QEvent *event)
{
    if (m_isPaused)
        return false;
    auto *textArea = qobject_cast<ScintillaEditBase *>(watched);
    if (textArea == nullptr)
        textArea = qobject_cast<ScintillaEditBase *>(watched->parent());
    const bool isText = textArea == watched;
    switch (event->type()) {
    case QEvent::KeyPress:
        if (isText) {
            const auto &press = *static_cast<QKeyEvent *>(event);
            settle();
            if (const int message = text_area_keys::commandOf(textArea, press); message != 0) {
                if (const QString name = nameOf(message); !name.isEmpty())
                    m_steps.append(MacroStep::ofCommand(name));
            } else {
                type(typedBy(press));
            }
        }
        break;
    case QEvent::InputMethod:
        if (isText) {
            settle();
            type(static_cast<QInputMethodEvent *>(event)->commitString());
        }
        break;
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        if (!isText && textArea != nullptr && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            settle();
            m_pressed = textArea;
            m_before = text_places::of(textArea);
        }
        break;
    case QEvent::MouseButtonRelease:
        // Right after the text area has done its part of it, and before anything the user does next.
        if (!isText && m_before)
            QMetaObject::invokeMethod(this, &MacroRecorder::settle, Qt::QueuedConnection);
        break;
    default:
        break;
    }
    return false;
}

// What the mouse did is known when it is released, or else once the next thing happens.
void MacroRecorder::settle()
{
    const std::optional<MacroStep> before = std::exchange(m_before, std::nullopt);
    const Document *document = m_parts.tabs->current();
    if (!before || document == nullptr || document->textArea() != m_pressed)
        return;
    const MacroStep now = text_places::of(m_pressed);
    if (now == *before)
        return;
    if (!m_steps.isEmpty() && !m_steps.constLast().carets.isEmpty())
        m_steps.removeLast();  // the next click says it all
    m_steps.append(now);
}

void MacroRecorder::type(const QString &text)
{
    if (text.isEmpty())
        return;
    const bool goesOn = !m_steps.isEmpty() && !m_steps.constLast().text.isEmpty();
    goesOn ? static_cast<void>(m_steps.last().text.append(text)) : m_steps.append(MacroStep::ofText(text));
}

void MacroRecorder::take(const QString &command)
{
    if (!m_isRecording || m_isPaused || !isRecorded(command))
        return;
    m_steps.append(MacroStep::ofCommand(command, m_parts.hasShift(command)));
}

void MacroRecorder::add(const MacroSteps &steps)
{
    settle();
    m_steps += steps;
}

} // namespace chrono_text
