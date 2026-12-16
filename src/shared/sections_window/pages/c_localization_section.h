// SPDX-License-Identifier: AGPL-3.0-only
//
// CLocalizationSection, the Localization section of the Settings window of every Chrono program.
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

#include "shared/localization/c_localization.h"
#include "shared/sections_window/c_settings_section.h"

#include <QHash>
#include <QList>

#include <functional>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QGridLayout;
class QLineEdit;
class QSettings;

// --- Version ------------------------------------------------------------
// c_localization_section.h 0.2.98

// --- Version history ----------------------------------------------------
// v0.2.98: A program says whether it shows the currency; what is not shown keeps its values
// v0.1.66: Import and Export
// v0.0.35: addChoices fills any row or column
// v0.0.33: Initial release

// The Localization section (application-requirements.md, section 13): how the program writes dates, times, numbers
// and measurements. It shows only the groups the program uses, and keeps them in the program's settings.
class CLocalizationSection : public CSettingsSection
{
    Q_OBJECT

public:
    // What a program shows here: the groups it uses, and whether Numbers has the currency.
    struct Shown {
        QList<CLocalization::Group> groups;
        bool hasCurrency = true;
    };

    // `use` puts the settings in use in the whole program, at every change.
    CLocalizationSection(const Shown &shown, QSettings &settings, std::function<void(const CLocalization &)> use,
                         QWidget *parent = nullptr);

    QString title() const override;
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    const CLocalization &localization() const;

    // The controls; null for a group the program does not use, and those of the currency when it isn't shown.
    QCheckBox *followSystem(CLocalization::Group group) const;  // null too when the computer does not supply it
    QLabel *example(CLocalization::Group group) const;
    QComboBox *dateOrder() const;
    QLineEdit *dateSeparator() const;
    QButtonGroup *clock() const;             // 12 and 24
    QLineEdit *thousandsSeparator() const;
    QLineEdit *decimalSeparator() const;
    QLineEdit *currency() const;
    QButtonGroup *currencyPosition() const;  // 0 before, 1 after
    QCheckBox *currencySpace() const;
    QButtonGroup *firstDay() const;          // Qt::DayOfWeek
    QButtonGroup *measurement() const;       // 0 metric, 1 imperial
    QButtonGroup *temperature() const;       // CLocalization::TemperatureUnit

protected:
    void changeEvent(QEvent *event) override;

private:
    struct Parts {
        QVBoxLayout *frame = nullptr;
        QCheckBox *follow = nullptr;
        QWidget *controls = nullptr;
        QLabel *example = nullptr;
    };

    void addDate(QVBoxLayout *inside);
    void addNumbers(QVBoxLayout *inside);
    QButtonGroup *addChoices(QBoxLayout *inside, const QList<int> &ids);
    QLineEdit *addField(QGridLayout *grid, int row, int width, QString CLocalization::Values::*value, bool mayBeEmpty);
    QLabel *addLabel(QGridLayout *grid, int row);
    void change(const std::function<void(CLocalization::Values &)> &how);
    void put(const CLocalization &localization);
    void showValues();
    void showExamples();
    void showTexts();

    Shown m_shown;
    QSettings &m_settings;
    std::function<void(const CLocalization &)> m_use;
    CLocalization m_localization;
    CLocalization m_saved;
    QHash<int, Parts> m_parts;
    QComboBox *m_dateOrder = nullptr;
    QLineEdit *m_dateSeparator = nullptr;
    QButtonGroup *m_clock = nullptr;
    QLineEdit *m_thousands = nullptr;
    QLineEdit *m_decimal = nullptr;
    QLineEdit *m_currency = nullptr;
    QButtonGroup *m_currencyPosition = nullptr;
    QCheckBox *m_currencySpace = nullptr;
    QButtonGroup *m_firstDay = nullptr;
    QButtonGroup *m_measurement = nullptr;
    QButtonGroup *m_temperature = nullptr;
    QList<QLabel *> m_dateLabels;
    QList<QLabel *> m_numberLabels;
};
