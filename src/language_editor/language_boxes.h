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

#include "user_languages/user_language.h"

#include <QGroupBox>
#include <QList>

#include <functional>
#include <map>
#include <vector>

// --- Version ------------------------------------------------------------
// language_boxes.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QGridLayout;
class QHBoxLayout;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace chrono_text {

// One change of the rules of a language.
using LanguageChange = std::function<void(UserLanguage &)>;

// Everything that shows a part of a language: called with the one that is chosen.
using LanguageShower = std::function<void(const UserLanguage &)>;

// What the boxes of the language editor share: what the user changes in one goes to `change`, and `showers` fill them with another language.
struct LanguageBoxParts {
    std::function<void(const LanguageChange &)> change;
    std::function<void(int part, const QString &name)> chooseStyle;
    std::vector<LanguageShower> showers;
    // What stands in the fields that share a list. A text such as "((", not finished yet, would reach into the next field when read back from it.
    std::map<UserLanguage::List, QStringList> texts;
};

// A box of the language editor for one kind of text: its button Styler at the top right, and what belongs to that kind.
class LanguageBox : public QGroupBox
{
    Q_OBJECT

public:
    // `part`: the number of the kind of text; `title` gives its title in the language in use.
    LanguageBox(LanguageBoxParts &parts, int part, std::function<QString()> title);

    QPushButton *stylerButton() const { return m_styler; }

    // A field for one of the texts of a list: `field` of `count`, or the whole list without them. In `column`, with its label above or beside it.
    QLineEdit *line(std::function<QString()> label, UserLanguage::List list, int field = -1, int count = 0);
    QPlainTextEdit *lines(std::function<QString()> label, UserLanguage::List list);
    // The next fields come in another column, from the top.
    void nextColumn();
    // A box or a row over the whole width.
    void addWide(QWidget *widget);
    void addToHead(QWidget *widget);

private:
    void place(QWidget *field, std::function<QString()> label, bool isHigh);

    LanguageBoxParts &m_parts;
    QPushButton *m_styler;
    QHBoxLayout *m_columns;
    QHBoxLayout *m_head;
    QGridLayout *m_grid;
    int m_row = 0;
    int m_column = 0;
};

} // namespace chrono_text
