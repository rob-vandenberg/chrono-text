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

#include "function_list/function_finder.h"

#include "search/regular_expression.h"

#include <algorithm>
#include <optional>
#include <utility>

// --- Version ------------------------------------------------------------
// function_finder.cpp 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

using text_search::Position;
using text_search::Range;
using Ranges = std::vector<Range>;

namespace {

std::unique_ptr<RegularExpression> compiled(const QString &expression)
{
    // Capitals don't count and a point is also a line break, unless the expression says so itself.
    return expression.isEmpty() ? nullptr : std::make_unique<RegularExpression>(expression, false, true);
}

using Names = std::vector<std::unique_ptr<RegularExpression>>;

Names compiled(const QStringList &expressions)
{
    Names names;
    for (const QString &each : expressions) {
        if (auto expression = compiled(each))
            names.push_back(std::move(expression));
    }
    return names;
}

struct CompiledFunction {
    explicit CompiledFunction(const FunctionDefinition::Function &function)
        : expression(compiled(function.expression))
        , names(compiled(function.names))
        , classNames(compiled(function.classNames))
    {
    }

    bool isValid() const
    {
        const auto isGood = [](const std::unique_ptr<RegularExpression> &each) { return each == nullptr || each->isValid(); };
        return isGood(expression) && std::all_of(names.begin(), names.end(), isGood) && std::all_of(classNames.begin(), classNames.end(), isGood);
    }

    std::unique_ptr<RegularExpression> expression;
    Names names;
    Names classNames;
};

// The range of a sorted list in which this place lies.
const Range *rangeAt(const Ranges &ranges, Position place)
{
    const auto after = std::upper_bound(ranges.begin(), ranges.end(), place, [](Position at, const Range &range) { return at < range.start; });
    if (after == ranges.begin())
        return nullptr;
    const Range &range = *std::prev(after);
    return place < range.end ? &range : nullptr;
}

// What of `whole` lies between the ranges of a sorted list.
Ranges between(const Range &whole, const Ranges &ranges)
{
    Ranges parts;
    Position from = whole.start;
    for (const Range &each : ranges) {
        if (each.end <= from)
            continue;
        if (each.start >= whole.end)
            break;
        if (each.start > from)
            parts.push_back({from, each.start});
        from = each.end;
    }
    if (from < whole.end)
        parts.push_back({from, whole.end});
    return parts;
}

} // namespace

struct FunctionFinder::Expressions {
    std::unique_ptr<RegularExpression> comment;
    std::optional<CompiledFunction> function;
    std::optional<CompiledFunction> classes;        // as a function: an expression and the names
    std::optional<CompiledFunction> classFunction;
    std::unique_ptr<RegularExpression> opening;
    std::unique_ptr<RegularExpression> openingOrClosing;
};

class FunctionFinder::Search
{
public:
    Search(const Expressions &expressions, const QByteArray &text, const QDeadlineTimer &until, const std::atomic_bool *isUnwanted)
        : m_expressions(expressions)
        , m_text{.bytes = text.constData(), .part = {0, text.size()}, .length = text.size()}
        , m_bytes(text)
        , m_until(until)
        , m_isUnwanted(isUnwanted)
    {
    }

    std::vector<FoundFunction> run()
    {
        const Range whole{0, m_text.length};
        if (m_expressions.comment != nullptr) {
            Ranges comments = all(*m_expressions.comment, whole);  // m_comments is still empty: none of them is left out
            m_comments = std::move(comments);
        }
        if (!m_expressions.classes.has_value()) {
            if (m_expressions.function.has_value()) {
                for (const Range &part : between(whole, m_comments))
                    findFunctions(*m_expressions.function, part, {});
            }
            return sorted();
        }
        const bool hasBoth = m_expressions.function.has_value();
        const std::vector<FoundClass> classes = findClasses(whole);
        Ranges covered;
        for (const FoundClass &each : classes) {
            covered.push_back(each.range);
            if (hasBoth) {
                // Classes in classes: their functions are theirs, not those of the class around them.
                Ranges inner;
                for (const FoundClass &inside : findClasses(each.inside)) {
                    inner.push_back(inside.range);
                    findClassFunctions(inside.inside, inside.name);
                }
                for (const Range &part : between(each.inside, inner))
                    findClassFunctions(part, each.name);
            } else {
                findClassFunctions(each.inside, each.name);
            }
        }
        if (hasBoth) {
            for (const Range &part : between(whole, covered))
                findFunctions(*m_expressions.function, part, {});
        }
        return sorted();
    }

private:
    struct FoundClass {
        Range range;
        Range inside;  // where its functions are
        QString name;
    };

    // The first match that holds something. The end of the range is the end of the text for it; what is before the range it can see.
    std::optional<Range> next(const RegularExpression &expression, const Range &range, bool isOnlyAtStart = false) const
    {
        // The expression looks at the time too, but only when one match takes long.
        if (m_until.hasExpired() || (m_isUnwanted != nullptr && *m_isUnwanted))
            throw text_search::TakesTooLong();
        const text_search::TextPart text{.bytes = m_text.bytes, .part = {0, range.end}, .length = range.end};
        for (Position from = range.start; from < range.end;) {
            const auto match = expression.find(text, {from, range.end}, {.mayBeEmptyAtStart = false, .isOnlyAtStart = isOnlyAtStart, .until = m_until}, nullptr, m_isUnwanted);
            if (!match.has_value())
                return std::nullopt;
            if (match->range.end > match->range.start)
                return match->range;
            from = std::max(match->range.start, from + 1);
        }
        return std::nullopt;
    }

