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

#include "chrono/regional_formats/c_regional_formats.h"

#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

class QAction;
class QMenu;
class QWidget;

// --- Version ------------------------------------------------------------
// custom_text_inserter.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.1.52: Initial release

namespace chrono_text {

class CustomTexts;
class DocumentTabs;

// Puts a custom text in the current tab: by its key, by Edit › Insert, or from the list of "Custom Text..." at the caret.
class CustomTextInserter : public QObject
{
    Q_OBJECT

public:
    // `listItem` is the menu item "Custom Text...", behind which the texts come. `showMessage` tells why nothing was put in.
    CustomTextInserter(CustomTexts *texts, DocumentTabs *tabs, QAction *listItem, std::function<void(const QString &)> showMessage, QWidget *window);

    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }
    void insert(const QString &id);
    // The list of all texts, at the caret.
    void showList();
    QMenu *list() const { return m_list; }

private:
    void showItems();
    void showMayInsert();

    CustomTexts *m_texts;
    DocumentTabs *m_tabs;
    QAction *m_listItem;
    QMenu *m_menu;  // the one with the menu item
    std::function<void(const QString &)> m_showMessage;
    QWidget *m_window;
    CRegionalFormats m_regionalFormats;
    QPointer<QMenu> m_list;
};

} // namespace chrono_text
