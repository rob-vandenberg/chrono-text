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


#include "documents/language_menu.h"

#include "keyboard_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/languages.h"
#include "user_languages/language_key.h"
#include "user_languages/user_languages.h"
#include "chrono/look/scaled_style.h"
#include "chrono_library.h"

#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QMenuBar>

#include <algorithm>

// --- Version ------------------------------------------------------------
// language_menu.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: The languages of the user stand at the end
// v1.0.133: Uses the Chrono C++ library
// v0.1.56: The languages it shows, in submenus or in one list
// v0.1.46: Gives its menu
// v0.0.31: Marks the items that work, for the Keyboard shortcuts section
// v0.0.16: Initial release

namespace chrono_text {

namespace {

void collectActions(QMenu *menu, std::vector<QAction *> &into)
{
    for (QAction *action : menu->actions()) {
        if (action->menu() != nullptr)
            collectActions(action->menu(), into);
        else
            into.push_back(action);
    }
}

} // namespace

LanguageMenu::LanguageMenu(QMenuBar *menuBar, DocumentTabs *tabs)
    : QObject(menuBar)
    , m_tabs(tabs)
    , m_group(new QActionGroup(this))
{
    std::vector<QAction *> actions;
    for (QAction *top : menuBar->actions()) {
        // The menu builder keeps each item's untranslated text as its data.
        if (top->menu() != nullptr && top->data().toString() == QStringLiteral("&Language")) {
            m_menu = top->menu();
            collectActions(m_menu, actions);
        }
    }
    for (QAction *action : actions) {
        const QString source = action->data().toString();
        for (const LanguageInfo &language : languages::all()) {
            if (source != QLatin1String(language.menuText))
                continue;
            addItem(language.name, action);
        }
    }
    letScroll(m_menu);  // all the languages in one list can be higher than the screen
    const auto keyOf = [this](const QAction *action) {
        const auto found = std::find_if(m_actions.begin(), m_actions.end(), [action](const auto &entry) { return entry.second == action; });
        return found == m_actions.end() ? QString() : found->first;
    };
    for (QAction *item : m_menu->actions()) {
        Place place{item, {}, item->menu() != nullptr};
        for (QAction *action : place.isLetter ? item->menu()->actions() : QList<QAction *>{item}) {
            if (const QString key = keyOf(action); !key.isEmpty())
                place.languages.emplace_back(key, action);
        }
        if (!place.languages.empty() && place.languages.front().first != languages::normal)
            m_places.push_back(place);
        else if (!m_places.empty() && m_after == nullptr)
            m_after = item;
    }
    const auto scratch = std::find_if(actions.begin(), actions.end(), [](const QAction *action) { return action->data().toString() == QLatin1String("User-Defined"); });
    if (scratch != actions.end())
        addItem(user_language_key::scratch, *scratch);
    for (const auto &[name, action] : m_actions)
        markWorking(action);
    connect(&UserLanguages::instance(), &UserLanguages::listChanged, this, &LanguageMenu::showUserLanguages);
    showUserLanguages();
    connect(m_tabs, &DocumentTabs::currentChanged, this, &LanguageMenu::showMark);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &LanguageMenu::showMark);
    showMark();
}

void LanguageMenu::addItem(const QString &name, QAction *action)
{
    m_actions[name] = action;
    action->setEnabled(true);
    action->setCheckable(true);
    m_group->addAction(action);
    connect(action, &QAction::triggered, this, [this, name] {
        if (Document *document = m_tabs->current(); document != nullptr)
            document->setLanguage(name, true);
        showMark();  // also when the tab had it already
    });
}

void LanguageMenu::showUserLanguages()
{
    if (m_menu == nullptr)
        return;
    std::erase_if(m_actions, [this](const auto &entry) { return std::find(m_userItems.begin(), m_userItems.end(), entry.second) != m_userItems.end(); });
    for (QAction *item : m_userItems)
        delete item;
    m_userItems.clear();
    for (QString name : UserLanguages::instance().names()) {
        const QString key = user_language_key::of(name);
        QAction *item = m_menu->addAction(name.replace(QLatin1Char('&'), QLatin1String("&&")));
        m_userItems.push_back(item);  // without a place among the keyboard shortcuts, which keep the items they start with
        addItem(key, item);
    }
    showMark();
}

void LanguageMenu::setLook(const QStringList &hidden, bool isCompact)
{
    QWidget *window = m_menu->parentWidget()->window();
    for (const Place &place : m_places) {
        m_menu->removeAction(place.item);
        for (const auto &[key, action] : place.languages) {
            m_menu->removeAction(action);
            if (place.isLetter)
                place.item->menu()->removeAction(action);
        }
    }
    for (const Place &place : m_places) {
        bool isEmpty = true;
        for (const auto &[key, action] : place.languages) {
            if (hidden.contains(key)) {
                window->addAction(action);  // a key works only while its action stands somewhere
                continue;
            }
            window->removeAction(action);
            isEmpty = false;
            if (isCompact && place.isLetter)
                place.item->menu()->addAction(action);
            else
                m_menu->insertAction(m_after, action);
        }
        if (isCompact && place.isLetter && !isEmpty)
            m_menu->insertAction(m_after, place.item);
    }
}

QAction *LanguageMenu::action(const QString &name) const
{
    const auto found = m_actions.find(name);
    return found == m_actions.end() ? nullptr : found->second;
}

void LanguageMenu::showMark()
{
    const Document *document = m_tabs->current();
    const QString language = document == nullptr ? QString() : document->language();
    for (const auto &[name, action] : m_actions)
        action->setChecked(name == language);
}

} // namespace chrono_text