    // Every match that doesn't begin in a comment.
    Ranges all(const RegularExpression &expression, const Range &range) const
    {
        Ranges found;
        for (Position from = range.start; from < range.end;) {
            const auto match = next(expression, {from, range.end});
            if (!match.has_value())
                break;
            if (const Range *comment = rangeAt(m_comments, match->start)) {
                from = std::max(comment->end, from + 1);
                continue;
            }
            found.push_back(*match);
            from = match->end;
        }
        return found;
    }

    // The name in a piece of the text: each expression searches in what the one before it found.
    std::optional<Range> nameIn(const Names &names, Range piece) const
    {
        for (const auto &each : names) {
            const auto match = next(*each, piece);
            if (!match.has_value())
                return std::nullopt;
            piece = *match;
        }
        return piece;
    }

    // On one line, as it shows in the list.
    QString textOf(const Range &range) const
    {
        return QString::fromUtf8(m_bytes.sliced(range.start, std::min<Position>(range.end - range.start, longestName))).simplified();
    }

    void findFunctions(const CompiledFunction &function, const Range &range, const QString &className)
    {
        if (function.expression == nullptr)
            return;
        for (const Range &piece : all(*function.expression, range)) {
            const auto name = nameIn(function.names, piece);
            if (!name.has_value())
                continue;
            FoundFunction found{.name = textOf(*name), .className = className, .place = name->start};
            if (found.name.isEmpty())
                continue;
            if (className.isEmpty() && !function.classNames.empty()) {
                if (const auto ownClass = nameIn(function.classNames, piece))
                    found.className = textOf(*ownClass);
            }
            m_found.push_back(std::move(found));
        }
    }

    void findClassFunctions(const Range &range, const QString &className)
    {
        if (m_expressions.classFunction.has_value())
            findFunctions(*m_expressions.classFunction, range, className);
    }

    std::vector<FoundClass> findClasses(const Range &range) const
    {
        std::vector<FoundClass> classes;
        const CompiledFunction &expressions = *m_expressions.classes;
        for (Position from = range.start; from < range.end && expressions.expression != nullptr;) {
            const auto match = next(*expressions.expression, {from, range.end});
            if (!match.has_value())
                break;
            if (const Range *comment = rangeAt(m_comments, match->start)) {
                from = std::max(comment->end, from + 1);
                continue;
            }
            FoundClass found{.range = *match, .inside = *match, .name = {}};
            if (m_expressions.openingOrClosing != nullptr) {
                found.range.end = closingOf({match->end, range.end});
                found.inside = {match->end, found.range.end};
            }
            if (const auto name = nameIn(expressions.names, *match))
                found.name = textOf(*name);
            from = std::max(found.range.end, from + 1);
            classes.push_back(std::move(found));
        }
        return classes;
    }

    // Behind the closing sign of an opening one that stands just before `range`; the end when there is none.
    Position closingOf(const Range &range) const
    {
        int open = 1;
        for (Position from = range.start; from < range.end;) {
            const auto sign = next(*m_expressions.openingOrClosing, {from, range.end});
            if (!sign.has_value())
                break;
            if (const Range *comment = rangeAt(m_comments, sign->start)) {
                from = std::max(comment->end, from + 1);
                continue;
            }
            open += next(*m_expressions.opening, *sign, true).has_value() ? 1 : -1;
            if (open == 0)
                return sign->end;
            from = std::max(sign->end, from + 1);
        }
        return range.end;
    }

    std::vector<FoundFunction> sorted()
    {
        std::stable_sort(m_found.begin(), m_found.end(), [](const FoundFunction &one, const FoundFunction &other) { return one.place < other.place; });
        return std::move(m_found);
    }

    static constexpr Position longestName = 1000;  // bytes; a longer one is cut off

    const Expressions &m_expressions;
    text_search::TextPart m_text;
    const QByteArray &m_bytes;
    QDeadlineTimer m_until;
    const std::atomic_bool *m_isUnwanted;
    Ranges m_comments;
    std::vector<FoundFunction> m_found;
};

FunctionFinder::FunctionFinder(const FunctionDefinition &definition)
    : m_expressions(std::make_unique<Expressions>())
{
    // A wrong one, as in the file of Fortran 77, only means that functions in comments are found too.
    if (auto comment = compiled(definition.comment); comment != nullptr && comment->isValid())
        m_expressions->comment = std::move(comment);
    if (definition.function.has_value())
        m_expressions->function.emplace(*definition.function);
    if (!definition.classes.has_value())
        return;
    const FunctionDefinition::Class &classes = *definition.classes;
    m_expressions->classes.emplace(FunctionDefinition::Function{.expression = classes.expression, .names = classes.names, .classNames = {}});
    if (classes.function.has_value())
        m_expressions->classFunction.emplace(*classes.function);
    if (!classes.opening.isEmpty() && !classes.closing.isEmpty()) {
        m_expressions->opening = compiled(classes.opening);
        m_expressions->openingOrClosing = compiled(QStringLiteral("(?:%1)|(?:%2)").arg(classes.opening, classes.closing));
    }
}

FunctionFinder::~FunctionFinder() = default;

bool FunctionFinder::isValid() const
{
    const auto isGood = [](const std::unique_ptr<RegularExpression> &each) { return each == nullptr || each->isValid(); };
    const auto isGoodFunction = [](const std::optional<CompiledFunction> &each) { return !each.has_value() || each->isValid(); };
    return isGood(m_expressions->opening) && isGood(m_expressions->openingOrClosing) && isGoodFunction(m_expressions->function)
        && isGoodFunction(m_expressions->classes) && isGoodFunction(m_expressions->classFunction);
}

std::vector<FoundFunction> FunctionFinder::find(const QByteArray &text, const QDeadlineTimer &until, const std::atomic_bool *isUnwanted) const
{
    return Search(*m_expressions, text, until, isUnwanted).run();
}

} // namespace chrono_text
