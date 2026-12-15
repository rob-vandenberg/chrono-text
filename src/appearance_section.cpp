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

#include "appearance_section.h"

#include "documents/text_theme.h"

#include <QComboBox>
#include <QEvent>
#include <QSettings>
#include <QSignalBlocker>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// appearance_section.cpp 0.0.32

// --- Version history ----------------------------------------------------
// v0.0.32: Initial release

namespace chrono_text {

namespace {

constexpr int themesShown = 20;  // before the list needs a scroll bar, as the language list
const QString lightKey = QStringLiteral("editor/light-mode-colors");
const QString darkKey = QStringLiteral("editor/dark-mode-colors");

// The kept theme, or the default one when its file is gone.
QString keptTheme(const QSettings &settings, const QString &key, const QString &byDefault)
{
    const QString kept = settings.value(key, byDefault).toString();
    return text_themes::names().contains(kept) ? kept : byDefault;
}

} // namespace

ModeThemes keptModeThemes(const QSettings *settings)
{
    if (settings == nullptr)
        return {};
    return {keptTheme(*settings, lightKey, text_themes::lightDefault), keptTheme(*settings, darkKey, text_themes::darkDefault)};
}

AppearanceSection::AppearanceSection(TextStyler &styler, QSettings &settings, QWidget *parent)
    : CSettingsSection(parent)
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.modeThemes())
    , m_light(new QComboBox)
    , m_dark(new QComboBox)
{
    for (QComboBox *list : {m_light, m_dark}) {
        list->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        list->setMaxVisibleItems(themesShown);
        for (const QString &name : text_themes::names())
            list->addItem(QString(), name);
        addGroup(QString())->addWidget(list, 0, Qt::AlignLeft);
        connect(list, &QComboBox::activated, this, [this] {
            use({m_light->currentData().toString(), m_dark->currentData().toString()});
            emit changed();
        });
    }
    showTexts();
    use(m_saved);
}

QString AppearanceSection::title() const
{
    return tr("Appearance");
}

bool AppearanceSection::hasChanges() const
{
    return m_styler.modeThemes() != m_saved;
}

void AppearanceSection::save()
{
    m_saved = m_styler.modeThemes();
    m_settings.setValue(lightKey, m_saved.light);
    m_settings.setValue(darkKey, m_saved.dark);
}

void AppearanceSection::revert()
{
    use(m_saved);
}

void AppearanceSection::restoreDefaults()
{
    use({});
}

QComboBox *AppearanceSection::lightList() const
{
    return m_light;
}

QComboBox *AppearanceSection::darkList() const
{
    return m_dark;
}

void AppearanceSection::changeEvent(QEvent *event)
{
    CSettingsSection::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
}

void AppearanceSection::use(const ModeThemes &themes)
{
    m_styler.setModeThemes(themes);
    const QSignalBlocker quietLight(m_light);
    const QSignalBlocker quietDark(m_dark);
    m_light->setCurrentIndex(m_light->findData(themes.light));
    m_dark->setCurrentIndex(m_dark->findData(themes.dark));
}

void AppearanceSection::showTexts()
{
    setGroupHeading(m_light, tr("Editor colors in light mode"));
    setGroupHeading(m_dark, tr("Editor colors in dark mode"));
    for (QComboBox *list : {m_light, m_dark}) {
        for (int index = 0; index < list->count(); ++index)
            list->setItemText(index, text_themes::shownName(list->itemData(index).toString()));
    }
}

} // namespace chrono_text
