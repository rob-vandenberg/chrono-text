// SPDX-License-Identifier: AGPL-3.0-only
//
// CGeneralSection, the General section of the Settings window of every Chrono program.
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

#include "shared/sections_window/pages/c_general_section.h"

#include "c_message_box.h"
#include "shared/sections_window/c_page_search.h"
#include "shared/sections_window/c_window_look.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_general_section.cpp 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: A program can have its own window for Export First...
// v0.1.66: Export First before the factory reset
// v0.1.59: User-interface theme and User-interface scaling
// v0.0.37: stepScale
// v0.0.35: Only the arrow keys move the slider of the UI scaling
// v0.0.34: The percentage is no part of a search
// v0.0.32: Each program hands in the text of its factory reset warning
// v0.0.29: Initial release

namespace {

constexpr int step = 5;  // percent
constexpr int smallestScale = 50;
constexpr int largestScale = 200;
constexpr int standardScale = 100;
constexpr int betweenTicks = 25;
constexpr int sliderToPercentage = 12;
constexpr int languagesShown = 20;

QString percentage(int percent)
{
    return QStringLiteral("%1%").arg(percent);
}

// Always as wide as the widest percentage in its own font, so the slider keeps its length.
class PercentageLabel : public QLabel
{
public:
    QSize minimumSizeHint() const override { return sizeHint(); }
    QSize sizeHint() const override
    {
        return {fontMetrics().horizontalAdvance(percentage(largestScale)), QLabel::sizeHint().height()};
    }
};


// Only the arrow keys move it; PgUp and PgDn are left to the window, for its sections.
class ArrowSlider : public QSlider
{
public:
    using QSlider::QSlider;

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        switch (event->key()) {
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down:
            QSlider::keyPressEvent(event);
            return;
        default:
            event->ignore();
        }
    }
};
} // namespace

CGeneralSection::CGeneralSection(CGeneralProgram &program, QWidget *parent)
    : CSettingsSection(parent)
    , m_program(program)
    , m_saved(inUse())
    , m_language(new QComboBox)
    , m_theme(new QButtonGroup(this))
    , m_scale(new ArrowSlider(Qt::Horizontal))
    , m_percentage(new PercentageLabel)
    , m_reset(new QPushButton)
{
    m_language->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_language->setMaxVisibleItems(languagesShown);
    addGroup(QString())->addWidget(m_language, 0, Qt::AlignLeft);

    QVBoxLayout *themes = addGroup(QString());
    for (const auto theme : {CGeneralProgram::Theme::Light, CGeneralProgram::Theme::Dark, CGeneralProgram::Theme::System}) {
        auto *button = new QRadioButton;
        m_theme->addButton(button, static_cast<int>(theme));
        addChoice(themes, button);
    }

    m_scale->setRange(smallestScale / step, largestScale / step);
    m_scale->setSingleStep(1);
    m_scale->setPageStep(betweenTicks / step);
    m_scale->setTickInterval(betweenTicks / step);
    m_scale->setTickPosition(QSlider::TicksAbove);
    // Nothing is scaled while the slider is dragged: the value changes when it is released.
    m_scale->setTracking(false);
    auto *scaling = new QHBoxLayout;
    scaling->addWidget(m_scale, 1);
    scaling->addWidget(m_percentage);
    CPageSearch::leaveOut(m_percentage);
    addGroup(QString())->addLayout(scaling);

    m_reset->setAutoDefault(false);
    addGroup(QString())->addWidget(m_reset, 0, Qt::AlignLeft);

    connect(m_language, &QComboBox::activated, this, [this](int index) {
        m_program.setLanguage(m_language->itemData(index).toString());
        showValues();
        emit changed();
    });
    connect(m_theme, &QButtonGroup::idClicked, this, [this](int id) {
        m_program.setTheme(static_cast<CGeneralProgram::Theme>(id));
        emit changed();
    });
    connect(m_scale, &QSlider::sliderMoved, this, [this](int value) { m_percentage->setText(percentage(value * step)); });
    connect(m_scale, &QSlider::valueChanged, this, [this](int value) {
        Values values = inUse();
        values.scale = value * step;
        use(values);
        emit changed();
    });
    connect(m_reset, &QPushButton::clicked, this, &CGeneralSection::askFactoryReset);
    CWindowLook::whenScaled(this, [this, scaling] {
        scaling->setSpacing(CWindowLook::scaledSize(sliderToPercentage));
        // The program changed the scale itself (its own keys, which keep it at once): nothing to save or put back.
        if (!m_scaling)
            m_saved.scale = m_program.scale();
        showValues();
        emit changed();
    });
    showTexts();
    showValues();
}

