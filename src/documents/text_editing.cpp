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

#include "documents/text_editing.h"

#include "documents/auto_indent.h"
#include "documents/column_editing.h"
#include "documents/control_characters.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/mouse_rules.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>


// --- Version ------------------------------------------------------------
// text_editing.cpp 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Documents with two text areas
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.1.57: Control characters
// v0.1.43: Initial release

namespace chrono_text {

namespace {

void applyTyping(ScintillaEditBase *area, const TypingRules &rules)
{
    MouseRules::of(area)->set(rules.ctrlClickAddsCaret, rules.keepsSelectionOnRightClick,
                              {rules.openingCharacter, rules.closingCharacter, rules.selectsAcrossLines});
    ControlCharacters::of(area)->setKeptOut(rules.keepsControlCharactersOut);
    column_editing::setBecomesCarets(area, rules.columnBecomesCarets);
    area->send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION | (rules.caretGoesPastLineEnd ? SCVS_USERACCESSIBLE : SCVS_NONE));
    area->send(SCI_SETENDATLASTLINE, rules.scrollsPastLastLine ? 0 : 1);
    area->send(SCI_SETDRAGDROPENABLED, rules.dragsSelection ? 1 : 0);
    // Scintilla's own characters of a word, and the extra ones.
    area->send(SCI_SETCHARSDEFAULT);
    if (rules.extraWordCharacters.isEmpty())
        return;
    QByteArray characters(static_cast<qsizetype>(area->send(SCI_GETWORDCHARS)), '\0');
    area->send(SCI_GETWORDCHARS, 0, reinterpret_cast<Scintilla::sptr_t>(characters.data()));
    characters += rules.extraWordCharacters.toLatin1();
    area->send(SCI_SETWORDCHARS, 0, reinterpret_cast<Scintilla::sptr_t>(characters.constData()));
}

} // namespace

TextEditing::TextEditing(DocumentTabs *tabs, TypingRules typing, Indentation indentation)
    : QObject(tabs)
    , m_tabs(tabs)
    , m_typing(std::move(typing))
    , m_indentation(std::move(indentation))
{
    connect(m_tabs, &DocumentTabs::documentAdded, this, &TextEditing::apply);
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](Document *document) {
        const auto known = m_languages.find(document);
        if (known == m_languages.end() || known->second != document->language())
            applyIndent(document);
    });
    // Closed tabs are forgotten.
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, [this] {
        const std::vector<Document *> open = m_tabs->documents();
        std::erase_if(m_languages, [&open](const auto &entry) { return std::find(open.begin(), open.end(), entry.first) == open.end(); });
    });
    for (Document *document : m_tabs->documents())
        apply(document);
}

void TextEditing::setTyping(const TypingRules &typing)
{
    if (typing == m_typing)
        return;
    m_typing = typing;
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas())
            applyTyping(textArea, m_typing);
    }
}

void TextEditing::setIndentation(const Indentation &indentation)
{
    if (indentation == m_indentation)
        return;
    m_indentation = indentation;
    for (Document *document : m_tabs->documents())
        applyIndent(document);
}

void TextEditing::apply(Document *document)
{
    applyTyping(document->textArea(), m_typing);
    applyIndent(document);
}

void TextEditing::applyIndent(Document *document)
{
    m_languages[document] = document->language();
    const Indent &indent = m_indentation.of(document->language());
    ScintillaEditBase *area = document->textArea();
    area->send(SCI_SETTABWIDTH, static_cast<Scintilla::uptr_t>(indent.size));
    area->send(SCI_SETINDENT, 0);  // as wide as a tab
    area->send(SCI_SETUSETABS, indent.hasSpaces ? 0 : 1);
    area->send(SCI_SETBACKSPACEUNINDENTS, indent.backspaceRemovesIt ? 1 : 0);
    for (ScintillaEditBase *textArea : document->textAreas())
        AutoIndent::of(textArea)->set(m_indentation.automatic, document->language());
}

} // namespace chrono_text
