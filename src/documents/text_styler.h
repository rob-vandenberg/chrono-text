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

#include "documents/text_theme.h"

#include <QObject>

#include <map>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_styler.h 0.0.20

// --- Version history ----------------------------------------------------
// v0.0.20: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Colours a text area with a theme for a language (description 03 section 3).
void applyTextTheme(ScintillaEditBase *area, const TextTheme &theme, const QString &language);
// The font a theme names, or the program's own monospaced font when the system does not have it.
QString availableFont(const QString &name);

// Keeps every tab coloured: a tab is coloured when it is added and whenever its language changes.
class TextStyler : public QObject
{
    Q_OBJECT

public:
    TextStyler(DocumentTabs *tabs, const QString &themeName);

    const TextTheme &theme() const;
    // Colours every tab with another theme.
    void setTheme(const QString &themeName);

private:
    void style(Document *document);

    DocumentTabs *m_tabs;
    TextTheme m_theme;
    std::map<Document *, QString> m_applied;
};

} // namespace chrono_text
