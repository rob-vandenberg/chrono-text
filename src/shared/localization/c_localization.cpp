// SPDX-License-Identifier: AGPL-3.0-only
//
// CLocalization, how every Chrono program writes dates, times, numbers and measurements.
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

#include "shared/localization/c_localization.h"

#include <QCoreApplication>
#include <QDate>
#include <QSettings>
#include <QTime>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// c_localization.cpp 0.0.33

// --- Version history ----------------------------------------------------
// v0.0.33: Initial release

namespace {

constexpr int halfDay = 12;
constexpr int moneyDecimals = 2;
constexpr int digitsInAGroup = 3;
constexpr double milesInAKilometre = 0.621371;
constexpr double poundsInAKilogram = 2.204623;

const CLocalization::Group allGroups[] = {CLocalization::Group::Date,     CLocalization::Group::Time,
                                          CLocalization::Group::Numbers,  CLocalization::Group::FirstDay,
                                          CLocalization::Group::Measurement, CLocalization::Group::Temperature};

QString key(const char *name)
{
    return QStringLiteral("localization/") + QLatin1String(name);
}

const char *followKey(CLocalization::Group group)
{
    switch (group) {
    case CLocalization::Group::Date:
        return "date-follows-system";
    case CLocalization::Group::Time:
        return "time-follows-system";
    case CLocalization::Group::Numbers:
        return "numbers-follow-system";
    case CLocalization::Group::FirstDay:
        return "first-day-follows-system";
    case CLocalization::Group::Measurement:
        return "measurement-follows-system";
    case CLocalization::Group::Temperature:
        break;
    }
    return "temperature-follows-system";
}

// A date format without the words between quotes.
QString withoutQuotes(const QString &format)
{
    QString left;
    bool quoted = false;
    for (const QChar each : format) {
        if (each == QLatin1Char('\''))
            quoted = !quoted;
        else if (!quoted)
            left += each;
    }
    return left;
}

} // namespace

CLocalization::CLocalization(const QLocale &computer)
    : m_values(valuesOf(computer))
{
    for (const Group group : allGroups) {
        if (isSupplied(group))
            m_following.insert(static_cast<int>(group));
    }
}

CLocalization::Values CLocalization::valuesOf(const QLocale &computer)
{
    Values values;
    const QString date = withoutQuotes(computer.dateFormat(QLocale::ShortFormat));
    const qsizetype day = date.indexOf(QLatin1Char('d'));
    const qsizetype month = date.indexOf(QLatin1Char('M'));
    const qsizetype year = date.indexOf(QLatin1Char('y'));
    if (year >= 0 && year < month && year < day)
        values.dateOrder = DateOrder::YearMonthDay;
    else if (month >= 0 && month < day)
        values.dateOrder = DateOrder::MonthDayYear;
    // What stands between the first two parts.
    const auto isPart = [](QChar each) { return each == QLatin1Char('d') || each == QLatin1Char('M') || each == QLatin1Char('y'); };
    const auto from = std::find_if_not(std::find_if(date.cbegin(), date.cend(), isPart), date.cend(), isPart);
    const auto to = std::find_if(from, date.cend(), isPart);
    if (from != to)
        values.dateSeparator = QString(from, to - from);
    values.is24Hour = !withoutQuotes(computer.timeFormat(QLocale::ShortFormat)).contains(QLatin1Char('a'), Qt::CaseInsensitive);
    values.thousands = computer.groupSeparator();
    values.decimal = computer.decimalPoint();
    if (const QString symbol = computer.currencySymbol(); !symbol.isEmpty())
        values.currency = symbol;
    const QString money = computer.toCurrencyString(1.0);
    const qsizetype symbol = money.indexOf(values.currency);
    const qsizetype digit = money.indexOf(computer.toString(1));
    if (symbol >= 0 && digit >= 0) {
        values.currencyBefore = symbol < digit;
        values.currencySpace = std::any_of(money.cbegin(), money.cend(), [](QChar each) { return each.isSpace(); });
    }
    const Qt::DayOfWeek first = computer.firstDayOfWeek();
    values.firstDay = first == Qt::Saturday || first == Qt::Sunday ? first : Qt::Monday;
    values.isMetric = computer.measurementSystem() == QLocale::MetricSystem;
    values.temperature = computer.measurementSystem() == QLocale::ImperialUSSystem ? TemperatureUnit::Fahrenheit : TemperatureUnit::Celsius;
    return values;
}

bool CLocalization::isSupplied(Group group)
{
    return group != Group::Temperature;
}

