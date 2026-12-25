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

#include "completion/auto_completion.h"

#include "completion/completion_list.h"
#include "completion/function_call.h"
#include "completion/known_words.h"
#include "completion/pair_closer.h"
#include "completion/parameter_box.h"
#include "completion/path_finder.h"
#include "completion/word_finder.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "editor_themes/own_parts.h"
#include "documents/text_styler.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QKeyEvent>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// auto_completion.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language
// v1.2.174: Paths with both separators
// v1.2.160: Files with clear names and places
// v0.2.106: Rests while a macro is recorded or played
// v0.2.99: The colors of the theme
// v0.2.92: Not in a large file
// v0.2.83: Documents with two text areas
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

} // namespace

AutoCompletion::AutoCompletion(DocumentTabs *tabs, const CompletionRules &rules, std::function<QString(const Document &)> folderOf, QWidget *window)
    : QObject(window)
    , m_tabs(tabs)
    , m_rules(rules)
    , m_folderOf(std::move(folderOf))
    , m_window(window)
    , m_list(new CompletionList(window))
    , m_box(new ParameterBox(window))
{
    // Behind what is in the queue: fast typing is drawn first, and the list follows once.
    m_later.setSingleShot(true);
    m_later.setInterval(0);
    connect(&m_later, &QTimer::timeout, this, &AutoCompletion::refresh);
    connect(m_list, &CompletionList::clicked, this, [this] {
        if (const Suggestion *chosen = m_list->chosen())
            insert(Suggestion(*chosen));
    });
    connect(m_box, &ParameterBox::otherFormAsked, this, &AutoCompletion::chooseForm);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &AutoCompletion::close);
    connect(m_tabs, &DocumentTabs::documentAdded, this, &AutoCompletion::add);
    m_window->installEventFilter(this);
    for (Document *document : m_tabs->documents())
        add(document);
}

void AutoCompletion::followTheme(TextStyler *styler)
{
    const auto take = [this, styler] {
        const Document *document = m_tabs->current();
        const TextTheme &theme = document == nullptr ? styler->theme() : styler->theme(document->shownLanguage());
        m_list->setColors({.text = own_parts::ownText(theme, own_parts::list),
                           .background = own_parts::ownBackground(theme, own_parts::list),
                           .chosenText = own_parts::ownText(theme, own_parts::chosenInList),
                           .chosenBackground = own_parts::ownBackground(theme, own_parts::chosenInList)});
        m_box->setColors(own_parts::ownText(theme, own_parts::box), own_parts::ownBackground(theme, own_parts::box), own_parts::ownText(theme, own_parts::parameterInBox));
    };
    connect(styler, &TextStyler::themeChanged, this, take);
    connect(m_tabs, &DocumentTabs::currentChanged, this, take);
    take();
}

void AutoCompletion::add(Document *document)
{
    ScintillaEditBase *added = document->textArea();
    giveRules(added);
    added->installEventFilter(this);  // last, so the list gets its keys first
    connect(added, &ScintillaEditBase::charAdded, this, [this, added](int character) {
        if (added != area())
            return;
        m_typed = character;
        schedule();
    });
    connect(added, &ScintillaEditBase::notify, this, [this, added](const Scintilla::NotificationData *change) { notice(added, *change); });
}

void AutoCompletion::setRules(const CompletionRules &rules)
{
    if (rules == m_rules)
        return;
    m_rules = rules;
    close();
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas())
            giveRules(textArea);
    }
}

void AutoCompletion::giveRules(ScintillaEditBase *textArea) const
{
    PairCloser *closer = PairCloser::of(textArea);
    closer->set(m_isPaused ? CompletionRules() : m_rules);
    if (m_isPaused)
        closer->forget();
}

void AutoCompletion::setPaused(bool isPaused)
{
    if (isPaused == m_isPaused)
        return;
    m_isPaused = isPaused;
    m_later.stop();
    m_typed = 0;
    close();
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas())
            giveRules(textArea);
    }
}

ScintillaEditBase *AutoCompletion::area() const
{
    const Document *document = m_tabs->current();
    return document == nullptr ? nullptr : document->textArea();
}

