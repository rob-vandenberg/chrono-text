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

#include "function_list/function_definition.h"
#include "search/text_search.h"

#include <QByteArray>
#include <QDeadlineTimer>

#include <atomic>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// function_finder.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

class RegularExpression;

struct FoundFunction {
    QString name;
    QString className;  // empty: none
    text_search::Position place = 0;  // of the name
};

// Finds the functions of a text with the definition of its language. Not changed by a search: it can run in the background.
class FunctionFinder
{
public:
    explicit FunctionFinder(const FunctionDefinition &definition);
    ~FunctionFinder();

    // False when an expression is wrong.
    bool isValid() const;

    // In the order of the text. Throws text_search::TakesTooLong, also when `isUnwanted` becomes true.
    std::vector<FoundFunction> find(const QByteArray &text, const QDeadlineTimer &until, const std::atomic_bool *isUnwanted = nullptr) const;

private:
    struct Expressions;
    class Search;
    std::unique_ptr<Expressions> m_expressions;
};

} // namespace chrono_text
