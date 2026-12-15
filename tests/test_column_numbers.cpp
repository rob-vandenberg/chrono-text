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

#include "documents/column_numbers.h"

#include <QtTest>

// --- Version ------------------------------------------------------------
// test_column_numbers.cpp 0.0.26

// --- Version history ----------------------------------------------------
// v0.0.26: Initial release

using namespace chrono_text::column_numbers;

namespace {

Sequence sequence(unsigned long long initial, unsigned long long increase, unsigned long long repeat = 0,
                  Leading leading = Leading::None, Format format = Format::Decimal, bool upperCase = false)
{
    Sequence result;
    result.initial = initial;
    result.increase = increase;
    result.repeat = repeat;
    result.leading = leading;
    result.format = format;
    result.upperCase = upperCase;
    return result;
}

} // namespace

class TestColumnNumbers : public QObject
{
    Q_OBJECT

private slots:
    void aFieldIsReadInItsFormat_data();
    void aFieldIsReadInItsFormat();
    void theBalloonNamesTheEntryAndTheRule_data();
    void theBalloonNamesTheEntryAndTheRule();
    void numbersGrowByTheIncrease();
    void eachNumberIsRepeated();
    void repeatZeroCountsAsOne();
    void anIncreaseOfZeroRepeatsTheInitialNumber();
    void emptyFieldsGiveZeros();
    void leadingZerosAndSpacesPadToTheWidestNumber();
    void hexHasLowerOrUpperCaseLetters();
    void octalAndBinaryCount();
    void oneNumberAndNoNumbers();
};

void TestColumnNumbers::aFieldIsReadInItsFormat_data()
{
    QTest::addColumn<QString>("field");
    QTest::addColumn<int>("format");
    QTest::addColumn<bool>("reads");
    QTest::addColumn<qulonglong>("number");
    const int dec = int(Format::Decimal), hex = int(Format::Hex), oct = int(Format::Octal), bin = int(Format::Binary);
    QTest::newRow("decimal") << "123" << dec << true << 123ULL;
    QTest::newRow("decimal leading zeros") << "007" << dec << true << 7ULL;
    QTest::newRow("empty decimal") << "" << dec << true << 0ULL;
    QTest::newRow("empty hex") << "" << hex << true << 0ULL;
    QTest::newRow("decimal with a letter") << "12a" << dec << false << 0ULL;
    QTest::newRow("decimal with a minus") << "-1" << dec << false << 0ULL;
    QTest::newRow("decimal with a space") << " 1" << dec << false << 0ULL;
    QTest::newRow("decimal with a point") << "1.5" << dec << false << 0ULL;
    QTest::newRow("decimal too large") << "99999999999999999999999" << dec << false << 0ULL;
    QTest::newRow("hex lower") << "ff" << hex << true << 255ULL;
    QTest::newRow("hex upper") << "1A" << hex << true << 26ULL;
    QTest::newRow("hex with g") << "1g" << hex << false << 0ULL;
    QTest::newRow("hex with 0x") << "0x1" << hex << false << 0ULL;
    QTest::newRow("octal") << "17" << oct << true << 15ULL;
    QTest::newRow("octal with 8") << "18" << oct << false << 0ULL;
    QTest::newRow("binary") << "101" << bin << true << 5ULL;
    QTest::newRow("binary with 2") << "102" << bin << false << 0ULL;
    QTest::newRow("arabic-indic digit") << QString::fromUtf8("١") << dec << false << 0ULL;
}

void TestColumnNumbers::aFieldIsReadInItsFormat()
{
    QFETCH(QString, field);
    QFETCH(int, format);
    QFETCH(bool, reads);
    QFETCH(qulonglong, number);
    const auto result = read(field, static_cast<Format>(format));
    QCOMPARE(result.has_value(), reads);
    if (reads)
        QCOMPARE(*result, number);
}

void TestColumnNumbers::theBalloonNamesTheEntryAndTheRule_data()
{
    QTest::addColumn<int>("format");
    QTest::addColumn<QString>("rule");
    QTest::newRow("decimal") << int(Format::Decimal) << "Decimal numbers only use 0-9!";
    QTest::newRow("hex") << int(Format::Hex) << "Hex numbers use 0-9, A-F!";
    QTest::newRow("octal") << int(Format::Octal) << "Oct numbers only use 0-7!";
    QTest::newRow("binary") << int(Format::Binary) << "Bin numbers only use 0-1!";
}