bool CLocalization::followsSystem(Group group) const
{
    return m_following.contains(static_cast<int>(group));
}

void CLocalization::setFollowsSystem(Group group, bool follows, const QLocale &computer)
{
    if (!follows || !isSupplied(group)) {
        m_following.remove(static_cast<int>(group));
        return;
    }
    m_following.insert(static_cast<int>(group));
    copy(group, valuesOf(computer), m_values);
}

void CLocalization::setValues(const Values &values)
{
    for (const Group group : allGroups) {
        if (!followsSystem(group))
            copy(group, values, m_values);
    }
}

void CLocalization::takeSystem(const QLocale &computer)
{
    const Values values = valuesOf(computer);
    for (const Group group : allGroups) {
        if (followsSystem(group))
            copy(group, values, m_values);
    }
}

void CLocalization::read(const QSettings &settings)
{
    const auto text = [&settings](const char *name, QString &into, bool mayBeEmpty) {
        const QString kept = settings.value(key(name), into).toString();
        if (mayBeEmpty || !kept.isEmpty())
            into = kept;
    };
    const auto yesNo = [&settings](const char *name, bool &into) { into = settings.value(key(name), into).toBool(); };
    for (const Group group : allGroups) {
        if (isSupplied(group) && !settings.value(key(followKey(group)), true).toBool())
            m_following.remove(static_cast<int>(group));
    }
    Values own = m_values;
    const QString order = settings.value(key("date-order")).toString();
    if (order == QLatin1String("DMY"))
        own.dateOrder = DateOrder::DayMonthYear;
    else if (order == QLatin1String("MDY"))
        own.dateOrder = DateOrder::MonthDayYear;
    else if (order == QLatin1String("YMD"))
        own.dateOrder = DateOrder::YearMonthDay;
    text("date-separator", own.dateSeparator, false);
    yesNo("24-hour-clock", own.is24Hour);
    text("thousands-separator", own.thousands, true);
    text("decimal-separator", own.decimal, false);
    text("currency", own.currency, false);
    yesNo("currency-before", own.currencyBefore);
    yesNo("currency-space", own.currencySpace);
    const int day = settings.value(key("first-day"), static_cast<int>(own.firstDay)).toInt();
    if (day == Qt::Saturday || day == Qt::Sunday || day == Qt::Monday)
        own.firstDay = static_cast<Qt::DayOfWeek>(day);
    yesNo("metric", own.isMetric);
    const QString unit = settings.value(key("temperature")).toString();
    if (unit == QLatin1String("C"))
        own.temperature = TemperatureUnit::Celsius;
    else if (unit == QLatin1String("F"))
        own.temperature = TemperatureUnit::Fahrenheit;
    else if (unit == QLatin1String("K"))
        own.temperature = TemperatureUnit::Kelvin;
    setValues(own);
}

void CLocalization::write(QSettings &settings) const
{
    // Nothing is kept of a group that follows the computer.
    settings.remove(QStringLiteral("localization"));
    for (const Group group : allGroups) {
        if (followsSystem(group))
            continue;
        if (isSupplied(group))
            settings.setValue(key(followKey(group)), false);
        switch (group) {
        case Group::Date: {
            const char *order = m_values.dateOrder == DateOrder::DayMonthYear ? "DMY" : m_values.dateOrder == DateOrder::MonthDayYear ? "MDY" : "YMD";
            settings.setValue(key("date-order"), QString::fromLatin1(order));
            settings.setValue(key("date-separator"), m_values.dateSeparator);
            break;
        }
        case Group::Time:
            settings.setValue(key("24-hour-clock"), m_values.is24Hour);
            break;
        case Group::Numbers:
            settings.setValue(key("thousands-separator"), m_values.thousands);
            settings.setValue(key("decimal-separator"), m_values.decimal);
            settings.setValue(key("currency"), m_values.currency);
            settings.setValue(key("currency-before"), m_values.currencyBefore);
            settings.setValue(key("currency-space"), m_values.currencySpace);
            break;
        case Group::FirstDay:
            settings.setValue(key("first-day"), static_cast<int>(m_values.firstDay));
            break;
        case Group::Measurement:
            settings.setValue(key("metric"), m_values.isMetric);
            break;
        case Group::Temperature: {
            const char *unit = m_values.temperature == TemperatureUnit::Celsius ? "C" : m_values.temperature == TemperatureUnit::Fahrenheit ? "F" : "K";
            settings.setValue(key("temperature"), QString::fromLatin1(unit));
            break;
        }
        }
    }
}

