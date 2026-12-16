// SPDX-License-Identifier: AGPL-3.0-only
//
// CSectionsWindow, the window with a list of sections of every Chrono program.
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

#include "shared/sections_window/c_page_search.h"
#include "shared/sections_window/c_row_ends.h"
#include "shared/sections_window/c_section_keys.h"

#include <QSize>
#include <QString>
#include <QWidget>

#include <functional>
#include <vector>

class CSearchField;
class QBoxLayout;
class QSpacerItem;
class QGridLayout;
class QLabel;
class QListWidget;
class QScrollArea;
class QSettings;
class QStackedWidget;

// --- Version ------------------------------------------------------------
// c_sections_window.h 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: A text and buttons at the right of the rows of the list; a sentence above the buttons
// v0.2.109: A section can be taken away
// v0.2.103: Shortcuts of two keys in a row
// v0.2.102: The search field and the list are one: the list never takes the keyboard
// v0.1.67: The buttons under the page always have room between them
// v0.1.62: A row above the page, right of the search field, in place of the one above it; a window can say itself what its search finds
// v0.1.60: A place above the search field; a search of the names only
// v0.1.57: The list has room for its scroll bar
// v0.0.37: The page starts level with the search field
// v0.0.36: The keys to the search field and the sections, with their focus; the order of Tab; an exact match opens first
// v0.0.34: A search field, for a window that switches it on
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

// A window with a list of sections on the left, the page of the chosen section on the right, and a row of buttons
// under them with three places: under the list, under the page on the left, and at the right
// (application-requirements.md, sections 2.3, 2.6 and 3). It knows nothing of what its pages hold. It is resizable,
// scales with the UI scaling, and remembers its size and place in `settings` under `placeKey`.
class CSectionsWindow : public QWidget
{
    Q_OBJECT

public:
    // `smallestSize` is the smallest content; every size is at 100%.
    CSectionsWindow(QSettings *settings, const QString &placeKey, QSize firstSize, QSize smallestSize, QWidget *parent = nullptr);

    // Adds a section with its page, under `parentSection` when that is a section, and gives its number.
    int addSection(const QString &name, QWidget *page, int parentSection = -1);
    // Changes the name a section shows (a language switch); the section keeps its number.
    void setSectionName(int section, const QString &name);
    // Takes a section away with its page and its sub-sections; those after it get lower numbers. The next one in the list opens when the open one goes.
    void removeSection(int section);
    int sectionCount() const;
    // -1 too while a search finds nothing.
    int currentSection() const;
    // Shows the page of `section`; a section with sub-sections shows its first sub-section.
    void setCurrentSection(int section);
    // The next or previous section in the list; false when there is none.
    bool showNextSection(int step);
    // The same by the keyboard, which is in the search field then, also when there is no section to go to.
    void step(int step);
    QWidget *page(int section) const;

    // Adds a search field above the list, as wide as it; the page starts level with it. Typing leaves the sections that match, opens the first and
    // marks the matching words on its page; it changes nothing else. Emptying the field brings every section back.
    // The field and the list are one: the field has the keyboard when the window opens, after a click on a section and
    // after a key to another section, and the list never has it. The words in the field and its caret stay as they were.
    // With `finds` the window says itself whether a section has the words, besides in its name: the pages are not searched then, and the sections
    // whose own name has the words go first.
    using Finds = std::function<bool(int section, const QString &words)>;
    void enableSearch(const Finds &finds = {});
    CSearchField *searchField() const;  // null without enableSearch()
    QLabel *nothingFound() const;       // null without enableSearch()
    // Puts the user in the search field, with the words of before selected; the open section stays.
    void goToSearch();

    // The keys to the search field and to the previous and next section, from everywhere in the window. Without them,
    // only the list and the search field change the section, by Up, Down, PgUp and PgDn.
    // `others`: pairs of keys of the program that work here too.
    void setKeys(const CSectionKeys::Keys &keys, const QList<CKeyPairs::Pair> &others = {});
    CKeyPairs *keyPairs() const;  // null without setKeys()

