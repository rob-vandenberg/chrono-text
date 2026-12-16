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

#include "completion/pair_closer.h"

#include "completion/word_finder.h"
#include "documents/tags.h"
#include "edit_commands/selected_text.h"

#include <SciLexer.h>
#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QInputMethodEvent>
#include <QKeyEvent>

#include <algorithm>

// --- Version ------------------------------------------------------------
// pair_closer.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

QByteArray textOf(ScintillaEditBase *area, sptr_t start, sptr_t end)
{
    return QByteArray(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, number(start), end - start)), end - start);
}

char32_t characterAfter(ScintillaEditBase *area, sptr_t place)
{
    const QByteArray text = textOf(area, place, area->send(SCI_POSITIONAFTER, number(place)));
    return text.isEmpty() ? U'\0' : characterAt(text, 0).code;
}

} // namespace

PairCloser *PairCloser::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<PairCloser *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new PairCloser(area);
}

PairCloser::PairCloser(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    area->installEventFilter(this);
    connect(area, &ScintillaEditBase::charAdded, this, &PairCloser::follow);
    connect(area, &ScintillaEditBase::keyPressed, this, &PairCloser::endStep);
    connect(area, &ScintillaEditBase::notify, this, [this](const Scintilla::NotificationData *change) { notice(*change); });
}

void PairCloser::set(const CompletionRules &rules)
{
    m_rules = rules;
}

bool PairCloser::mayAct() const
{
    return m_area->send(SCI_GETREADONLY) == 0 && m_area->send(SCI_GETSELECTIONS) == 1 && m_area->send(SCI_SELECTIONISRECTANGLE) == 0;
}

bool PairCloser::eventFilter(QObject *, QEvent *event)
{
    if (event->type() == QEvent::InputMethod)
        return surround(static_cast<QInputMethodEvent *>(event)->commitString());
    if (event->type() != QEvent::KeyPress)
        return false;
    const auto *press = static_cast<QKeyEvent *>(event);
    if (press->key() == Qt::Key_Backspace && press->modifiers() == Qt::NoModifier)
        return removePair();
    // AltGr types signs too; Qt gives it without a modifier.
    if ((press->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0)
        return false;
    const QString typed = press->text();
    if (surround(typed)) {
        event->accept();
        return true;
    }
    const bool isClosing = !m_pairs.empty() && m_pairs.back().sign == typed.toUtf8();
    const bool isTagEnd = m_rules.closesTags && typed == QStringLiteral(">");
    if (!m_isInStep && mayAct() && (isClosing || isTagEnd || !m_rules.closingOf(typed).isEmpty())) {
        m_isInStep = true;
        m_area->send(SCI_BEGINUNDOACTION);
    }
    return false;
}

void PairCloser::endStep()
{
    if (m_isInStep)
        m_area->send(SCI_ENDUNDOACTION);
    m_isInStep = false;
}

// Around the selection, which stays.
bool PairCloser::surround(const QString &typed)
{
    const QByteArray closing = m_rules.closingOf(typed).toUtf8();
    if (closing.isEmpty() || !mayAct() || m_area->send(SCI_GETSELECTIONEMPTY) != 0)
        return false;
    const QByteArray opening = typed.toUtf8();
    const sptr_t start = m_area->send(SCI_GETSELECTIONSTART);
    const sptr_t end = m_area->send(SCI_GETSELECTIONEND);
    const bool isCaretLast = m_area->send(SCI_GETCURRENTPOS) == end;
    m_area->send(SCI_BEGINUNDOACTION);
    m_area->send(SCI_INSERTTEXT, number(end), reinterpret_cast<sptr_t>(closing.constData()));
    m_area->send(SCI_INSERTTEXT, number(start), reinterpret_cast<sptr_t>(opening.constData()));
    m_area->send(SCI_ENDUNDOACTION);
    const sptr_t first = start + opening.size();
    const sptr_t last = end + opening.size();
    m_area->send(SCI_SETSELECTION, number(isCaretLast ? last : first), isCaretLast ? first : last);
    return true;
}

// Backspace between the two.
bool PairCloser::removePair()
{
    const sptr_t caret = m_area->send(SCI_GETCURRENTPOS);
    if (m_pairs.empty() || !mayAct() || m_area->send(SCI_GETSELECTIONEMPTY) == 0 || m_pairs.back().open != caret || m_pairs.back().close != caret)
        return false;
    const sptr_t start = m_area->send(SCI_POSITIONBEFORE, number(caret));
    const sptr_t end = caret + m_pairs.back().sign.size();
    m_area->send(SCI_BEGINUNDOACTION);
    m_area->send(SCI_DELETERANGE, number(start), end - start);
    m_area->send(SCI_ENDUNDOACTION);
    return true;
}

// Not inside a word, not right before one, and not when it closes a text that is open on this line.
bool PairCloser::mayOpenQuote(const QByteArray &sign, std::ptrdiff_t start, std::ptrdiff_t caret) const
{
    const WordCharacters characters(m_area);
    const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, number(start));
    const sptr_t lineStart = m_area->send(SCI_POSITIONFROMLINE, number(line));
    if (start > lineStart && characters.has(characterAfter(m_area, m_area->send(SCI_POSITIONBEFORE, number(start)))))
        return false;
    if (caret < m_area->send(SCI_GETLINEENDPOSITION, number(line)) && characters.has(characterAfter(m_area, caret)))
        return false;
    constexpr sptr_t longest = 10'000;
    return textOf(m_area, std::max(lineStart, start - longest), start).count(sign) % 2 == 0;
}