bool AutoCompletion::mayAct() const
{
    if (const Document *document = m_tabs->current(); document != nullptr && document->limits().has_value() && !document->limits()->hasCompletion)
        return false;
    ScintillaEditBase *text = area();
    return text != nullptr && text->send(SCI_GETREADONLY) == 0 && text->send(SCI_GETSELECTIONS) == 1 && text->send(SCI_SELECTIONISRECTANGLE) == 0
           && text->send(SCI_GETSELECTIONEMPTY) != 0;
}

void AutoCompletion::notice(ScintillaEditBase *text, const Scintilla::NotificationData &change)
{
    if (change.nmhdr.code == Scintilla::Notification::Modified) {
        const auto type = static_cast<int>(change.modificationType);
        if ((type & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT)) == 0)
            return;
        m_hasChanged = true;
    } else if (change.nmhdr.code != Scintilla::Notification::UpdateUI) {
        return;
    }
    if (text == area() && (m_list->isVisible() || m_box->isVisible()))
        schedule();
}

void AutoCompletion::schedule()
{
    if (!m_later.isActive() && !m_isPaused)
        m_later.start();
}

void AutoCompletion::refresh()
{
    m_later.stop();
    const int typed = std::exchange(m_typed, 0);
    if (!mayAct()) {
        close();
        return;
    }
    const sptr_t caret = area()->send(SCI_GETCURRENTPOS);
    const bool hasMoved = std::exchange(m_caret, caret) != caret;
    const bool hasChanged = std::exchange(m_hasChanged, false);
    const bool isStart = typed != 0 && m_rules.showsParameters && typed == knownWords(m_tabs->current()->language()).start.unicode();
    if (isStart || (m_box->isVisible() && (hasMoved || hasChanged)))
        refreshBox(isStart);
    if (hasMoved || hasChanged || typed != 0) {
        if (m_list->isVisible() && !hasChanged)
            closeList();
        else
            refreshList(typed);
    }
    place();
}

void AutoCompletion::refreshList(int typed)
{
    if (m_list->isVisible()) {
        showList(m_asked);
    } else if (typed != 0 && m_rules.suggests) {
        // In the middle of a word there is nothing to complete.
        const sptr_t next = area()->send(SCI_POSITIONAFTER, number(m_caret));
        const QString behind = QString::fromUtf8(textOf(area(), m_caret, next));
        if (behind.isEmpty() || !WordCharacters(area()).has(behind.front().unicode()))
            showList(Asked::Typing);
    }
}

Suggestions AutoCompletion::pathSuggestions() const
{
    ScintillaEditBase *text = area();
    const sptr_t line = text->send(SCI_POSITIONFROMLINE, number(text->send(SCI_LINEFROMPOSITION, number(m_caret))));
    constexpr sptr_t longest = 5000;
    const QString before = QString::fromUtf8(textOf(text, std::max(line, m_caret - longest), m_caret));
    const FoundPaths found = pathsFor(before, m_folderOf(*m_tabs->current()));
    const QString typed = before.right(found.typed);
    const sptr_t start = m_caret - typed.toUtf8().size();
    Suggestions result;
    for (const QString &name : found.names) {
        result.isComplete = result.isComplete || name == typed;
        result.all.push_back({name, isSeparator(name.back()) ? Suggestion::Kind::Folder : Suggestion::Kind::File, start});
    }
    result.fitting = static_cast<int>(result.all.size());
    return result;
}

