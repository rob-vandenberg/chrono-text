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

#include "shared/sections_window/pages/c_localization_section.h"

#include "shared/sections_window/c_page_search.h"
#include "shared/sections_window/c_window_look.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QTime>
#include <QVBoxLayout>

#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// c_localization_section.cpp 0.2.98

// --- Version history ----------------------------------------------------
// v0.2.98: A program says whether it shows the currency; what is not shown keeps its values
// v0.1.66: Import and Export
// v0.0.35: Before and After stand in one row
// v0.0.34: The examples are no part of a search
// v0.0.33: Initial release

namespace {

using Kind = CLocalization::Group;

constexpr int betweenChoices = 18;  // between two round buttons in one row
constexpr int betweenControls = 6;
constexpr int separatorWidth = 48;
constexpr int currencyWidth = 72;
constexpr std::array<Kind, 6> everyGroup{Kind::Date, Kind::Time, Kind::Numbers, Kind::FirstDay, Kind::Measurement, Kind::Temperature};

constexpr int twelveHours = 12;
constexpr int twentyFourHours = 24;
// What the examples show (section 13.3).
constexpr double exampleNumber = 1000000.0;
constexpr int exampleDecimals = 2;
constexpr double exampleDistance = 10.0;
constexpr double exampleWeight = 5.0;
constexpr double exampleTemperature = 21.0;

} // namespace

CLocalizationSection::CLocalizationSection(const Shown &shown, QSettings &settings, std::function<void(const CLocalization &)> use,
                                           QWidget *parent)
    : CSettingsSection(parent)
    , m_shown(shown)
    , m_settings(settings)
    , m_use(std::move(use))
{
    m_localization.read(m_settings);
    m_saved = m_localization;
    for (const Kind group : everyGroup) {
        if (!m_shown.groups.contains(group))
            continue;
        Parts parts;
        parts.frame = addGroup(QString());
        if (CLocalization::isSupplied(group)) {
            parts.follow = new QCheckBox;
            addChoice(parts.frame, parts.follow);
            connect(parts.follow, &QCheckBox::clicked, this, [this, group](bool follows) {
                CLocalization localization = m_localization;
                localization.setFollowsSystem(group, follows);
                put(localization);
                emit changed();
            });
        }
        // Greyed as one while the group follows the computer.
        parts.controls = new QWidget;
        auto *inside = new QVBoxLayout(parts.controls);
        inside->setContentsMargins(0, 0, 0, 0);
        CWindowLook::whenScaled(parts.controls, [inside] { inside->setSpacing(CWindowLook::scaledSize(betweenControls)); });
        parts.frame->addWidget(parts.controls);
        switch (group) {
        case Kind::Date:
            addDate(inside);
            break;
        case Kind::Time:
            m_clock = addChoices(inside, {twelveHours, twentyFourHours});
            connect(m_clock, &QButtonGroup::idClicked, this,
                    [this](int id) { change([id](CLocalization::Values &values) { values.is24Hour = id == twentyFourHours; }); });
            break;
        case Kind::Numbers:
            addNumbers(inside);
            break;
        case Kind::FirstDay:
            m_firstDay = addChoices(inside, {Qt::Saturday, Qt::Sunday, Qt::Monday});
            connect(m_firstDay, &QButtonGroup::idClicked, this,
                    [this](int id) { change([id](CLocalization::Values &values) { values.firstDay = static_cast<Qt::DayOfWeek>(id); }); });
            break;
        case Kind::Measurement:
            m_measurement = addChoices(inside, {0, 1});
            connect(m_measurement, &QButtonGroup::idClicked, this,
                    [this](int id) { change([id](CLocalization::Values &values) { values.isMetric = id == 0; }); });
            break;
        case Kind::Temperature:
            m_temperature = addChoices(inside, {static_cast<int>(CLocalization::TemperatureUnit::Celsius),
                                                static_cast<int>(CLocalization::TemperatureUnit::Fahrenheit),
                                                static_cast<int>(CLocalization::TemperatureUnit::Kelvin)});
            connect(m_temperature, &QButtonGroup::idClicked, this, [this](int id) {
                change([id](CLocalization::Values &values) { values.temperature = static_cast<CLocalization::TemperatureUnit>(id); });
            });
            break;
        }
        if (group != Kind::FirstDay) {
            parts.example = new QLabel;
            parts.example->setTextFormat(Qt::PlainText);
            CPageSearch::leaveOut(parts.example);
            parts.frame->addWidget(parts.example);
        }
        m_parts.insert(static_cast<int>(group), parts);
    }
    showTexts();
    showValues();
}

