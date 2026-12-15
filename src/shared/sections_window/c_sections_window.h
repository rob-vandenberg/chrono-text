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

#include <QSize>
#include <QString>
#include <QWidget>

#include <vector>

class QBoxLayout;
class QListWidget;
class QScrollArea;
class QSettings;
class QStackedWidget;

// --- Version ------------------------------------------------------------
// c_sections_window.h 0.0.29

// --- Version history ----------------------------------------------------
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
    int sectionCount() const;
    int currentSection() const;
    // Shows the page of `section`; a section with sub-sections shows its first sub-section.
    void setCurrentSection(int section);
    // The next or previous section in the list, if there is one.
    void showNextSection(int step);
    QWidget *page(int section) const;

    QBoxLayout *listButtons() const;
    QBoxLayout *pageButtons() const;
    QBoxLayout *rightButtons() const;
    QListWidget *sectionList() const;

signals:
    void currentSectionChanged(int section);

protected:
    // The smallest content on the screen at the scaling in use; never larger than the screen has room for.
    virtual QSize smallestContent() const;
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Section {
        QString name;
        QWidget *page;
        QScrollArea *scroll;
        int parent;
    };

    void fitScale();
    void fitSmallest();
    void fitTo(QSize content);
    void showList();
    void fitList();
    int rowOf(int section) const;

    QListWidget *m_list;
    QStackedWidget *m_pages;
    QBoxLayout *m_listButtons;
    QBoxLayout *m_pageButtons;
    QBoxLayout *m_rightButtons;
    std::vector<Section> m_sections;
    int m_current = -1;
    QSize m_smallest;
    QSizeF m_sizeAtFull;  // the window's size at 100%, as the user left it
    QSize m_shownSize;    // the size the last change of scale gave
    double m_factor = 1.0;
};