QString CLocalization::date(const QDate &date) const
{
    const QString day = date.toString(QStringLiteral("dd"));
    const QString month = date.toString(QStringLiteral("MM"));
    const QString year = date.toString(QStringLiteral("yyyy"));
    switch (m_values.dateOrder) {
    case DateOrder::DayMonthYear:
        return day + m_values.dateSeparator + month + m_values.dateSeparator + year;
    case DateOrder::MonthDayYear:
        return month + m_values.dateSeparator + day + m_values.dateSeparator + year;
    case DateOrder::YearMonthDay:
        break;
    }
    return year + m_values.dateSeparator + month + m_values.dateSeparator + day;
}

QString CLocalization::time(const QTime &time) const
{
    const QString minutes = QStringLiteral("%1").arg(time.minute(), 2, 10, QLatin1Char('0'));
    if (m_values.is24Hour)
        return QStringLiteral("%1:%2").arg(time.hour(), 2, 10, QLatin1Char('0')).arg(minutes);
    const int hour = time.hour() % halfDay == 0 ? halfDay : time.hour() % halfDay;
    const QString half = time.hour() < halfDay ? QCoreApplication::translate("CLocalization", "AM") : QCoreApplication::translate("CLocalization", "PM");
    return QStringLiteral("%1:%2 %3").arg(hour).arg(minutes, half);
}

QString CLocalization::number(double number, int decimals) const
{
    const QString plain = QString::number(std::abs(number), 'f', decimals);
    const qsizetype point = plain.indexOf(QLatin1Char('.'));
    const QString whole = point < 0 ? plain : plain.left(point);
    QString grouped;
    for (qsizetype place = 0; place < whole.size(); ++place) {
        if (place > 0 && (whole.size() - place) % digitsInAGroup == 0)
            grouped += m_values.thousands;
        grouped += whole[place];
    }
    if (point >= 0)
        grouped += m_values.decimal + plain.mid(point + 1);
    const bool isZero = std::all_of(plain.cbegin(), plain.cend(), [](QChar each) { return each == QLatin1Char('0') || each == QLatin1Char('.'); });
    return number < 0 && !isZero ? QLatin1Char('-') + grouped : grouped;
}

QString CLocalization::money(double amount) const
{
    const QString space = m_values.currencySpace ? QStringLiteral(" ") : QString();
    const QString written = number(amount, moneyDecimals);
    return m_values.currencyBefore ? m_values.currency + space + written : written + space + m_values.currency;
}

QString CLocalization::distance(double kilometres) const
{
    return m_values.isMetric ? measure(kilometres) + QStringLiteral(" km") : measure(kilometres * milesInAKilometre) + QStringLiteral(" mi");
}

QString CLocalization::weight(double kilograms) const
{
    return m_values.isMetric ? measure(kilograms) + QStringLiteral(" kg") : measure(kilograms * poundsInAKilogram) + QStringLiteral(" lb");
}

QString CLocalization::temperature(double celsius) const
{
    constexpr double zeroInKelvin = 273.15;
    switch (m_values.temperature) {
    case TemperatureUnit::Celsius:
        return number(celsius, 0) + QStringLiteral(" \u00b0C");
    case TemperatureUnit::Fahrenheit:
        return number(celsius * 9 / 5 + 32, 0) + QStringLiteral(" \u00b0F");
    case TemperatureUnit::Kelvin:
        break;
    }
    return number(celsius + zeroInKelvin, 0) + QStringLiteral(" K");
}

void CLocalization::copy(Group group, const Values &from, Values &to)
{
    switch (group) {
    case Group::Date:
        to.dateOrder = from.dateOrder;
        to.dateSeparator = from.dateSeparator;
        break;
    case Group::Time:
        to.is24Hour = from.is24Hour;
        break;
    case Group::Numbers:
        to.thousands = from.thousands;
        to.decimal = from.decimal;
        to.currency = from.currency;
        to.currencyBefore = from.currencyBefore;
        to.currencySpace = from.currencySpace;
        break;
    case Group::FirstDay:
        to.firstDay = from.firstDay;
        break;
    case Group::Measurement:
        to.isMetric = from.isMetric;
        break;
    case Group::Temperature:
        to.temperature = from.temperature;
        break;
    }
}

// One decimal, left out when it is zero: 10 km, 6.2 mi, 11 lb.
QString CLocalization::measure(double amount) const
{
    const double rounded = std::round(amount * 10) / 10;
    return number(rounded, rounded == std::round(rounded) ? 0 : 1);
}