QString CLocalizationSection::title() const
{
    return tr("Localization");
}

bool CLocalizationSection::hasChanges() const
{
    return m_localization != m_saved;
}

void CLocalizationSection::save()
{
    write(m_settings);
    m_saved = m_localization;
}

void CLocalizationSection::revert()
{
    put(m_saved);
}

void CLocalizationSection::restoreDefaults()
{
    CLocalization defaults;
    // A group that isn't shown keeps its values.
    CLocalization::Values values = m_localization.values();
    if (m_shown.groups.contains(Kind::Temperature))
        values.temperature = defaults.values().temperature;
    for (const Kind group : everyGroup) {
        if (!m_shown.groups.contains(group) && !m_localization.followsSystem(group))
            defaults.setFollowsSystem(group, false);
    }
    defaults.setValues(values);
    put(defaults);
}

void CLocalizationSection::write(QSettings &settings) const
{
    // Numbers that follow the computer are not kept, but the user can't see here that the currency goes with them.
    QList<std::pair<QString, QVariant>> currency;
    if (!m_shown.hasCurrency && m_localization.followsSystem(Kind::Numbers)) {
        for (const QString &key : {QStringLiteral("localization/currency"), QStringLiteral("localization/currency-before"), QStringLiteral("localization/currency-space")}) {
            if (m_settings.contains(key))
                currency.append({key, m_settings.value(key)});
        }
    }
    m_localization.write(settings);
    for (const auto &[key, value] : currency)
        settings.setValue(key, value);
}

void CLocalizationSection::load(const QSettings &settings)
{
    CLocalization localization;
    localization.read(settings);
    put(localization);
}

const CLocalization &CLocalizationSection::localization() const
{
    return m_localization;
}

QCheckBox *CLocalizationSection::followSystem(Kind group) const
{
    return m_parts.value(static_cast<int>(group)).follow;
}

QLabel *CLocalizationSection::example(Kind group) const
{
    return m_parts.value(static_cast<int>(group)).example;
}

QComboBox *CLocalizationSection::dateOrder() const
{
    return m_dateOrder;
}

QLineEdit *CLocalizationSection::dateSeparator() const
{
    return m_dateSeparator;
}

QButtonGroup *CLocalizationSection::clock() const
{
    return m_clock;
}

QLineEdit *CLocalizationSection::thousandsSeparator() const
{
    return m_thousands;
}

QLineEdit *CLocalizationSection::decimalSeparator() const
{
    return m_decimal;
}

QLineEdit *CLocalizationSection::currency() const
{
    return m_currency;
}

QButtonGroup *CLocalizationSection::currencyPosition() const
{
    return m_currencyPosition;
}

QCheckBox *CLocalizationSection::currencySpace() const
{
    return m_currencySpace;
}

QButtonGroup *CLocalizationSection::firstDay() const
{
    return m_firstDay;
}

QButtonGroup *CLocalizationSection::measurement() const
{
    return m_measurement;
}

QButtonGroup *CLocalizationSection::temperature() const
{
    return m_temperature;
}

void CLocalizationSection::changeEvent(QEvent *event)
{
    CSettingsSection::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        showTexts();
        showExamples();
    } else if (event->type() == QEvent::LocaleChange) {
        // The computer's own settings have changed: nothing the user has to save.
        m_saved.takeSystem();
        CLocalization localization = m_localization;
        localization.takeSystem();
        put(localization);
    }
}

void CLocalizationSection::addDate(QVBoxLayout *inside)
{
    auto *grid = new QGridLayout;
    inside->addLayout(grid);
    CWindowLook::whenScaled(this, [grid] { grid->setSpacing(CWindowLook::scaledSize(betweenControls)); });
    grid->setColumnStretch(2, 1);
    m_dateLabels = {addLabel(grid, 0), addLabel(grid, 1)};
    m_dateOrder = new QComboBox;
    m_dateOrder->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_dateOrder->addItem(QString(), static_cast<int>(CLocalization::DateOrder::DayMonthYear));
    m_dateOrder->addItem(QString(), static_cast<int>(CLocalization::DateOrder::MonthDayYear));
    m_dateOrder->addItem(QString(), static_cast<int>(CLocalization::DateOrder::YearMonthDay));
    grid->addWidget(m_dateOrder, 0, 1, Qt::AlignLeft);
    connect(m_dateOrder, &QComboBox::activated, this, [this](int index) {
        const auto order = static_cast<CLocalization::DateOrder>(m_dateOrder->itemData(index).toInt());
        change([order](CLocalization::Values &values) { values.dateOrder = order; });
    });
    m_dateSeparator = addField(grid, 1, separatorWidth, &CLocalization::Values::dateSeparator, false);
}

