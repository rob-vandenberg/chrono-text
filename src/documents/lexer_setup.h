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

#include <QString>
#include <QStringList>

#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// lexer_setup.h 0.1.64

// --- Version history ----------------------------------------------------
// v0.1.64: HTML, PHP, ASP and JSP have the styles and keywords of one another and of the JavaScript inside them
// v0.0.20: Initial release

namespace chrono_text {

// Where a keyword list of langs.xml goes: the language it comes from (usually the tab's own), its name there, and the
// lexer's word list it fills.
struct KeywordSource {
    QString language;
    QString list;
    int wordList;
};

// The sub-styles a lexer gets: the base style, and the substyle<n> lists of a language that fill them, in order.
struct SubstyleSource {
    int baseStyle;
    QString language;
    std::vector<QString> lists;
};

// How a language is coloured (descriptions 02b sections 4 to 6 and 03 section 4): its Lexilla lexer, its keyword
// lists, its sub-styles and its lexer properties. A language without a lexer is not coloured.
struct LexerSetup {
    QString lexer;
    std::vector<KeywordSource> keywords;
    std::vector<SubstyleSource> substyles;
    std::vector<std::pair<QString, QString>> properties;
    // Styles that fill to the end of their line.
    std::vector<int> filledStyles;
};

LexerSetup lexerSetup(const QString &language);

// The languages whose styles in a theme color a text in this language: HTML, PHP, ASP and JSP, and the JavaScript inside them, stand in one
// text; any other language only has its own.
QStringList styledWith(const QString &language);

} // namespace chrono_text
