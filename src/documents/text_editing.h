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

#include "documents/editing_rules.h"

#include <QObject>

#include <map>


// --- Version ------------------------------------------------------------
// text_editing.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.1.43: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Keeps every tab to the rules of Preferences › Editing: a tab gets them when it is added, the indentation of its language
// whenever that changes, and every open tab follows a change of the rules at once. The text itself never changes.
class TextEditing : public QObject
{
    Q_OBJECT

public:
    TextEditing(DocumentTabs *tabs, TypingRules typing, Indentation indentation);

    const TypingRules &typing() const { return m_typing; }
    void setTyping(const TypingRules &typing);
    const Indentation &indentation() const { return m_indentation; }
    void setIndentation(const Indentation &indentation);

private:
    void apply(Document *document);
    void applyIndent(Document *document);

    DocumentTabs *m_tabs;
    TypingRules m_typing;
    Indentation m_indentation;
    std::map<Document *, QString> m_languages;  // the language each tab has the indentation of
};

} // namespace chrono_text