void AutoCompletion::showList(Asked asked)
{
    const bool isOpen = m_list->isVisible() && m_asked == asked;
    Suggestions found;
    if (asked == Asked::Paths) {
        found = pathSuggestions();
        // Another part of the line than before, unless a folder was typed to its end.
        const bool isBehindFolder = m_caret > 0 && isSeparator(QLatin1Char(static_cast<char>(area()->send(SCI_GETCHARAT, number(m_caret - 1)))));
        if (isOpen && !found.all.empty() && found.all.front().start != m_start && !isBehindFolder)
            found.all.clear();
    } else {
        const bool isTyping = asked == Asked::Typing;
        if (!isOpen)
            m_maker.forget();
        const CompletionRules::Kind kind = isTyping ? m_rules.kind : asked == Asked::Words ? CompletionRules::Kind::Words : CompletionRules::Kind::Functions;
        found = m_maker.make(area(), knownWords(m_tabs->current()->language()), m_rules, {kind, isTyping ? m_rules.fromCharacter : 0, isTyping});
        // Typing on behind a word that is left: the list belonged to that one.
        if (isOpen && !isTyping && !found.all.empty() && found.all[static_cast<std::size_t>(found.chosen)].start > m_start)
            found.all.clear();
        if (isTyping && found.fitting == 1 && found.isComplete)
            found.all.clear();
    }
    if (found.all.empty()) {
        closeList();
        return;
    }
    if (asked == Asked::Words && !isOpen && found.all.size() == 1) {
        insert(Suggestion(found.all.front()));
        return;
    }
    m_asked = asked;
    m_isComplete = found.isComplete;
    m_hasChosen = false;
    m_start = found.all[static_cast<std::size_t>(found.chosen)].start;
    m_list->showAll(std::move(found.all), found.chosen);
    m_list->show();
}

void AutoCompletion::refreshBox(bool isAsked)
{
    if (!isAsked && !m_box->isVisible())
        return;
    const FunctionCall call = callAt(area(), knownWords(m_tabs->current()->language()));
    if (call.function == nullptr) {
        m_box->hide();
        return;
    }
    if (!m_box->isVisible() || call.function != m_function || call.place != m_functionPlace)
        m_form = 0;
    m_function = call.function;
    m_functionPlace = call.place;
    m_parameter = call.parameter;
    showForm();
}

void AutoCompletion::showForm()
{
    m_box->showForm(*m_function, knownWords(m_tabs->current()->language()), m_form, m_parameter);
    m_box->show();
}

void AutoCompletion::chooseForm(int step)
{
    if (!m_box->isVisible())
        return;
    const int count = static_cast<int>(m_function->forms.size());
    m_form = (m_form + step + count) % count;
    showForm();
    place();
}

void AutoCompletion::close()
{
    closeList();
    m_box->hide();
}

void AutoCompletion::closeList()
{
    m_list->hide();
    m_asked = Asked::Nothing;
    m_maker.forget();
}

bool AutoCompletion::run(Command command)
{
    switch (command) {
    case Command::FunctionCompletion:
    case Command::WordCompletion:
    case Command::PathCompletion:
    case Command::ParametersHint:
        break;
    case Command::ParametersPrevious:
        chooseForm(-1);
        return true;
    case Command::ParametersNext:
        chooseForm(1);
        return true;
    default:
        return false;
    }
    refresh();
    if (!mayAct() || m_isPaused)
        return true;
    area()->setFocus();
    if (command == Command::ParametersHint) {
        refreshBox(true);
    } else {
        closeList();
        showList(command == Command::FunctionCompletion ? Asked::Functions : command == Command::WordCompletion ? Asked::Words : Asked::Paths);
    }
    place();
    return true;
}

void AutoCompletion::insert(const Suggestion &suggestion)
{
    ScintillaEditBase *text = area();
    const sptr_t caret = text->send(SCI_GETCURRENTPOS);
    closeList();
    const QByteArray name = suggestion.text.toUtf8();
    const QByteArray typed = textOf(text, suggestion.start, caret);
    if (name != typed) {
        // Only what differs, so what was typed stays as it is.
        const bool isRest = name.startsWith(typed);
        const sptr_t start = isRest ? caret : suggestion.start;
        text->send(SCI_BEGINUNDOACTION);
        if (!isRest)
            text->send(SCI_DELETERANGE, number(start), caret - start);
        const QByteArray added = isRest ? name.sliced(typed.size()) : name;
        text->send(SCI_ADDTEXT, number(added.size()), reinterpret_cast<sptr_t>(added.constData()));
        text->send(SCI_ENDUNDOACTION);
        text->send(SCI_SCROLLCARET);
    }
    text->send(SCI_CHOOSECARETX);
    m_caret = text->send(SCI_GETCURRENTPOS);
    m_typed = 0;
}

