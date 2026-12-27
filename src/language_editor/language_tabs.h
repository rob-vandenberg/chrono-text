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

#include "language_editor/language_boxes.h"

#include <QTabWidget>

// --- Version ------------------------------------------------------------
// language_tabs.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QCheckBox;

namespace chrono_text {

// The four tabs of the language editor. What the user changes goes to `change` at once; a click on Styler to `chooseStyle`.
class LanguageTabs : public QTabWidget
{
    Q_OBJECT

public:
    LanguageTabs();

    void show(const UserLanguage &language);

signals:
    void changed(const chrono_text::LanguageChange &change);
    // `part`: the number of the kind of text; `name`: how its box is called.
    void styleAsked(int part, const QString &name);

private:
    QWidget *folderAndDefault();
    QWidget *keywordLists();
    QWidget *commentAndNumber();
    QWidget *operatorsAndDelimiters();
    QCheckBox *tick(std::function<QString()> text, bool UserLanguage::*value);
    template <typename Value>
    QGroupBox *choice(std::function<QString()> title, const std::vector<std::pair<Value, std::function<QString()>>> &choices, Value UserLanguage::*value, Qt::Orientation direction);

    LanguageBoxParts m_parts;
};

} // namespace chrono_text
