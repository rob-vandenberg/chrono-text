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

#include "settings_pages/caret_page.h"

#include "documents/text_styler.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// caret_page.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v0.2.80: Word wrap works
// v0.1.66: Import and Export
// v0.0.40: Initial release

namespace chrono_text {

CaretPage::CaretPage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Caret and lines"), {QStringLiteral("Editing 1")})
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.look().caret)
{
    const CaretLook defaults;
    QVBoxLayout *caret = group(QT_TRANSLATE_NOOP("Settings", "Caret"));
    m_shape = list(caret, QT_TRANSLATE_NOOP("Settings", "Width:"),
                   {"0", "1", "2", "3", QT_TRANSLATE_NOOP("Settings", "Block"), QT_TRANSLATE_NOOP("Settings", "Block after")}, defaults.shape);
    m_blinks = tick(caret, QT_TRANSLATE_NOOP("Settings", "Blink"));
    m_blinkRate = number(caret, QT_TRANSLATE_NOOP("Settings", "Blink rate:"), QT_TRANSLATE_NOOP("Settings", "ms"), CaretLook::fastestBlink,
                         CaretLook::slowestBlink, defaults.blinkRate, Place::Indented);
    m_blinkRate->setSingleStep(CaretLook::blinkStep);
    QVBoxLayout *line = group(QT_TRANSLATE_NOOP("Settings", "Current line"));
    m_highlightsLine = tick(line, QT_TRANSLATE_NOOP("Settings", "Highlight it"));
    m_frameWidth = number(line, QT_TRANSLATE_NOOP("Settings", "Width of the frame:"), QT_TRANSLATE_NOOP("Settings", "px"), 1,
                          CaretLook::widestFrame, defaults.frameWidth, Place::Indented);
    QVBoxLayout *wrap = group(QT_TRANSLATE_NOOP("Settings", "Word wrap"));
    m_wraps = tick(wrap, QT_TRANSLATE_NOOP("Settings", "Wrap long lines in every new tab"));
    m_wrapIndent = shortChoice(wrap, QT_TRANSLATE_NOOP("Settings", "Wrapped lines:"),
                {QT_TRANSLATE_NOOP("Settings", "Default"), QT_TRANSLATE_NOOP("Settings", "Aligned"), QT_TRANSLATE_NOOP("Settings", "Indented")}, defaults.wrapIndent);

    use(m_saved);
    connect(m_shape, &QComboBox::currentIndexChanged, this, &CaretPage::take);
    connect(m_blinks, &QCheckBox::toggled, this, &CaretPage::take);
    connect(m_blinkRate, &QSpinBox::valueChanged, this, &CaretPage::take);
    connect(m_highlightsLine, &QCheckBox::toggled, this, &CaretPage::take);
    connect(&m_styler, &TextStyler::themeChanged, this, &CaretPage::showFrameWidth);
    connect(m_wraps, &QCheckBox::toggled, this, &CaretPage::take);
    connect(m_wrapIndent, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    connect(m_frameWidth, &QSpinBox::valueChanged, this, &CaretPage::take);
}

bool CaretPage::hasChanges() const
{
    return m_styler.look().caret != m_saved;
}

void CaretPage::save()
{
    m_saved = m_styler.look().caret;
    keepCaretLook(m_settings, m_saved);
}

void CaretPage::revert()
{
    use(m_saved);
}

void CaretPage::write(QSettings &settings) const
{
    keepCaretLook(settings, m_styler.look().caret);
}

void CaretPage::load(const QSettings &settings)
{
    use(keptTextLook(&settings).caret);
}

void CaretPage::restoreDefaults()
{
    use({});
}

void CaretPage::use(const CaretLook &look)
{
    m_isShowing = true;
    m_shape->setCurrentIndex(look.shape);
    m_blinks->setChecked(look.blinks);
    m_blinkRate->setValue(look.blinkRate);
    m_highlightsLine->setChecked(look.highlightsLine);
    m_frameWidth->setValue(look.frameWidth);
    m_wraps->setChecked(look.wrapsNewTabs);
    m_wrapIndent->button(look.wrapIndent)->setChecked(true);
    m_isShowing = false;
    take();
}

// Without a frame in the theme there is nothing that has this width.
void CaretPage::showFrameWidth()
{
    setUsable(m_frameWidth, m_highlightsLine->isChecked() && hasLineFrame(m_styler.theme()));
}

void CaretPage::take()
{
    if (m_isShowing)
        return;
    TextLook look = m_styler.look();
    look.caret = {m_shape->currentIndex(), m_blinks->isChecked(), m_blinkRate->value(), m_highlightsLine->isChecked(), m_frameWidth->value(), m_wraps->isChecked(), m_wrapIndent->checkedId()};
    setUsable(m_blinkRate, look.caret.blinks);
    m_styler.setLook(look);
    showFrameWidth();
    emit changed();
}

} // namespace chrono_text
