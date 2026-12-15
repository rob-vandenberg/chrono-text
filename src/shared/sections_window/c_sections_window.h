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
// c_sections_window.h 0.0.28

// --- Version history ----------------------------------------------------
// v0.0.28: Initial release

namespace chrono_text {

// A window with a list of sections on the left, the page of the chosen section on the right, and a row of buttons
// under them with three places: under the list, under the page on the left, and at the right
// (application-requirements.md, sections 2.3, 2.6 and 3). It knows nothing of what its pages hold. It is resizable,
// scales with the UI scaling, and remembers its size and place in `settings` under `placeKey`.
class CSectionsWindow : public QWidget
{
    Q_OBJECT

public:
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
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Section {
        QString name;
        QWidget *page;
        QScrollArea *scroll;
        int parent;
    };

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
};

} // namespace chrono_text
