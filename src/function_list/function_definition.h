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

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// function_definition.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

// What a definition file of Function List says about a language: the expressions that find its functions and classes.
struct FunctionDefinition {
    struct Function {
        QString expression;
        QStringList names;       // each is searched in what the one before it found; the last one finds the name
        QStringList classNames;  // the same, for the class a function says it belongs to
    };
    struct Class {
        QString expression;
        QString opening;  // with both, the class goes on to the closing sign that belongs to the first opening one
        QString closing;
        QStringList names;
        std::optional<Function> function;
    };

    QString comment;
    std::optional<Function> function;  // outside the classes
    std::optional<Class> classes;

    // Nothing for a file that is damaged or says nothing.
    static std::optional<FunctionDefinition> read(const QByteArray &file);
    // Of a language by its name in langs.xml: the user's own file in the settings folder, else ours. Nothing when there is none.
    static std::optional<FunctionDefinition> ofLanguage(const QString &language);
    // Where the user's own files are.
    static QString ownFolder();
};

} // namespace chrono_text