QString CGeneralSection::title() const
{
    return tr("General");
}

bool CGeneralSection::hasChanges() const
{
    return inUse() != m_saved;
}

void CGeneralSection::save()
{
    m_program.save();
    m_saved = inUse();
}

void CGeneralSection::revert()
{
    use(m_saved);
}

void CGeneralSection::restoreDefaults()
{
    use({m_program.defaultLanguage(), CGeneralProgram::Theme::System, standardScale});
}

QComboBox *CGeneralSection::languageList() const
{
    return m_language;
}

QButtonGroup *CGeneralSection::themeButtons() const
{
    return m_theme;
}

QSlider *CGeneralSection::scaleSlider() const
{
    return m_scale;
}

QLabel *CGeneralSection::scaleText() const
{
    return m_percentage;
}

QPushButton *CGeneralSection::factoryResetButton() const
{
    return m_reset;
}

void CGeneralSection::stepScale(int direction)
{
    Values values = inUse();
    values.scale = direction == 0 ? standardScale : std::clamp(values.scale + direction * step, smallestScale, largestScale);
    if (values == inUse())
        return;
    use(values);
    emit changed();
}

void CGeneralSection::changeEvent(QEvent *event)
{
    CSettingsSection::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
}

CGeneralSection::Values CGeneralSection::inUse() const
{
    return {m_program.language(), m_program.theme(), m_program.scale()};
}

void CGeneralSection::use(const Values &values)
{
    if (values.language != m_program.language())
        m_program.setLanguage(values.language);
    if (values.theme != m_program.theme())
        m_program.setTheme(values.theme);
    if (values.scale != m_program.scale()) {
        m_scaling = true;
        m_program.setScale(values.scale);
        m_scaling = false;
    }
    showValues();
}

void CGeneralSection::showValues()
{
    const QSignalBlocker quietLanguage(m_language);
    const QSignalBlocker quietScale(m_scale);
    // By name, with the language in use at the top.
    QList<CGeneralProgram::Language> languages = m_program.languages();
    const QString current = m_program.language();
    std::sort(languages.begin(), languages.end(), [&current](const auto &a, const auto &b) {
        if ((a.code == current) != (b.code == current))
            return a.code == current;
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
    m_language->clear();
    for (const CGeneralProgram::Language &language : languages)
        m_language->addItem(language.name, language.code);
    m_language->setCurrentIndex(m_language->findData(current));
    if (QAbstractButton *button = m_theme->button(static_cast<int>(m_program.theme())); button != nullptr)
        button->setChecked(true);
    m_scale->setValue(m_program.scale() / step);
    m_percentage->setText(percentage(m_program.scale()));
}

void CGeneralSection::showTexts()
{
    setGroupHeading(m_language, tr("Language"));
    setGroupHeading(m_theme->button(0), tr("User-interface theme"));
    setGroupHeading(m_scale, tr("User-interface scaling"));
    setGroupHeading(m_reset, tr("Factory reset"));
    m_theme->button(static_cast<int>(CGeneralProgram::Theme::Light))->setText(tr("Light"));
    m_theme->button(static_cast<int>(CGeneralProgram::Theme::Dark))->setText(tr("Dark"));
    m_theme->button(static_cast<int>(CGeneralProgram::Theme::System))->setText(tr("Follow the system"));
    m_reset->setText(tr("Delete All Settings"));
}

void CGeneralSection::askFactoryReset()
{
    // An export comes back to the question.
    for (;;) {
        CMessageBox ask(CMessageBox::Warning, tr("Factory reset"), m_program.factoryResetText(),
                        CMessageBox::NoButton, this);
        QPushButton *reset = ask.addButton(tr("Reset"), CMessageBox::ResetRole);  // aligned left
        QPushButton *first = ask.addButton(tr("Export First..."), CMessageBox::ActionRole);
        QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
        ask.setDefaultButton(cancel);
        ask.setEscapeButton(cancel);
        ask.exec();
        if (ask.clickedButton() == first) {
            if (!m_program.exportFirst(this))
                emit exportAsked();
            continue;
        }
        if (ask.clickedButton() == reset)
            m_program.factoryReset();
        return;
    }
}
