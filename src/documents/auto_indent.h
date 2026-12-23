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

#include "documents/editing_rules.h"

#include <QByteArray>
#include <QObject>
#include <QString>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// auto_indent.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.77: Initial release

namespace chrono_text {

// Preferences › Editing › Indentation, Automatic indent, in one text area: what a new line starts with while typing. It does nothing with several carets.
class AutoIndent : public QObject
{
    Q_OBJECT

public:
    // The one of this text area, made at the first use; it lives as long as the text area.
    static AutoIndent *of(ScintillaEditBase *area);

    void set(AutomaticIndent kind, const QString &language);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class Family { Other, Braces, Python, Tags };

    explicit AutoIndent(ScintillaEditBase *area);

    bool hasOneCaret() const;
    void follow(int character);
    void indentNewLine();
    // "{" or "}" that was typed alone on its line.
    void placeBrace(char brace);
    void placeClosingTag();
    void endStep();

    int indentOf(qsizetype line) const;
    void setIndent(qsizetype line, int columns);
    int oneIndent() const;
    QByteArray textOf(qsizetype line) const;
    // Without comments and the text of strings, as far as the language shows these, and without blanks around it.
    QByteArray codeOf(qsizetype line) const;
    qsizetype lineWithTextBefore(qsizetype line) const;  // -1: there is none
    // The line starts if, else, for or while, and its brace hasn't come.
    bool isHeader(qsizetype line) const;
    int advancedIndent(qsizetype line) const;

    ScintillaEditBase *m_area;
    AutomaticIndent m_kind = AutomaticIndent::None;
    Family m_family = Family::Other;
    bool m_hasHeaders = false;
    bool m_isInStep = false;  // between an Enter and the end of it: one step for Undo
};

} // namespace chrono_text
