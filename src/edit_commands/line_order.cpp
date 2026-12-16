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

#include "edit_commands/line_order.h"

#include "edit_commands/line_block.h"

#include <QByteArrayView>
#include <QCollator>
#include <QLocale>
#include <QRandomGenerator>
#include <QString>

#include <algorithm>
#include <numeric>
#include <vector>

// --- Version ------------------------------------------------------------
// line_order.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace line_order {

namespace {

using Order = std::vector<std::ptrdiff_t>;

bool isDigit(char character)
{
    return character >= '0' && character <= '9';
}

bool isBlank(char character)
{
    return character == ' ' || character == '\t';
}

Order orderOf(const LineBlock &block)
{
    Order order(block.lines().size());
    std::iota(order.begin(), order.end(), 0);
    return order;
}

struct Number {
    bool isNegative = false;
    QByteArrayView whole;     // without zeros in front
    QByteArrayView fraction;  // without zeros at the end
};

int sizeFirst(QByteArrayView a, QByteArrayView b)
{
    return a.size() != b.size() ? (a.size() < b.size() ? -1 : 1) : a.compare(b);
}

int compareNumbers(const Number &a, const Number &b)
{
    const auto isBelowZero = [](const Number &number) { return number.isNegative && !(number.whole.isEmpty() && number.fraction.isEmpty()); };
    if (isBelowZero(a) != isBelowZero(b))
        return isBelowZero(a) ? -1 : 1;
    const int whole = sizeFirst(a.whole, b.whole);
    const int result = whole != 0 ? whole : a.fraction.compare(b.fraction);
    return isBelowZero(a) ? -result : result;
}

// The digits from `place` on, which moves behind them.
QByteArrayView digitsAt(QByteArrayView text, qsizetype &place)
{
    const qsizetype start = place;
    while (place < text.size() && isDigit(text[place]))
        ++place;
    return text.sliced(start, place - start);
}

QByteArrayView withoutZeros(QByteArrayView digits)
{
    while (!digits.isEmpty() && digits.front() == '0')
        digits = digits.sliced(1);
    return digits;
}

// A minus belongs to a number at the start of the line or behind a blank: "file-2" holds the number 2.
bool hasNumberAt(QByteArrayView text, qsizetype place)
{
    if (isDigit(text[place]))
        return true;
    return text[place] == '-' && place + 1 < text.size() && isDigit(text[place + 1]) && (place == 0 || isBlank(text[place - 1]));
}

int compareWithNumbers(QByteArrayView a, QByteArrayView b)
{
    qsizetype inA = 0;
    qsizetype inB = 0;
    while (inA < a.size() && inB < b.size()) {
        const bool isNumberA = hasNumberAt(a, inA);
        const bool isNumberB = hasNumberAt(b, inB);
        if (isNumberA && isNumberB) {
            const auto take = [](QByteArrayView text, qsizetype &place) {
                Number number;
                number.isNegative = text[place] == '-';
                place += number.isNegative ? 1 : 0;
                number.whole = withoutZeros(digitsAt(text, place));
                return number;
            };
            const Number numberA = take(a, inA);
            const Number numberB = take(b, inB);
            if (const int result = compareNumbers(numberA, numberB); result != 0)
                return result;
            continue;
        }
        // Among the other characters every number stands where the digits do.
        const auto characterA = static_cast<unsigned char>(isNumberA ? '0' : a[inA]);
        const auto characterB = static_cast<unsigned char>(isNumberB ? '0' : b[inB]);
        if (characterA != characterB)
            return characterA < characterB ? -1 : 1;
        ++inA;
        ++inB;
    }
    return static_cast<int>(inA < a.size()) - static_cast<int>(inB < b.size());
}

struct StartNumber {
    bool isEmpty = false;
    bool isNumber = false;
    Number number;
};

StartNumber startNumberOf(QByteArrayView text, char separator)
{
    StartNumber found;
    qsizetype place = 0;
    while (place < text.size() && isBlank(text[place]))
        ++place;
    if (place == text.size()) {
        found.isEmpty = true;
        return found;
    }
    if (text[place] == '-' || text[place] == '+') {
        found.number.isNegative = text[place] == '-';
        ++place;
    }
    const QByteArrayView whole = digitsAt(text, place);
    QByteArrayView fraction;
    if (place + 1 < text.size() && text[place] == separator && isDigit(text[place + 1])) {
        ++place;
        fraction = digitsAt(text, place);
    }
    found.isNumber = !whole.isEmpty() || !fraction.isEmpty();
    found.number.whole = withoutZeros(whole);
    while (!fraction.isEmpty() && fraction.back() == '0')
        fraction.chop(1);
    found.number.fraction = fraction;
    return found;
}

qsizetype lengthOf(const QByteArray &text)
{
    constexpr unsigned char kind = 0xC0;
    constexpr unsigned char following = 0x80;
    return std::count_if(text.begin(), text.end(), [](char byte) { return (static_cast<unsigned char>(byte) & kind) != following; });
}

// `compare` gives below, zero or above, for the keys of two lines.
template <typename Keys, typename Compare>
void sortBy(Order &order, const Keys &keys, bool isDescending, const Compare &compare)
{
    std::stable_sort(order.begin(), order.end(), [&](std::ptrdiff_t a, std::ptrdiff_t b) {
        const int result = compare(keys[static_cast<std::size_t>(a)], keys[static_cast<std::size_t>(b)]);
        return isDescending ? result > 0 : result < 0;
    });
}

} // namespace