void TestColumnNumbers::theBalloonNamesTheEntryAndTheRule()
{
    QFETCH(int, format);
    QFETCH(QString, rule);
    QCOMPARE(invalidTitle(), QString("Invalid Numeric Entry"));
    QCOMPARE(invalidText("x9", static_cast<Format>(format)), "Entered string \"x9\":\n" + rule);
}

void TestColumnNumbers::numbersGrowByTheIncrease()
{
    QCOMPARE(numbers(sequence(1, 1), 5), QStringList({"1", "2", "3", "4", "5"}));
    QCOMPARE(numbers(sequence(0, 10), 3), QStringList({"0", "10", "20"}));
    QCOMPARE(numbers(sequence(100, 25), 3), QStringList({"100", "125", "150"}));
}

void TestColumnNumbers::eachNumberIsRepeated()
{
    QCOMPARE(numbers(sequence(1, 1, 2), 6), QStringList({"1", "1", "2", "2", "3", "3"}));
    QCOMPARE(numbers(sequence(5, 5, 3), 7), QStringList({"5", "5", "5", "10", "10", "10", "15"}));
}

void TestColumnNumbers::repeatZeroCountsAsOne()
{
    QCOMPARE(numbers(sequence(1, 1, 0), 3), numbers(sequence(1, 1, 1), 3));
}

void TestColumnNumbers::anIncreaseOfZeroRepeatsTheInitialNumber()
{
    QCOMPARE(numbers(sequence(7, 0), 3), QStringList({"7", "7", "7"}));
}

void TestColumnNumbers::emptyFieldsGiveZeros()
{
    const auto initial = read("", Format::Decimal);
    const auto increase = read("", Format::Decimal);
    const auto repeat = read("", Format::Decimal);
    QVERIFY(initial && increase && repeat);
    QCOMPARE(numbers(sequence(*initial, *increase, *repeat), 3), QStringList({"0", "0", "0"}));
}

void TestColumnNumbers::leadingZerosAndSpacesPadToTheWidestNumber()
{
    QCOMPARE(numbers(sequence(8, 1, 0, Leading::Zeros), 4), QStringList({"08", "09", "10", "11"}));
    QCOMPARE(numbers(sequence(8, 1, 0, Leading::Spaces), 4), QStringList({" 8", " 9", "10", "11"}));
    QCOMPARE(numbers(sequence(8, 1, 0, Leading::None), 4), QStringList({"8", "9", "10", "11"}));
    QCOMPARE(numbers(sequence(1, 50, 0, Leading::Zeros), 3), QStringList({"001", "051", "101"}));
    // All as wide as the widest, the first, when nothing grows.
    QCOMPARE(numbers(sequence(42, 0, 0, Leading::Zeros), 2), QStringList({"42", "42"}));
}

void TestColumnNumbers::hexHasLowerOrUpperCaseLetters()
{
    const QStringList lower = numbers(sequence(9, 1, 0, Leading::Zeros, Format::Hex, false), 8);
    QCOMPARE(lower, QStringList({"09", "0a", "0b", "0c", "0d", "0e", "0f", "10"}));
    const QStringList upper = numbers(sequence(0xfe, 1, 0, Leading::None, Format::Hex, true), 3);
    QCOMPARE(upper, QStringList({"FE", "FF", "100"}));
    QCOMPARE(numbers(sequence(0xfe, 1, 0, Leading::Spaces, Format::Hex, true), 3), QStringList({" FE", " FF", "100"}));
}

void TestColumnNumbers::octalAndBinaryCount()
{
    QCOMPARE(numbers(sequence(6, 1, 0, Leading::Zeros, Format::Octal), 3), QStringList({"06", "07", "10"}));
    QCOMPARE(numbers(sequence(1, 1, 0, Leading::Zeros, Format::Binary), 4), QStringList({"001", "010", "011", "100"}));
    QCOMPARE(numbers(sequence(1, 1, 2, Leading::None, Format::Binary), 4), QStringList({"1", "1", "10", "10"}));
}

void TestColumnNumbers::oneNumberAndNoNumbers()
{
    QCOMPARE(numbers(sequence(3, 1, 0, Leading::Zeros), 1), QStringList({"3"}));
    QVERIFY(numbers(sequence(3, 1), 0).isEmpty());
}

QTEST_MAIN(TestColumnNumbers)
#include "test_column_numbers.moc"
