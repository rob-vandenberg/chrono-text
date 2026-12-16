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

#include "function_list/function_model.h"
#include "function_list/function_search.h"

#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include <ScintillaTypes.h>

class QLabel;
class QLineEdit;
class QMenu;
class QSettings;
class QStackedWidget;
class QToolButton;
class QTreeView;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// function_list.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// What Function List shows: a search field and three buttons, and below it the classes and functions of the current text. It works only
// while it shows, and finds the functions in the background.
class FunctionList : public QWidget
{
    Q_OBJECT

public:
    FunctionList(DocumentTabs *tabs, QSettings *settings);

    QLineEdit *field() const { return m_field; }
    QToolButton *sortButton() const { return m_sort; }
    QToolButton *reloadButton() const { return m_reload; }
    QToolButton *preferencesButton() const { return m_preferences; }
    QMenu *preferencesMenu() const { return m_menu; }
    QTreeView *tree() const { return m_tree; }
    FunctionModel *model() const { return m_model; }
    FunctionSearch *search() const { return m_search; }
    // Why there is no list; empty when there is one.
    QString sentence() const;

signals:
    // Back to the text: a function was chosen, or Esc.
    void left();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // How the user left the list of a file, for as long as the file is open.
    struct Look {
        std::set<QString> folded;  // classes
        QString wanted;
        std::optional<bool> isSorted;  // not chosen: as the preference says
    };

    Look &look();
    bool isSorted();
    void follow();        // the current tab and its text area
    void documentChanged();
    void make();          // the list, again
    void show(const FunctionsFound &found);
    void arrange();
    void textChanged(Scintilla::ModificationFlags type, Scintilla::Position place, Scintilla::Position length);
    void mark();          // the function the caret stands in
    void goTo(const QModelIndex &row);
    void showIcons();
    void showSentence(FunctionsFound::Problem problem);

    DocumentTabs *m_tabs;
    QSettings *m_settings;
    QLineEdit *m_field;
    QToolButton *m_sort;
    QToolButton *m_reload;
    QToolButton *m_preferences;
    QMenu *m_menu;
    QAction *m_sortsByDefault;
    QStackedWidget *m_pages;
    QTreeView *m_tree;
    QLabel *m_sentence;
    FunctionModel *m_model;
    FunctionSearch *m_search;
    QTimer m_marks;
    QTimer m_makes;
    QPointer<Document> m_document;
    QPointer<ScintillaEditBase> m_area;
    QString m_language;        // the one the list was made for
    bool m_wasUnsaved = false;
    std::vector<std::pair<Scintilla::Position, Scintilla::Position>> m_since;  // where the text changed since the search began, and by how much
    int m_changes = 0;         // of the text, since the program last had nothing to do
    FunctionsFound::Problem m_problem = FunctionsFound::Problem::None;
    std::map<const Document *, Look> m_looks;
    bool m_isArranging = false;
};

} // namespace chrono_text
