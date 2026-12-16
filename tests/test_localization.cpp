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

#include "application_setup.h"
#include "shared/localization/c_localization.h"
#include "shared/sections_window/pages/c_localization_section.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTime>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_localization.cpp 0.2.98

// --- Version history ----------------------------------------------------
// v0.2.98: A program without the currency, and what is not shown keeps its values
// v0.0.35: Before and After stand in one row
// v0.0.33: Initial release

using Group = CLocalization::Group;

class TestLocalization : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();

    void theComputersSettingsAreRead();
    void theFormatsAreTheOnesOfTheRequirements();
    void theGroupsStandInTheirOrder();
    void aGroupThatFollowsIsGreyedAndStartsFromTheComputersValues();
    void everyChangeShowsInTheExampleAndIsUsedAtOnce();
    void onlyTheThousandsSeparatorMayBeEmpty();
    void revertAndRestoreDefaults();
    void theSettingsAreKeptForTheNextStart();
    void aChangeOfTheComputersSettingsIsNoChangeOfTheUser();
    void theCurrencyIsAChoiceOfTheProgram();
    void whatIsNotShownKeepsItsValues();

private:
    void open(const QList<Group> &groups = {Group::Temperature, Group::Date, Group::Time, Group::Numbers, Group::FirstDay, Group::Measurement}, bool hasCurrency = true);
    void unfollow(Group group) const { m_section->followSystem(group)->click(); }
    QString example(Group group) const { return m_section->example(group)->text(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<CLocalizationSection> m_section;
    std::unique_ptr<CLocalization> m_used;
};

void TestLocalization::init()
{
    m_section.reset();
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    open();
}

void TestLocalization::open(const QList<Group> &groups, bool hasCurrency)
{
    m_used.reset();
    m_section = std::make_unique<CLocalizationSection>(CLocalizationSection::Shown{groups, hasCurrency}, *m_settings, [this](const CLocalization &used) { m_used = std::make_unique<CLocalization>(used); });
}

void TestLocalization::theComputersSettingsAreRead()
{
    const auto us = CLocalization::valuesOf(QLocale("en_US"));
    QCOMPARE(us.dateOrder, CLocalization::DateOrder::MonthDayYear);
    QCOMPARE(us.dateSeparator, QString("/"));
    QVERIFY(!us.is24Hour);
    QCOMPARE(us.thousands, QString(","));
    QCOMPARE(us.decimal, QString("."));
    QCOMPARE(us.currency, QString("$"));
    QVERIFY(us.currencyBefore && !us.currencySpace);
    QCOMPARE(us.firstDay, Qt::Sunday);
    QVERIFY(!us.isMetric);
    QCOMPARE(us.temperature, CLocalization::TemperatureUnit::Fahrenheit);
    const auto german = CLocalization::valuesOf(QLocale("de_DE"));
    QCOMPARE(german.dateOrder, CLocalization::DateOrder::DayMonthYear);
    QCOMPARE(german.dateSeparator, QString("."));
    QVERIFY(german.is24Hour);
    QCOMPARE(german.decimal, QString(","));
    QCOMPARE(german.currency, QString::fromUtf8("\u20ac"));
    QVERIFY(!german.currencyBefore && german.currencySpace);
    QCOMPARE(german.firstDay, Qt::Monday);
    QVERIFY(german.isMetric);
    QCOMPARE(CLocalization::valuesOf(QLocale("sv_SE")).dateOrder, CLocalization::DateOrder::YearMonthDay);
}

void TestLocalization::theFormatsAreTheOnesOfTheRequirements()
{
    CLocalization local(QLocale("en_US"));
    QCOMPARE(local.time(QTime(14, 30)), QString("2:30 PM"));
    QCOMPARE(local.time(QTime(0, 5)), QString("12:05 AM"));
    QCOMPARE(local.distance(10), QString("6.2 mi"));
    QCOMPARE(local.weight(5), QString("11 lb"));
    QCOMPARE(local.temperature(21), QString::fromUtf8("70 \u00b0F"));
    QCOMPARE(local.number(-1234.5, 1), QString("-1,234.5"));
    QCOMPARE(local.number(999, 0), QString("999"));
    for (const Group group : {Group::Date, Group::Time, Group::Numbers, Group::Measurement})
        local.setFollowsSystem(group, false);
    local.setValues({.dateOrder = CLocalization::DateOrder::DayMonthYear, .dateSeparator = "-", .is24Hour = true, .thousands = ".", .decimal = ",",
                     .currency = "$", .currencyBefore = true, .currencySpace = true, .firstDay = Qt::Monday, .isMetric = true,
                     .temperature = CLocalization::TemperatureUnit::Kelvin});
    QCOMPARE(local.date(QDate(2026, 4, 25)), QString("25-04-2026"));
    QCOMPARE(local.time(QTime(14, 30)), QString("14:30"));
    QCOMPARE(local.money(1000000), QString("$ 1.000.000,00"));
    QCOMPARE(local.distance(10) + ", " + local.weight(5), QString("10 km, 5 kg"));
    QCOMPARE(local.temperature(21), QString("294 K"));
    QCOMPARE(local.values().firstDay, Qt::Sunday);  // still follows the computer
}

void TestLocalization::theGroupsStandInTheirOrder()
{
    QCOMPARE(m_section->title(), QString("Localization"));
    QStringList headings;
    for (int group = 0; group < m_section->groupCount(); ++group)
        headings << m_section->groupHeading(group)->text();
    QCOMPARE(headings, QStringList({"Date", "Time", "Numbers", "First day of the week", "Measurement system", "Temperature"}));
    QVERIFY(m_section->example(Group::FirstDay) == nullptr);
    QVERIFY(m_section->followSystem(Group::Temperature) == nullptr);  // the computer does not supply it
    QVERIFY(m_section->followSystem(Group::Date)->isChecked());
    QVERIFY(!m_section->hasChanges());
    // Only the groups a program uses.
    open({Group::Numbers, Group::Date});
    QCOMPARE(m_section->groupCount(), 2);
    QCOMPARE(m_section->groupHeading(0)->text(), QString("Date"));
    QVERIFY(m_section->clock() == nullptr);
}

void TestLocalization::aGroupThatFollowsIsGreyedAndStartsFromTheComputersValues()
{
    const auto computer = CLocalization::valuesOf(QLocale::system());
    QVERIFY(!m_section->dateSeparator()->isEnabled());
    QCOMPARE(m_section->dateSeparator()->text(), computer.dateSeparator);
    unfollow(Group::Date);
    QVERIFY(m_section->dateSeparator()->isEnabled());
    QCOMPARE(m_section->dateSeparator()->text(), computer.dateSeparator);
    QVERIFY(m_section->hasChanges());
    m_section->dateSeparator()->selectAll();
    QTest::keyClicks(m_section->dateSeparator(), "#");
    QCOMPARE(m_section->localization().values().dateSeparator, QString("#"));
    m_section->followSystem(Group::Date)->click();
    QCOMPARE(m_section->dateSeparator()->text(), computer.dateSeparator);
    QVERIFY(!m_section->hasChanges());
}

void TestLocalization::everyChangeShowsInTheExampleAndIsUsedAtOnce()
{
    for (const Group group : {Group::Date, Group::Time, Group::Numbers, Group::FirstDay, Group::Measurement})
        unfollow(group);
    m_section->dateOrder()->setCurrentIndex(2);
    emit m_section->dateOrder()->activated(2);
    m_section->dateSeparator()->selectAll();
    QTest::keyClicks(m_section->dateSeparator(), ".");
    QCOMPARE(example(Group::Date), QString("Example: 2026.04.25"));
    m_section->clock()->button(12)->click();
    QCOMPARE(example(Group::Time), QString("Example: 2:30 PM"));
    m_section->clock()->button(24)->click();
    QCOMPARE(example(Group::Time), QString("Example: 14:30"));
    const auto type = [](QLineEdit *field, const char *text) {
        field->selectAll();
        QTest::keyClicks(field, text);
    };
    type(m_section->thousandsSeparator(), ".");
    type(m_section->decimalSeparator(), ",");
    type(m_section->currency(), "EUR");
    // Before and After stand next to each other, level; the clock's two stay under each other.
    m_section->resize(m_section->sizeHint());
    m_section->show();
    const QAbstractButton *before = m_section->currencyPosition()->button(0);
    const QAbstractButton *after = m_section->currencyPosition()->button(1);
    QCOMPARE(before->y(), after->y());
    QVERIFY(after->x() > before->geometry().right());
    QVERIFY(m_section->clock()->button(24)->y() > m_section->clock()->button(12)->geometry().bottom());
    m_section->currencyPosition()->button(1)->click();
    if (!m_section->currencySpace()->isChecked())
        m_section->currencySpace()->click();
    QCOMPARE(example(Group::Numbers), QString("Example: 1.000.000,00   1.000.000,00 EUR"));
    m_section->currencyPosition()->button(0)->click();
    m_section->currencySpace()->click();
    QCOMPARE(example(Group::Numbers), QString("Example: 1.000.000,00   EUR1.000.000,00"));
    m_section->firstDay()->button(Qt::Saturday)->click();
    m_section->measurement()->button(1)->click();
    QCOMPARE(example(Group::Measurement), QString("Example: 6,2 mi, 11 lb"));
    m_section->temperature()->button(2)->click();
    QCOMPARE(example(Group::Temperature), QString("Example: 294 K"));
    QVERIFY(m_used != nullptr && *m_used == m_section->localization());
    QCOMPARE(m_used->values().firstDay, Qt::Saturday);
}

void TestLocalization::onlyTheThousandsSeparatorMayBeEmpty()
{
    unfollow(Group::Numbers);
    const auto empty = [](QLineEdit *field) {
        field->selectAll();
        QTest::keyClick(field, Qt::Key_Delete);
        emit field->editingFinished();
    };
    const QString decimal = m_section->decimalSeparator()->text();
    empty(m_section->decimalSeparator());
    QCOMPARE(m_section->decimalSeparator()->text(), decimal);
    empty(m_section->thousandsSeparator());
    QCOMPARE(m_section->thousandsSeparator()->text(), QString());
    QVERIFY(example(Group::Numbers).startsWith("Example: 1000000"));
}

void TestLocalization::revertAndRestoreDefaults()
{
    const int unit = m_section->temperature()->checkedId();
    unfollow(Group::Time);
    m_section->temperature()->button(2)->click();
    m_section->save();
    QVERIFY(!m_section->hasChanges());
    unfollow(Group::Date);
    m_section->temperature()->button(0)->click();
    m_section->revert();
    QVERIFY(m_section->followSystem(Group::Date)->isChecked());
    QVERIFY(!m_section->followSystem(Group::Time)->isChecked());
    QCOMPARE(m_section->temperature()->checkedId(), 2);
    m_section->restoreDefaults();
    QVERIFY(m_section->followSystem(Group::Time)->isChecked());
    QCOMPARE(m_section->temperature()->checkedId(), unit);
    QVERIFY(m_section->hasChanges());
}

void TestLocalization::theSettingsAreKeptForTheNextStart()
{
    unfollow(Group::Numbers);
    m_section->thousandsSeparator()->clear();
    emit m_section->thousandsSeparator()->textEdited(QString());
    m_section->currency()->selectAll();
    QTest::keyClicks(m_section->currency(), "kr");
    m_section->temperature()->button(2)->click();
    m_section->save();
    open();
    QVERIFY(!m_section->hasChanges());
    QVERIFY(!m_section->followSystem(Group::Numbers)->isChecked());
    QVERIFY(m_section->followSystem(Group::Date)->isChecked());
    QCOMPARE(m_section->thousandsSeparator()->text(), QString());
    QCOMPARE(m_section->currency()->text(), QString("kr"));
    QCOMPARE(m_section->temperature()->checkedId(), 2);
    QVERIFY(!m_settings->contains("localization/date-separator"));
}

void TestLocalization::aChangeOfTheComputersSettingsIsNoChangeOfTheUser()
{
    CLocalization local(QLocale("en_US"));
    local.setFollowsSystem(Group::Time, false);
    local.takeSystem(QLocale("de_DE"));
    QCOMPARE(local.date(QDate(2026, 4, 25)), QString("25.04.2026"));
    QVERIFY(!local.values().is24Hour);  // the user's own
    QEvent change(QEvent::LocaleChange);
    QCoreApplication::sendEvent(m_section.get(), &change);
    QVERIFY(!m_section->hasChanges());
}

void TestLocalization::theCurrencyIsAChoiceOfTheProgram()
{
    open({Group::Date, Group::Time, Group::Numbers}, false);
    QCOMPARE(m_section->groupCount(), 3);
    QVERIFY(m_section->currency() == nullptr && m_section->currencyPosition() == nullptr && m_section->currencySpace() == nullptr);
    unfollow(Group::Numbers);
    m_section->thousandsSeparator()->selectAll();
    QTest::keyClicks(m_section->thousandsSeparator(), "_");
    m_section->decimalSeparator()->selectAll();
    QTest::keyClicks(m_section->decimalSeparator(), ",");
    QCOMPARE(example(Group::Numbers), QString("Example: 1_000_000,00"));
    QStringList words;
    for (const QLabel *label : m_section->findChildren<QLabel *>())
        words << label->text();
    QVERIFY(words.contains("Decimal separator"));
    QVERIFY(words.filter("Currency").isEmpty());
}

void TestLocalization::whatIsNotShownKeepsItsValues()
{
    // All of it was the user's own in a version that showed everything.
    for (const Group group : {Group::Numbers, Group::FirstDay, Group::Measurement})
        unfollow(group);
    m_section->currency()->selectAll();
    QTest::keyClicks(m_section->currency(), "kr");
    m_section->firstDay()->button(Qt::Saturday)->click();
    m_section->measurement()->button(1)->click();
    m_section->temperature()->button(2)->click();
    m_section->save();

    open({Group::Date, Group::Time, Group::Numbers}, false);
    unfollow(Group::Time);
    m_section->save();
    const auto isKept = [this] {
        return m_settings->value("localization/currency").toString() == "kr" && m_settings->value("localization/first-day").toInt() == Qt::Saturday
               && !m_settings->value("localization/metric").toBool() && m_settings->value("localization/temperature").toString() == "K";
    };
    QVERIFY(isKept());
    m_section->restoreDefaults();
    QVERIFY(m_section->followSystem(Group::Time)->isChecked() && m_section->followSystem(Group::Numbers)->isChecked());
    m_section->save();
    QVERIFY(isKept());
    QVERIFY(!m_settings->contains("localization/24-hour-clock"));
    QVERIFY(!m_settings->contains("localization/thousands-separator"));
}

QTEST_MAIN(TestLocalization)
#include "test_localization.moc"
