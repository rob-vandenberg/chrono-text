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

#include "settings_pages/special_characters_page.h"

#include "documents/text_styler.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QSettings>

#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// special_characters_page.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: The settings work
// v0.0.40: Initial release

namespace chrono_text {

SpecialCharactersPage::SpecialCharactersPage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Special characters"), {QStringLiteral("Editing 2")})
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.look().symbolsLook)
{
    QVBoxLayout *endings = group(QT_TRANSLATE_NOOP("Settings", "Line endings"));
    m_endings = choice(endings, {QT_TRANSLATE_NOOP("Settings", "As a symbol"), QT_TRANSLATE_NOOP("Settings", "As plain text")}, 0);
    m_endingsColor = tick(endings, QT_TRANSLATE_NOOP("Settings", "Own color"));
    QVBoxLayout *others = group(QT_TRANSLATE_NOOP("Settings", "Non-printing characters"));
    m_others = choice(others, {QT_TRANSLATE_NOOP("Settings", "Abbreviation"), QT_TRANSLATE_NOOP("Settings", "Code point")}, 0);
    m_othersColor = tick(others, QT_TRANSLATE_NOOP("Settings", "Own color"));
    m_same = tick(others, QT_TRANSLATE_NOOP("Settings", "The same for control characters and Unicode line ends"));

    use(m_saved);
    for (QButtonGroup *buttons : {m_endings, m_others}) {
        connect(buttons, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
            if (isOn)
                take();
        });
    }
    for (QCheckBox *box : {m_endingsColor, m_othersColor, m_same})
        connect(box, &QCheckBox::toggled, this, &SpecialCharactersPage::take);
}

bool SpecialCharactersPage::hasChanges() const
{
    return m_styler.look().symbolsLook != m_saved;
}

void SpecialCharactersPage::save()
{
    m_saved = m_styler.look().symbolsLook;
    keepSymbolsLook(m_settings, m_saved);
}

void SpecialCharactersPage::revert()
{
    use(m_saved);
}

void SpecialCharactersPage::write(QSettings &settings) const
{
    keepSymbolsLook(settings, m_styler.look().symbolsLook);
}

void SpecialCharactersPage::load(const QSettings &settings)
{
    use(keptSymbolsLook(settings));
}

void SpecialCharactersPage::restoreDefaults()
{
    use({});
}

void SpecialCharactersPage::use(const SymbolsLook &look)
{
    m_isShowing = true;
    m_endings->button(look.hasTextForLineEndings ? 1 : 0)->setChecked(true);
    m_endingsColor->setChecked(look.hasLineEndingColor);
    m_others->button(look.hasCodePoints ? 1 : 0)->setChecked(true);
    m_othersColor->setChecked(look.hasOwnColor);
    m_same->setChecked(look.isSameForControl);
    m_isShowing = false;
    take();
}

void SpecialCharactersPage::take()
{
    if (m_isShowing)
        return;
    TextLook look = m_styler.look();
    look.symbolsLook = {m_endings->checkedId() == 1, m_endingsColor->isChecked(), m_others->checkedId() == 1, m_othersColor->isChecked(), m_same->isChecked()};
    m_styler.setLook(look);
    emit changed();
}

} // namespace chrono_text