bool AutoCompletion::mayInsert(const QKeyEvent &press) const
{
    const bool isEnter = press.key() != Qt::Key_Tab;
    const Suggestion *chosen = m_list->chosen();
    if (chosen == nullptr || !(isEnter ? m_rules.insertsWithEnter : m_rules.insertsWithTab))
        return false;
    // A word that stands there already: the key does what it always does.
    if (isEnter && m_asked == Asked::Typing && m_isComplete && !m_hasChosen)
        return false;
    return textOf(area(), chosen->start, m_caret) != chosen->text.toUtf8();
}

bool AutoCompletion::isOurs(const QKeyEvent &press) const
{
    if ((press.modifiers() & ~Qt::KeypadModifier) != 0)
        return false;
    const bool hasList = m_list->isVisible();
    switch (press.key()) {
    case Qt::Key_Escape:
        return hasList || m_box->isVisible();
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
        return hasList;
    case Qt::Key_Tab:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return hasList && mayInsert(press);
    default:
        return false;
    }
}

bool AutoCompletion::pressed(const QKeyEvent &press)
{
    if (m_later.isActive())
        refresh();
    if (!isOurs(press)) {
        if (press.key() == Qt::Key_Tab || press.key() == Qt::Key_Return || press.key() == Qt::Key_Enter)
            closeList();
        return false;
    }
    const auto choose = [this](int step) {
        m_list->choose(m_list->chosenRow() + step);
        m_hasChosen = true;
    };
    switch (press.key()) {
    case Qt::Key_Escape:
        if (m_list->isVisible())
            closeList();
        else
            m_box->hide();
        return true;
    case Qt::Key_Up:
        choose(-1);
        return true;
    case Qt::Key_Down:
        choose(1);
        return true;
    case Qt::Key_PageUp:
        choose(-m_list->rowsInView());
        return true;
    case Qt::Key_PageDown:
        choose(m_list->rowsInView());
        return true;
    default:
        insert(Suggestion(*m_list->chosen()));
        return true;
    }
}

bool AutoCompletion::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_window) {
        if (event->type() == QEvent::Resize)
            close();
        return false;
    }
    if (watched != area())
        return false;
    switch (event->type()) {
    case QEvent::ShortcutOverride:
        // A shortcut of a menu doesn't get a key that the list uses.
        if (m_later.isActive())
            refresh();
        if (isOurs(*static_cast<QKeyEvent *>(event))) {
            event->accept();
            return true;
        }
        return false;
    case QEvent::KeyPress:
        return pressed(*static_cast<QKeyEvent *>(event));
    case QEvent::FocusOut: {
        const Qt::FocusReason reason = static_cast<QFocusEvent *>(event)->reason();
        // A menu, from which the next hint can be chosen.
        if (reason != Qt::PopupFocusReason && reason != Qt::MenuBarFocusReason)
            close();
        return false;
    }
    default:
        return false;
    }
}

QRect AutoCompletion::lineAt(std::ptrdiff_t position) const
{
    ScintillaEditBase *text = area();
    const QPoint point(static_cast<int>(text->send(SCI_POINTXFROMPOSITION, 0, position)), static_cast<int>(text->send(SCI_POINTYFROMPOSITION, 0, position)));
    const int height = static_cast<int>(text->send(SCI_TEXTHEIGHT, number(text->send(SCI_LINEFROMPOSITION, number(position)))));
    return {text->viewport()->mapTo(m_window, point), QSize(1, height)};
}

void AutoCompletion::place()
{
    if (!m_list->isVisible() && !m_box->isVisible())
        return;
    const QRect caret = lineAt(m_caret);
    const QWidget *view = area()->viewport();
    const QRect shown(view->mapTo(m_window, QPoint()), view->size());
    if (!shown.contains(caret.center())) {
        close();  // scrolled away
        return;
    }
    // Under what it belongs to, on the line of the caret.
    const auto under = [&](std::ptrdiff_t start) {
        const QRect line = lineAt(start);
        return QRect(line.top() == caret.top() ? line.left() : caret.left(), caret.top(), 1, caret.height());
    };
    if (m_box->isVisible())
        m_box->placeAt(under(m_functionPlace));
    if (m_list->isVisible())
        m_list->placeAt(under(m_start), m_box->isVisible() ? m_box->geometry() : QRect());
}

} // namespace chrono_text
