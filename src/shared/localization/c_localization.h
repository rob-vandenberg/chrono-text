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

#pragma once

#include <QLocale>
#include <QSet>
#include <QString>

class QDate;
class QSettings;
class QTime;

// --- Version ------------------------------------------------------------
// c_localization.h 0.0.33

// --- Version history ----------------------------------------------------
// v0.0.33: Initial release

// How dates, times, numbers, amounts of money, measurements and temperatures are written (application-requirements.md,
// section 13). Each group of values follows the computer's own settings, or is the user's.
class CLocalization
{
public:
    // In the order of the Localization page.
    enum class Group { Date, Time, Numbers, FirstDay, Measurement, Temperature };
    enum class DateOrder { DayMonthYear, MonthDayYear, YearMonthDay };
    enum class TemperatureUnit { Celsius, Fahrenheit, Kelvin };

    struct Values {
        DateOrder dateOrder = DateOrder::DayMonthYear;
        QString dateSeparator = QStringLiteral("-");
        bool is24Hour = true;
        QString thousands = QStringLiteral(",");
        QString decimal = QStringLiteral(".");
        QString currency = QStringLiteral("$");
        bool currencyBefore = true;
        bool currencySpace = false;
        Qt::DayOfWeek firstDay = Qt::Monday;  // Saturday, Sunday or Monday
        bool isMetric = true;
        TemperatureUnit temperature = TemperatureUnit::Celsius;
        bool operator==(const Values &) const = default;
    };

    // Every group as right after the installation: following the computer, where it supplies the values.
    explicit CLocalization(const QLocale &computer = QLocale::system());

    // The values a computer's settings give. It has none for temperature: that is guessed from its measurements.
    static Values valuesOf(const QLocale &computer);
    // Whether a computer supplies the values of the group.
    static bool isSupplied(Group group);

    const Values &values() const { return m_values; }
    bool followsSystem(Group group) const;
    // Following, the group takes the computer's values; no longer following, it keeps the values it has.
    void setFollowsSystem(Group group, bool follows, const QLocale &computer = QLocale::system());
    // The user's own values, for the groups that do not follow the computer; the others keep the computer's.
    void setValues(const Values &values);
    // The computer's settings have changed: the groups that follow it take the new values.
    void takeSystem(const QLocale &computer = QLocale::system());

    // The group "localization" of the settings: which groups follow the computer, and the user's own values.
    void read(const QSettings &settings);
    void write(QSettings &settings) const;

    QString date(const QDate &date) const;
    QString time(const QTime &time) const;
    QString number(double number, int decimals) const;
    QString money(double amount) const;
    QString distance(double kilometres) const;
    QString weight(double kilograms) const;
    QString temperature(double celsius) const;

    bool operator==(const CLocalization &) const = default;

private:
    static void copy(Group group, const Values &from, Values &to);
    QString measure(double amount) const;

    Values m_values;
    QSet<int> m_following;
};
