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

#include "settings_pages/colors_page.h"

#include "documents/line_height.h"
#include "documents/text_theme.h"
#include "settings/installed_fonts.h"
#include "settings/scaled_sizes.h"
#include "settings_pages/font_size_list.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// colors_page.cpp 0.2.115

// --- Version history ----------------------------------------------------
// v0.2.115: Font family, Font size, Line height and whether themes may override them
// v0.2.101: The color of selected text is chosen in the Theme Editor
// v0.2.97: An import says which theme it doesn't find
// v0.1.66: Import and Export
// v0.1.62: A theme that gets another name
// v0.1.61: The lists follow the themes there are
// v0.1.60: Says that the Theme Editor is open
// v0.1.59: The page is called Theme
// v0.0.40: The page Colors, a sub-section of Appearance; the color of selected text
// v0.0.32: Initial release

namespace chrono_text {

namespace {

constexpr int familyWidth = 300;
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

void forgetTheme(QSettings &settings, const QString &name)
{
    for (const QString &key : {lightKey, darkKey}) {
        if (settings.value(key).toString() == name)
            settings.remove(key);
    }
}

void renameKeptTheme(QSettings &settings, const QString &from, const QString &to)
{
    for (const QString &key : {lightKey, darkKey}) {
        if (settings.value(key).toString() == from)
            settings.setValue(key, to);
    }
}

ColorsPage::ColorsPage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Theme"), {QStringLiteral("Style Configurator"), QStringLiteral("Editing 1")})
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.modeThemes())
    , m_light(new QComboBox)
    , m_dark(new QComboBox)
{
    for (QComboBox *list : {m_light, m_dark}) {
        list->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        list->setMaxVisibleItems(themesShown);
        addGroup(QString())->addWidget(list, 0, Qt::AlignLeft);
        connect(list, &QComboBox::activated, this, [this] {
            m_styler.setModeThemes({m_light->currentData().toString(), m_dark->currentData().toString()});
            emit changed();
        });
    }
    m_editorNote = note(static_cast<QBoxLayout *>(m_light->parentWidget()->layout()),
                        QT_TRANSLATE_NOOP("Settings", "The Theme Editor is open: the tabs show the theme you edit there until you close it."));
    const auto showEditor = [this] { m_editorNote->setVisible(m_styler.isEditing()); };
    connect(&m_styler, &TextStyler::editingChanged, this, showEditor);
    showEditor();
    fillLists();
    showTexts();
    use(m_saved);
    addFontGroup();
    connect(&m_styler, &TextStyler::themeRenamed, this, [this](const QString &from, const QString &to) {
        for (QString *each : {&m_saved.light, &m_saved.dark}) {
            if (*each == from)
                *each = to;
        }
    });
    // The Theme Editor made, imported, renamed or deleted one.
    connect(&m_styler, &TextStyler::themesChanged, this, [this] {
        const QStringList names = m_styler.themeNames();
        if (!names.contains(m_saved.light))
            m_saved.light = text_themes::lightDefault;
        if (!names.contains(m_saved.dark))
            m_saved.dark = text_themes::darkDefault;
        fillLists();
        emit changed();
    });
}

void ColorsPage::fillLists()
{
    const ModeThemes &chosen = m_styler.modeThemes();
    for (const auto &[list, theme] : {std::pair(m_light, chosen.light), std::pair(m_dark, chosen.dark)}) {
        const QSignalBlocker quiet(list);
        list->clear();
        for (const QString &name : m_styler.themeNames())
            list->addItem(text_themes::shownName(name), name);
        list->setCurrentIndex(list->findData(theme));
    }
}

void ColorsPage::addFontGroup()
{
    QVBoxLayout *fonts = addGroup(QString());
    m_family = list(fonts, QT_TRANSLATE_NOOP("Settings", "Font family:"), {}, -1);
    setScaledFixedWidth(m_family, familyWidth);
    m_family->setMaxVisibleItems(themesShown);
    m_size = list(fonts, QT_TRANSLATE_NOOP("Settings", "Font size:"), {}, -1, QT_TRANSLATE_NOOP("Settings", "points"));
    m_sizes = new FontSizeList(m_size);
    m_lineHeight = number(fonts, QT_TRANSLATE_NOOP("Settings", "Line height:"), "%", line_height::least, line_height::most, line_height::least);
    m_lineHeight->setSingleStep(line_height::step);
    m_themesDecide = tick(fonts, QT_TRANSLATE_NOOP("Settings", "Allow themes to override these settings"), true);
    connect(m_family, &QComboBox::activated, this, [this] {
        m_shown.family = m_family->currentData().toString();
        emit changed();
    });
    connect(m_sizes, &FontSizeList::taken, this, [this](std::optional<int> size) {
        if (size && *size != m_shown.size) {
            m_shown.size = *size;
            emit changed();
        }
    });
    connect(m_sizes, &FontSizeList::typingEnded, this, [this] { m_sizes->show(m_shown.size, false); });
    connect(m_lineHeight, &QSpinBox::valueChanged, this, [this](int percent) {
        m_shown.lineHeight = percent;
        emit changed();
    });
    connect(m_themesDecide, &QCheckBox::toggled, this, [this](bool isOn) {
        m_shown.themesDecide = isOn;
        emit changed();
    });
    // Fonts installed since the start: Settings looks for them every time it opens.
    connect(&InstalledFonts::instance(), &InstalledFonts::changed, this, &ColorsPage::fillFamilies);
    showFont(m_styler.textFont());
}

void ColorsPage::showFont(const TextFont &font)
{
    m_shown = font;
    fillFamilies();
    m_sizes->show(font.size, false);
    const QSignalBlocker quietHeight(m_lineHeight);
    m_lineHeight->setValue(font.lineHeight);
    const QSignalBlocker quietTick(m_themesDecide);
    m_themesDecide->setChecked(font.themesDecide);
}

void ColorsPage::fillFamilies()
{
    const QSignalBlocker quiet(m_family);
    m_family->clear();
    for (const QString &family : InstalledFonts::instance().families())
        m_family->addItem(family, family);
    int place = m_family->findData(m_shown.family, Qt::UserRole, Qt::MatchFixedString);
    if (place < 0) {
        place = 0;
        m_family->insertItem(place, QCoreApplication::translate("Settings", "%1 (not on this computer)").arg(m_shown.family), m_shown.family);
    }
    m_family->setCurrentIndex(place);
}

bool ColorsPage::hasChanges() const
{
    return m_shown != m_styler.textFont() || m_styler.modeThemes() != m_saved || (m_selectionBefore && m_styler.look().hasOwnSelectionColor != *m_selectionBefore);
}

void ColorsPage::save()
{
    m_saved = m_styler.modeThemes();
    m_settings.setValue(lightKey, m_saved.light);
    m_settings.setValue(darkKey, m_saved.dark);
    if (m_selectionBefore)
        keepSelectionColor(m_settings, m_styler.look());
    m_selectionBefore.reset();
    m_styler.setTextFont(m_shown);
    text_font::keep(m_settings, m_shown);
}

void ColorsPage::revert()
{
    if (m_selectionBefore)
        setSelectionColor(*m_selectionBefore);
    m_selectionBefore.reset();
    use(m_saved);
    showFont(m_styler.textFont());
}

void ColorsPage::write(QSettings &settings) const
{
    settings.setValue(lightKey, m_styler.modeThemes().light);
    settings.setValue(darkKey, m_styler.modeThemes().dark);
    keepSelectionColor(settings, m_styler.look());
    text_font::keep(settings, m_shown);
}

QString ColorsPage::importNote() const
{
    QStringList sentences;
    for (const QString &name : m_missing) {
        if (const QString sentence = tr("The theme \"%1\" isn't there. The default theme is used instead.").arg(name); !sentences.contains(sentence))
            sentences.append(sentence);
    }
    return sentences.join(QLatin1Char('\n'));
}

void ColorsPage::load(const QSettings &settings)
{
    const QStringList names = m_styler.themeNames();  // with those of an import that is not saved yet
    m_missing.clear();
    const auto kept = [&](const QString &key, const QString &byDefault) {
        const QString name = settings.value(key, byDefault).toString();
        if (names.contains(name))
            return name;
        m_missing.append(text_themes::shownName(name));
        return byDefault;
    };
    if (!m_selectionBefore)
        m_selectionBefore = m_styler.look().hasOwnSelectionColor;
    setSelectionColor(keptTextLook(&settings).hasOwnSelectionColor);
    use({kept(lightKey, text_themes::lightDefault), kept(darkKey, text_themes::darkDefault)});
    showFont(text_font::kept(&settings));
    emit changed();
}

void ColorsPage::restoreDefaults()
{
    use({});
    showFont({});
    emit changed();
}

QComboBox *ColorsPage::lightList() const
{
    return m_light;
}

QComboBox *ColorsPage::darkList() const
{
    return m_dark;
}

void ColorsPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
}

void ColorsPage::use(const ModeThemes &themes)
{
    m_styler.setModeThemes(themes);
    const QSignalBlocker quietLight(m_light);
    const QSignalBlocker quietDark(m_dark);
    m_light->setCurrentIndex(m_light->findData(themes.light));
    m_dark->setCurrentIndex(m_dark->findData(themes.dark));
    emit changed();
}

void ColorsPage::setSelectionColor(bool isOn)
{
    TextLook look = m_styler.look();
    look.hasOwnSelectionColor = isOn;
    m_styler.setLook(look);
}

void ColorsPage::showTexts()
{
    setGroupHeading(m_light, tr("Theme in light mode"));
    setGroupHeading(m_dark, tr("Theme in dark mode"));
    for (QComboBox *list : {m_light, m_dark}) {
        for (int index = 0; index < list->count(); ++index)
            list->setItemText(index, text_themes::shownName(list->itemData(index).toString()));
    }
}

} // namespace chrono_text