void CLocalizationSection::addNumbers(QVBoxLayout *inside)
{
    auto *grid = new QGridLayout;
    inside->addLayout(grid);
    CWindowLook::whenScaled(this, [grid] { grid->setSpacing(CWindowLook::scaledSize(betweenControls)); });
    grid->setColumnStretch(2, 1);
    m_numberLabels = {addLabel(grid, 0), addLabel(grid, 1)};
    m_thousands = addField(grid, 0, separatorWidth, &CLocalization::Values::thousands, true);
    m_decimal = addField(grid, 1, separatorWidth, &CLocalization::Values::decimal, false);
    if (!m_shown.hasCurrency)
        return;
    m_numberLabels << addLabel(grid, 2) << addLabel(grid, 3);
    m_currency = addField(grid, 2, currencyWidth, &CLocalization::Values::currency, false);
    // Two short choices behind a label stand in one row.
    auto *positions = new QHBoxLayout;
    CWindowLook::whenScaled(this, [positions] { positions->setSpacing(CWindowLook::scaledSize(betweenChoices)); });
    grid->addLayout(positions, 3, 1);
    m_currencyPosition = addChoices(positions, {0, 1});
    connect(m_currencyPosition, &QButtonGroup::idClicked, this,
            [this](int id) { change([id](CLocalization::Values &values) { values.currencyBefore = id == 0; }); });
    m_currencySpace = new QCheckBox;
    addChoice(inside, m_currencySpace);
    connect(m_currencySpace, &QCheckBox::clicked, this,
            [this](bool checked) { change([checked](CLocalization::Values &values) { values.currencySpace = checked; }); });
}

QButtonGroup *CLocalizationSection::addChoices(QBoxLayout *inside, const QList<int> &ids)
{
    auto *group = new QButtonGroup(this);
    for (const int id : ids) {
        auto *button = new QRadioButton;
        group->addButton(button, id);
        addChoice(inside, button);
    }
    return group;
}

QLineEdit *CLocalizationSection::addField(QGridLayout *grid, int row, int width, QString CLocalization::Values::*value, bool mayBeEmpty)
{
    auto *field = new QLineEdit;
    CWindowLook::whenScaled(field, [field, width] { field->setFixedWidth(CWindowLook::scaledSize(width)); });
    grid->addWidget(field, row, 1, Qt::AlignLeft);
    // While a field that must hold something is empty, the last value stays in use; it is back when the field is left.
    connect(field, &QLineEdit::textEdited, this, [this, value, mayBeEmpty](const QString &text) {
        if (mayBeEmpty || !text.isEmpty())
            change([value, &text](CLocalization::Values &values) { values.*value = text; });
    });
    connect(field, &QLineEdit::editingFinished, this, [this, field, value] {
        if (field->text() != m_localization.values().*value)
            field->setText(m_localization.values().*value);
    });
    return field;
}

QLabel *CLocalizationSection::addLabel(QGridLayout *grid, int row)
{
    auto *label = new QLabel;
    grid->addWidget(label, row, 0);
    return label;
}

void CLocalizationSection::change(const std::function<void(CLocalization::Values &)> &how)
{
    CLocalization::Values values = m_localization.values();
    how(values);
    m_localization.setValues(values);
    m_use(m_localization);
    showExamples();
    emit changed();
}

void CLocalizationSection::put(const CLocalization &localization)
{
    m_localization = localization;
    m_use(m_localization);
    showValues();
}