    // Puts a text and buttons at the right of each row of the list, as `make` gives them. The list gets `share` percent of the room for the list and
    // the page, and is no longer as wide as its longest name. A button opens its section first; the Tab key goes to those of the open section.
    void setRowEnds(const CRowEnds::Make &make, int share);
    // Shows the ends again: something in them changed.
    void refreshRowEnds();
    CRowEnds *rowEnds() const { return m_ends; }  // null without setRowEnds()

    // A sentence in the room above the buttons, under the page; `hint` tells more. Nothing moves for it, and one that is too long ends in dots.
    void setMessage(const QString &text, const QString &hint = {});
    const QString &message() const { return m_message; }
    QLabel *messageLine() const { return m_messageLine; }  // null before setMessage()

    // A row above the page, right of the search field and level with it, for what holds for every section. It stays when the page scrolls.
    QBoxLayout *abovePage();
    // The column that holds the page, as its last part. What is put before it stays too when the page scrolls.
    QBoxLayout *pageColumn() const;

    QBoxLayout *listButtons() const;
    QBoxLayout *pageButtons() const;
    QBoxLayout *rightButtons() const;
    QListWidget *sectionList() const;

signals:
    void currentSectionChanged(int section);

protected:
    // The smallest content on the screen at the scaling in use, as wide as the buttons need; never higher than the screen has room for.
    virtual QSize smallestContent() const;
    // Searches again when what can be found has changed; the open section stays when it still has the words.
    void queueSearch();
    // The words searched for; empty without a search.
    QString searched() const;
    // Whether the words searched for are in the name of the section itself.
    bool hasNameWith(int section, const QString &words) const;
    void showEvent(QShowEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    // Tab: the search field (the list in a window without one), the fields of the open page as they stand on the screen, and the buttons.
    bool focusNextPrevChild(bool next) override;

private:
    struct Section {
        QString name;
        QWidget *page;
        QScrollArea *scroll;
        int parent;
    };

    // Gives the keyboard to the search field, or to the list of a window without one.
    void takeKeyboard();
    void fitScale();
    void fitSmallest();
    // The smallest size is the content, but never narrower than `least`.
    void fitTo(QSize content, int least);
    // What the rows of buttons need, with the room between them; narrower than this they would touch, whatever the screen.
    int leastWidth() const;
    // Whether the list shows the section: always without a search.
    bool isShown(int section) const;
    void removeOne(int section);
    void search();
    void placePage();
    void searchAgain();
    void findSections();
    void openFirstFound();
    void showFound();
    void showMarks(bool scrollToFirst);
    void showList();
    void fitList();
    // Once for every change of the list at the same moment.
    void queueRowButtons();
    void showMessage();
    // The width of the scroll bar of the list, when all sections together are higher than it.
    int scrollBarWidth() const;
    int rowOf(int section) const;
    // What Tab can go to in `part`, line by line as on the screen; the field with the focus is always in it.
    QList<QWidget *> tabStops(const QWidget *part) const;

    QListWidget *m_list;
    mutable int m_rowHeight = 0;  // of the list, also while a search empties it
    QStackedWidget *m_pages;
    QBoxLayout *m_listButtons;
    QBoxLayout *m_pageButtons;
    QBoxLayout *m_rightButtons;
    QBoxLayout *m_underPage;  // the last two rows and the room between them
    QSpacerItem *m_betweenRows;
    QGridLayout *m_layout;
    QWidget *m_pageArea;
    QWidget *m_above = nullptr;  // null until abovePage()
    Finds m_finds;
    CSearchField *m_search = nullptr;
    QLabel *m_nothing = nullptr;
    CSectionKeys *m_keys = nullptr;
    CPageSearch m_marks;
    std::vector<bool> m_found;  // for each section, whether it matches the search itself
    bool m_isSearchQueued = false;
    std::vector<Section> m_sections;
    int m_current = -1;
    CRowEnds *m_ends = nullptr;
    bool m_areButtonsQueued = false;
    QString m_message;
    QString m_messageHint;
    QLabel *m_messageLine = nullptr;
    QSize m_smallest;
    QSizeF m_sizeAtFull;  // the window's size at 100%, as the user left it
    QSize m_shownSize;    // the size the last change of scale gave
    double m_factor = 1.0;
};
