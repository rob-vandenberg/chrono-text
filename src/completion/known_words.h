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

#include <QChar>
#include <QString>
#include <QStringList>

#include <vector>

// --- Version ------------------------------------------------------------
// known_words.h 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

// One way to call a function.
struct FunctionForm {
    QString result;
    QString description;
    QStringList parameters;
};

struct KnownWord {
    QString name;
    bool isFunction = false;
    std::vector<FunctionForm> forms = {};
};

// The functions and words of a language, from its definition file in data/autoCompletion/ or that of the user, or else its keywords.
struct KnownWords {
    bool ignoresCase = false;
    QChar start = u'(';
    QChar stop = u')';
    QChar separator = u',';
    QChar terminal;           // ends every call; none when null
    QString extraCharacters;  // that belong to a word in this language
    std::vector<KnownWord> words;  // sorted as compare() says, each name once

    int compare(const QString &one, const QString &other) const;
    bool beginsWith(const QString &name, const QString &beginning) const;
    bool hasBeginning(const QString &beginning) const;
    const KnownWord *find(const QString &name) const;
};

// Read once, at the first use of a language.
const KnownWords &knownWords(const QString &language);
// The content of a definition file; false when it is damaged.
bool readDefinition(const QByteArray &file, KnownWords &words);
// Where the files of the user stand, which go before those of the program.
QString ownDefinitionFolder();

} // namespace chrono_text