void CLocalizationSection::showValues()
{
    const CLocalization::Values &values = m_localization.values();
    for (auto part = m_parts.cbegin(); part != m_parts.cend(); ++part) {
        const bool follows = m_localization.followsSystem(static_cast<Kind>(part.key()));
        if (part->follow != nullptr)
            part->follow->setChecked(follows);
        part->controls->setEnabled(!follows);
    }
    const auto check = [](const QButtonGroup *group, int id) {
        if (group != nullptr)
            group->button(id)->setChecked(true);
    };
    if (m_dateOrder != nullptr) {
        const QSignalBlocker quiet(m_dateOrder);
        m_dateOrder->setCurrentIndex(m_dateOrder->findData(static_cast<int>(values.dateOrder)));
        m_dateSeparator->setText(values.dateSeparator);
    }
    check(m_clock, values.is24Hour ? twentyFourHours : twelveHours);
    if (m_thousands != nullptr) {
        m_thousands->setText(values.thousands);
        m_decimal->setText(values.decimal);
    }
    if (m_currency != nullptr) {
        m_currency->setText(values.currency);
        m_currencySpace->setChecked(values.currencySpace);
    }
    check(m_currencyPosition, values.currencyBefore ? 0 : 1);
    check(m_firstDay, values.firstDay);
    check(m_measurement, values.isMetric ? 0 : 1);
    check(m_temperature, static_cast<int>(values.temperature));
    showExamples();
}

void CLocalizationSection::showExamples()
{
    const auto show = [this](Kind group, const QString &text) {
        if (QLabel *label = example(group); label != nullptr)
            label->setText(tr("Example: %1").arg(text));
    };
    show(Kind::Date, m_localization.date(QDate(2026, 4, 25)));
    show(Kind::Time, m_localization.time(QTime(14, 30)));
    const QString number = m_localization.number(exampleNumber, exampleDecimals);
    show(Kind::Numbers, m_shown.hasCurrency ? number + QStringLiteral("   ") + m_localization.money(exampleNumber) : number);
    show(Kind::Measurement, m_localization.distance(exampleDistance) + QStringLiteral(", ") + m_localization.weight(exampleWeight));
    show(Kind::Temperature, m_localization.temperature(exampleTemperature));
}

void CLocalizationSection::showTexts()
{
    const QHash<int, QString> headings{
        {static_cast<int>(Kind::Date), tr("Date")},
        {static_cast<int>(Kind::Time), tr("Time")},
        {static_cast<int>(Kind::Numbers), tr("Numbers")},
        {static_cast<int>(Kind::FirstDay), tr("First day of the week")},
        {static_cast<int>(Kind::Measurement), tr("Measurement system")},
        {static_cast<int>(Kind::Temperature), tr("Temperature")},
    };
    for (auto part = m_parts.cbegin(); part != m_parts.cend(); ++part) {
        setGroupHeading(part->controls, headings.value(part.key()));
        if (part->follow != nullptr)
            part->follow->setText(tr("Follow the system"));
    }
    if (m_dateOrder != nullptr) {
        m_dateLabels[0]->setText(tr("Order"));
        m_dateLabels[1]->setText(tr("Separator"));
        m_dateOrder->setItemText(0, tr("DD-MM-YYYY"));
        m_dateOrder->setItemText(1, tr("MM-DD-YYYY"));
        m_dateOrder->setItemText(2, tr("YYYY-MM-DD"));
    }
    if (m_clock != nullptr) {
        m_clock->button(twelveHours)->setText(tr("12-hour clock"));
        m_clock->button(twentyFourHours)->setText(tr("24-hour clock"));
    }
    if (m_thousands != nullptr) {
        m_numberLabels[0]->setText(tr("Thousands separator"));
        m_numberLabels[1]->setText(tr("Decimal separator"));
    }
    if (m_currency != nullptr) {
        m_numberLabels[2]->setText(tr("Currency"));
        m_numberLabels[3]->setText(tr("Currency position"));
        m_currencyPosition->button(0)->setText(tr("Before"));
        m_currencyPosition->button(1)->setText(tr("After"));
        m_currencySpace->setText(tr("Space between currency and number"));
    }
    if (m_firstDay != nullptr) {
        m_firstDay->button(Qt::Saturday)->setText(tr("Saturday"));
        m_firstDay->button(Qt::Sunday)->setText(tr("Sunday"));
        m_firstDay->button(Qt::Monday)->setText(tr("Monday"));
    }
    if (m_measurement != nullptr) {
        m_measurement->button(0)->setText(tr("Metric system"));
        m_measurement->button(1)->setText(tr("Imperial system"));
    }
    if (m_temperature != nullptr) {
        m_temperature->button(static_cast<int>(CLocalization::TemperatureUnit::Celsius))->setText(tr("Celsius"));
        m_temperature->button(static_cast<int>(CLocalization::TemperatureUnit::Fahrenheit))->setText(tr("Fahrenheit"));
        m_temperature->button(static_cast<int>(CLocalization::TemperatureUnit::Kelvin))->setText(tr("Kelvin"));
    }
}