std::optional<std::ptrdiff_t> sort(ScintillaEditBase *area, By by, bool isDescending)
{
    auto block = LineBlock::ofColumns(area);
    if (!block)
        block = LineBlock::of(area, LineBlock::Scope::WholeText);
    if (!block || block->lines().size() < 2)
        return std::nullopt;
    std::vector<QByteArray> texts = block->columns();
    if (texts.empty()) {
        texts.reserve(block->lines().size());
        for (const LineBlock::Line &line : block->lines())
            texts.push_back(line.text);
    }
    Order order = orderOf(*block);
    const auto byBytes = [](const QByteArray &a, const QByteArray &b) { return a.compare(b); };
    switch (by) {
    case By::Character:
        sortBy(order, texts, isDescending, byBytes);
        break;
    case By::CharacterIgnoringCase:
        for (QByteArray &text : texts)
            text = QString::fromUtf8(text).toCaseFolded().toUtf8();
        sortBy(order, texts, isDescending, byBytes);
        break;
    case By::Locale: {
        const QCollator collator(QLocale::system().collation());
        std::vector<QCollatorSortKey> keys;
        keys.reserve(texts.size());
        for (const QByteArray &text : texts)
            keys.push_back(collator.sortKey(QString::fromUtf8(text)));
        sortBy(order, keys, isDescending, [](const QCollatorSortKey &a, const QCollatorSortKey &b) { return a.compare(b); });
        break;
    }
    case By::Integers:
        sortBy(order, texts, isDescending, [](const QByteArray &a, const QByteArray &b) { return compareWithNumbers(a, b); });
        break;
    case By::DecimalComma:
    case By::DecimalDot: {
        std::vector<StartNumber> numbers;
        numbers.reserve(texts.size());
        for (const QByteArray &text : texts) {
            numbers.push_back(startNumberOf(text, by == By::DecimalComma ? ',' : '.'));
            if (!numbers.back().isEmpty && !numbers.back().isNumber)
                return block->first() + static_cast<std::ptrdiff_t>(numbers.size());
        }
        sortBy(order, numbers, isDescending, [isDescending](const StartNumber &a, const StartNumber &b) {
            if (a.isEmpty != b.isEmpty)
                return a.isEmpty != isDescending ? -1 : 1;  // they come first in both directions
            return compareNumbers(a.number, b.number);
        });
        break;
    }
    case By::Length: {
        std::vector<qsizetype> lengths;
        lengths.reserve(texts.size());
        for (const QByteArray &text : texts)
            lengths.push_back(lengthOf(text));
        sortBy(order, lengths, isDescending, [](qsizetype a, qsizetype b) { return a < b ? -1 : a > b ? 1 : 0; });
        break;
    }
    }
    block->reorder(order);
    return std::nullopt;
}

void reverse(ScintillaEditBase *area)
{
    const auto block = LineBlock::of(area, LineBlock::Scope::WholeText);
    if (!block)
        return;
    Order order = orderOf(*block);
    std::reverse(order.begin(), order.end());
    block->reorder(order);
}

void randomize(ScintillaEditBase *area)
{
    const auto block = LineBlock::of(area, LineBlock::Scope::WholeText);
    if (!block)
        return;
    Order order = orderOf(*block);
    std::shuffle(order.begin(), order.end(), *QRandomGenerator::global());
    block->reorder(order);
}

} // namespace line_order

} // namespace chrono_text