void PairCloser::follow(int)
{
    if (!mayAct())
        return;
    const sptr_t caret = m_area->send(SCI_GETCURRENTPOS);
    const sptr_t start = m_area->send(SCI_POSITIONBEFORE, number(caret));
    const QByteArray typed = textOf(m_area, start, caret);
    // The one that came by itself makes place for the typed one.
    if (!m_pairs.empty() && m_pairs.back().close == caret && m_pairs.back().sign == typed) {
        const sptr_t size = m_pairs.back().sign.size();
        m_pairs.pop_back();
        m_area->send(SCI_DELETERANGE, number(caret), size);
        return;
    }
    if (m_rules.closesTags && typed == ">")
        closeTag(caret);
    const QByteArray closing = m_rules.closingOf(QString::fromUtf8(typed)).toUtf8();
    if (closing.isEmpty() || (closing == typed && !mayOpenQuote(typed, start, caret)))
        return;
    m_area->send(SCI_INSERTTEXT, number(caret), reinterpret_cast<sptr_t>(closing.constData()));
    m_pairs.push_back({caret, caret, closing});
}

void PairCloser::closeTag(std::ptrdiff_t caret)
{
    const sptr_t lexer = m_area->send(SCI_GETLEXER);
    if (lexer != SCLEX_HTML && lexer != SCLEX_XML && lexer != SCLEX_PHPSCRIPT)
        return;
    const std::optional<qsizetype> start = tags::startTagBefore(m_area, caret);
    if (!start)
        return;
    const sptr_t known = m_area->send(SCI_GETENDSTYLED);
    if (known < caret)
        m_area->send(SCI_COLOURISE, number(std::min<sptr_t>(known, *start)), caret);
    // "a < b" in a script or a comment is no tag.
    const sptr_t style = m_area->send(SCI_GETSTYLEINDEXAT, number(*start));
    if (style != SCE_H_TAG && style != SCE_H_TAGUNKNOWN)
        return;
    const QByteArray tag = textOf(m_area, *start + 1, caret - 1);
    const auto end = std::find_if(tag.begin(), tag.end(), [](char character) { return QByteArrayView(" \t\r\n/").contains(character); });
    const QByteArray closing = "</" + tag.first(std::distance(tag.begin(), end)) + '>';
    const sptr_t length = m_area->send(SCI_GETLENGTH);
    if (textOf(m_area, caret, std::min<sptr_t>(length, caret + closing.size())) != closing)
        m_area->send(SCI_INSERTTEXT, number(caret), reinterpret_cast<sptr_t>(closing.constData()));
}

void PairCloser::notice(const Scintilla::NotificationData &change)
{
    if (m_pairs.empty())
        return;
    if (change.nmhdr.code == Scintilla::Notification::UpdateUI) {
        // The caret left it: its second sign is a sign like any other then.
        const sptr_t caret = m_area->send(SCI_GETCURRENTPOS);
        std::erase_if(m_pairs, [caret](const OpenPair &pair) { return caret < pair.open || caret > pair.close; });
        return;
    }
    if (change.nmhdr.code != Scintilla::Notification::Modified)
        return;
    const auto type = static_cast<int>(change.modificationType);
    const sptr_t place = change.position;
    const sptr_t length = change.length;
    if ((type & SC_MOD_INSERTTEXT) != 0) {
        for (OpenPair &pair : m_pairs) {
            pair.open += place < pair.open ? length : 0;
            pair.close += place <= pair.close ? length : 0;
        }
    } else if ((type & SC_MOD_DELETETEXT) != 0) {
        std::erase_if(m_pairs, [place, length](const OpenPair &pair) {
            const bool hasFirst = place < pair.open && place + length >= pair.open;
            const bool hasSecond = place < pair.close + pair.sign.size() && place + length > pair.close;
            return hasFirst || hasSecond;
        });
        for (OpenPair &pair : m_pairs) {
            pair.open -= place < pair.open ? length : 0;
            pair.close -= place < pair.close ? length : 0;
        }
    }
}

} // namespace chrono_text
