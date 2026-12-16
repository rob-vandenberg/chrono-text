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

#include "completion/completion_rules.h"
#include "completion/suggestions.h"
#include "menu_table.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <functional>

class QKeyEvent;

namespace Scintilla {
struct NotificationData;
}

// --- Version ------------------------------------------------------------
// auto_completion.h 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: Rests while a macro is recorded or played
// v0.2.99: The colors of the theme
// v0.2.79: Initial release

namespace chrono_text {

class CompletionList;
class Document;
class DocumentTabs;
class ParameterBox;
class TextStyler;

// Auto-Completion in every tab: the list at the caret, the parameters of a function, and the signs and tags that are closed. The keyboard
// always stays with the text; the list only gets the keys it needs while it is open.
class AutoCompletion : public QObject
{
    Q_OBJECT

public:
    // `folderOf`: where a path that is no full path starts.
    AutoCompletion(DocumentTabs *tabs, const CompletionRules &rules, std::function<QString(const Document &)> folderOf, QWidget *window);

    // The list and the box take the colors that its theme has for them.
    void followTheme(TextStyler *styler);
    const CompletionRules &rules() const { return m_rules; }
    void setRules(const CompletionRules &rules);
    // No list, no box, and nothing closes by itself.
    void setPaused(bool isPaused);
    // False for a command of another part of the program.
    bool run(Command command);

    CompletionList *list() const { return m_list; }
    ParameterBox *box() const { return m_box; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void giveRules(ScintillaEditBase *textArea) const;
    enum class Asked { Nothing, Typing, Functions, Words, Paths };

    void add(Document *document);
    ScintillaEditBase *area() const;
    void notice(ScintillaEditBase *area, const Scintilla::NotificationData &change);
    void schedule();
    // After a typed character, a change of the text or a move of the caret: what is open follows, or closes.
    void refresh();
    void refreshList(int typed);
    void refreshBox(bool isAsked);
    void showList(Asked asked);
    Suggestions pathSuggestions() const;
    void close();
    void closeList();
    void showForm();
    void chooseForm(int step);
    bool mayAct() const;
    // Whether the list or the box uses this key.
    bool isOurs(const QKeyEvent &press) const;
    bool pressed(const QKeyEvent &press);
    bool mayInsert(const QKeyEvent &press) const;
    void insert(const Suggestion &suggestion);
    QRect lineAt(std::ptrdiff_t position) const;  // in the window
    void place();

    DocumentTabs *m_tabs;
    CompletionRules m_rules;
    bool m_isPaused = false;
    std::function<QString(const Document &)> m_folderOf;
    QWidget *m_window;
    CompletionList *m_list;
    ParameterBox *m_box;
    SuggestionMaker m_maker;
    QTimer m_later;
    Asked m_asked = Asked::Nothing;
    bool m_isComplete = false;
    bool m_hasChosen = false;  // with the arrows
    int m_typed = 0;           // the character since the last refresh
    bool m_hasChanged = false;
    std::ptrdiff_t m_caret = 0;
    std::ptrdiff_t m_start = 0;
    const KnownWord *m_function = nullptr;
    std::ptrdiff_t m_functionPlace = 0;
    int m_parameter = 0;
    int m_form = 0;
};

} // namespace chrono_text
