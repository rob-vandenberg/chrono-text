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

#include "settings_pages/theme_choice_page.h"

#include "documents/line_spacing.h"
#include "editor_themes/text_theme.h"
#include "settings/installed_fonts.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "settings_pages/font_family_list.h"
#include "printing/print_settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <tuple>

// --- Version ------------------------------------------------------------
// theme_choice_page.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.160: Files with clear names and places
// v1.2.158: The group with the font has the title Text area font
// v1.2.155: Each mode has its own themes to choose from
// v1.0.148: Line spacing, 0 to 20; Font family, Font size and Line spacing are grey with the theme's value where the theme in use sets it
// v1.0.147: Font size is a number field like Line height, 4 to 72 points as on the Printing page; a change shows at once
// v1.0.137: Restore Defaults sets the text area scaling to the standard level, +1
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.122: Text area scaling has the slider of User-interface scaling
// v0.2.121: The group Text area scaling, under the font group
// v0.2.116: The font group works at once; the list of fonts is a FontFamilyList, with Only monospaced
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

constexpr int themesShown = 20;  // before the list needs a scroll bar, as the language list
const QString lightKey = QStringLiteral("editor/light-mode-colors");
const QString darkKey = QStringLiteral("editor/dark-mode-colors");
const QString highContrastLightKey = QStringLiteral("editor/high-contrast-light-colors");
const QString highContrastDarkKey = QStringLiteral("editor/high-contrast-dark-colors");

// The kept theme, or the default one when its file is gone.
QString keptTheme(const QSettings &settings, const QString &key, const QString &byDefault)
{
    const QString kept = text_themes::savedName(settings.value(key, byDefault).toString());
    return text_themes::names().contains(kept) ? kept : byDefault;
}

} // namespace

ModeThemes keptModeThemes(const QSettings *settings)
{
    if (settings == nullptr)
        return {};
    return {keptTheme(*settings, lightKey, text_themes::lightDefault), keptTheme(*settings, darkKey, text_themes::darkDefault),
            keptTheme(*settings, highContrastLightKey, text_themes::highContrastLightDefault), keptTheme(*settings, highContrastDarkKey, text_themes::highContrastDarkDefault)};
}

const QString &themeKeyOf(TextMode mode)
{
    switch (mode) {
    case TextMode::Light:
        break;
    case TextMode::Dark:
        return darkKey;
    case TextMode::HighContrastLight:
        return highContrastLightKey;
    case TextMode::HighContrastDark:
        return highContrastDarkKey;
    }
    return lightKey;
}

void keepModeThemes(QSettings &settings, const ModeThemes &themes)
{
    for (const TextMode mode : {TextMode::Light, TextMode::Dark, TextMode::HighContrastLight, TextMode::HighContrastDark})
        settings.setValue(themeKeyOf(mode), themes.of(mode));
}

void nameThemeFiles(QVariantMap &values)
{
    for (const QString &key : {lightKey, darkKey, highContrastLightKey, highContrastDarkKey}) {
        if (values.contains(key))
            values[key] = text_themes::savedName(values[key].toString());
    }
}

void forgetTheme(QSettings &settings, const QString &name)
{
    for (const QString &key : {lightKey, darkKey, highContrastLightKey, highContrastDarkKey}) {
        if (text_themes::savedName(settings.value(key).toString()) == name)
            settings.remove(key);
    }
}

void renameKeptTheme(QSettings &settings, const QString &from, const QString &to)
{
    for (const QString &key : {lightKey, darkKey, highContrastLightKey, highContrastDarkKey}) {
        if (text_themes::savedName(settings.value(key).toString()) == from)
            settings.setValue(key, to);
    }
}

ThemeChoicePage::ThemeChoicePage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Theme"), {QStringLiteral("Style Configurator"), QStringLiteral("Editing 1")})
    , m_styler(styler)
    , m_settings(settings)
    , m_saved(styler.modeThemes())
    , m_light(new QComboBox)
    , m_dark(new QComboBox)
    , m_highContrastLight(new QComboBox)
    , m_highContrastDark(new QComboBox)
{
    for (QComboBox *list : {m_light, m_dark, m_highContrastLight, m_highContrastDark}) {
        list->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        list->setMaxVisibleItems(themesShown);
        addGroup(QString())->addWidget(list, 0, Qt::AlignLeft);
        connect(list, &QComboBox::activated, this, [this] {
            m_styler.setModeThemes({m_light->currentData().toString(), m_dark->currentData().toString(), m_highContrastLight->currentData().toString(),
                                    m_highContrastDark->currentData().toString()});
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
    addScalingGroup();
    connect(&m_styler, &TextStyler::themeRenamed, this, [this](const QString &from, const QString &to) {
        for (QString *each : m_saved.all()) {
            if (*each == from)
                *each = to;
        }
    });
    // The Theme Editor made, imported, renamed or deleted one.
    connect(&m_styler, &TextStyler::themesChanged, this, [this] {
        const QStringList names = m_styler.themeNames();
        ModeThemes defaults;
        for (std::size_t mode = 0; mode < m_saved.all().size(); ++mode) {
            if (!names.contains(*m_saved.all()[mode]))
                *m_saved.all()[mode] = *defaults.all()[mode];
        }
        fillLists();
        emit changed();
    });
}

void ThemeChoicePage::fillLists()
{
    const ModeThemes &chosen = m_styler.modeThemes();
    for (const auto &[list, mode] : {std::pair(m_light, TextMode::Light), std::pair(m_dark, TextMode::Dark), std::pair(m_highContrastLight, TextMode::HighContrastLight),
                                    std::pair(m_highContrastDark, TextMode::HighContrastDark)}) {
        const QSignalBlocker quiet(list);
        list->clear();
        for (const QString &name : m_styler.themeNames(mode))
            list->addItem(text_themes::shownName(name), name);
        list->setCurrentIndex(list->findData(chosen.of(mode)));
    }
}

void ThemeChoicePage::addFontGroup()
{
    QVBoxLayout *fonts = group(QT_TRANSLATE_NOOP("Settings", "Text area font"));
    m_family = list(fonts, QT_TRANSLATE_NOOP("Settings", "Font family:"), {}, -1);
    m_family->setMaxVisibleItems(themesShown);
    m_onlyMonospaced = tickBeside(m_family, QT_TRANSLATE_NOOP("Settings", "Only monospaced"), true);
    m_families = new FontFamilyList(m_family, m_onlyMonospaced, m_settings);
    m_size = number(fonts, QT_TRANSLATE_NOOP("Settings", "Font size:"), QT_TRANSLATE_NOOP("Settings", "points"), PrintSettings::leastSize,
                    PrintSettings::mostSize, PrintSettings::leastSize);
    m_lineSpacing = number(fonts, QT_TRANSLATE_NOOP("Settings", "Line spacing:"), nullptr, line_spacing::least, line_spacing::most, line_spacing::least);
    m_lineSpacing->setSingleStep(line_spacing::step);
    m_themesDecide = tick(fonts, QT_TRANSLATE_NOOP("Settings", "Allow themes to override these settings"), true);
    connect(m_family, &QComboBox::activated, this, [this] {
        m_shown.family = m_families->chosen();
        takeFont();
    });
    connect(m_size, &QSpinBox::valueChanged, this, [this](int size) {
        m_shown.size = size;
        takeFont();
    });
    connect(m_lineSpacing, &QSpinBox::valueChanged, this, [this](int pixels) {
        m_shown.lineSpacing = pixels;
        takeFont();
    });
    connect(m_themesDecide, &QCheckBox::toggled, this, [this](bool isOn) {
        m_shown.themesDecide = isOn;
        takeFont();
        showFontFields();
    });
    // Another theme, or a change of it in the Theme Editor, can set other values.
    connect(&m_styler, &TextStyler::themeChanged, this, &ThemeChoicePage::showFontFields);
    m_savedFont = m_styler.textFont();
    showFont(m_savedFont);
}

void ThemeChoicePage::addScalingGroup()
{
    m_scaling = new CScaleSlider(text_scaling::least, text_scaling::most, 1, [](int level) {
        const QString number = level > 0 ? QStringLiteral("+%1").arg(level) : level < 0 ? QStringLiteral("\u2212%1").arg(-level) : QStringLiteral("0");
        return QCoreApplication::translate("Settings", "%1 points").arg(number);
    });
    m_scaling->slider()->setLargerTick(0);
    guardFromWheel(m_scaling->slider());
    group(QT_TRANSLATE_NOOP("Settings", "Text area scaling"))->addWidget(m_scaling);
    TextScaling &scaling = m_styler.scaling();
    m_savedLevel = scaling.level();
    showOnSlider(m_savedLevel);
    connect(m_scaling->slider(), &QSlider::valueChanged, this, [this](int level) {
        m_isSliding = true;
        m_styler.scaling().setLevel(level);
        m_isSliding = false;
        emit changed();
    });
    // Zoom In, Zoom Out and Restore Default Zoom keep the level at once: the window shows it as saved.
    connect(&scaling, &TextScaling::levelChanged, this, [this](int level) {
        if (m_isSliding)
            return;
        showOnSlider(level);
        m_savedLevel = level;
        emit changed();
    });
}

void ThemeChoicePage::showLevel(int level)
{
    showOnSlider(level);
    m_isSliding = true;
    m_styler.scaling().setLevel(level);
    m_isSliding = false;
}

void ThemeChoicePage::showOnSlider(int level)
{
    const QSignalBlocker quiet(m_scaling->slider());
    m_scaling->slider()->setValue(level);
    m_scaling->showValue();
}

void ThemeChoicePage::takeFont()
{
    m_styler.setTextFont(m_shown);
    emit changed();
}

void ThemeChoicePage::showFont(const TextFont &font)
{
    m_shown = font;
    {
        const QSignalBlocker quietTick(m_themesDecide);
        m_themesDecide->setChecked(font.themesDecide);
    }
    if (m_styler.textFont() != font)
        m_styler.setTextFont(font);
    showFontFields();
}

void ThemeChoicePage::showFontFields()
{
    // While themes decide, what the theme in use sets itself is shown grey: Settings' value doesn't count there.
    const text_font::ThemeValues theme = m_shown.themesDecide ? text_font::ofTheme(m_styler.ownTheme()) : text_font::ThemeValues();
    const QString family = theme.family.value_or(m_shown.family);
    if (m_family->currentData().toString() != family)
        m_families->show(family);
    setUsable(m_family, !theme.family);
    // Only what differs is set: setting a field again rewrites its text, and would undo a number being typed.
    for (const auto &[box, own, value] : {std::tuple(m_size, theme.size, m_shown.size), std::tuple(m_lineSpacing, theme.lineSpacing, m_shown.lineSpacing)}) {
        const QSignalBlocker quiet(box);
        if (const int shown = own.value_or(value); box->value() != shown)
            box->setValue(shown);
        setUsable(box, !own);
    }
}

bool ThemeChoicePage::hasChanges() const
{
    return m_shown != m_savedFont || m_scaling->slider()->value() != m_savedLevel || m_styler.modeThemes() != m_saved || (m_selectionBefore && m_styler.look().hasOwnSelectionColor != *m_selectionBefore);
}

void ThemeChoicePage::save()
{
    m_saved = m_styler.modeThemes();
    keepModeThemes(m_settings, m_saved);
    if (m_selectionBefore)
        keepSelectionColor(m_settings, m_styler.look());
    m_selectionBefore.reset();
    m_savedFont = m_shown;
    text_font::keep(m_settings, m_shown);
    m_savedLevel = m_scaling->slider()->value();
    text_scaling::keep(m_settings, m_savedLevel);
}

void ThemeChoicePage::revert()
{
    if (m_selectionBefore)
        setSelectionColor(*m_selectionBefore);
    m_selectionBefore.reset();
    use(m_saved);
    showFont(m_savedFont);
    showLevel(m_savedLevel);
}

void ThemeChoicePage::write(QSettings &settings) const
{
    keepModeThemes(settings, m_styler.modeThemes());
    keepSelectionColor(settings, m_styler.look());
    text_font::keep(settings, m_shown);
    text_font::keepOnlyMonospaced(settings, m_onlyMonospaced->isChecked());
    text_scaling::keep(settings, m_scaling->slider()->value());
}

QString ThemeChoicePage::importNote() const
{
    QStringList sentences;
    for (const QString &name : m_missing) {
        if (const QString sentence = tr("The theme \"%1\" isn't there. The default theme is used instead.").arg(name); !sentences.contains(sentence))
            sentences.append(sentence);
    }
    return sentences.join(QLatin1Char('\n'));
}

void ThemeChoicePage::load(const QSettings &settings)
{
    const QStringList names = m_styler.themeNames();  // with those of an import that is not saved yet
    m_missing.clear();
    const auto kept = [&](const QString &key, const QString &byDefault) {
        const QString name = text_themes::savedName(settings.value(key, byDefault).toString());
        if (names.contains(name))
            return name;
        m_missing.append(text_themes::shownName(name));
        return byDefault;
    };
    if (!m_selectionBefore)
        m_selectionBefore = m_styler.look().hasOwnSelectionColor;
    setSelectionColor(keptTextLook(&settings).hasOwnSelectionColor);
    use({kept(lightKey, text_themes::lightDefault), kept(darkKey, text_themes::darkDefault), kept(highContrastLightKey, text_themes::highContrastLightDefault),
         kept(highContrastDarkKey, text_themes::highContrastDarkDefault)});
    showFont(text_font::kept(&settings));
    m_onlyMonospaced->setChecked(text_font::onlyMonospaced(&settings));
    showLevel(text_scaling::kept(settings));
    emit changed();
}

void ThemeChoicePage::restoreDefaults()
{
    use({});
    showFont({});
    m_onlyMonospaced->setChecked(true);
    showLevel(text_scaling::standard);
    emit changed();
}

QComboBox *ThemeChoicePage::lightList() const
{
    return m_light;
}

QComboBox *ThemeChoicePage::darkList() const
{
    return m_dark;
}

void ThemeChoicePage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
}

void ThemeChoicePage::use(const ModeThemes &themes)
{
    m_styler.setModeThemes(themes);
    fillLists();
    emit changed();
}

void ThemeChoicePage::setSelectionColor(bool isOn)
{
    TextLook look = m_styler.look();
    look.hasOwnSelectionColor = isOn;
    m_styler.setLook(look);
}

void ThemeChoicePage::showTexts()
{
    setGroupHeading(m_light, tr("Theme in light mode"));
    setGroupHeading(m_dark, tr("Theme in dark mode"));
    setGroupHeading(m_highContrastLight, tr("Theme in high-contrast light"));
    setGroupHeading(m_highContrastDark, tr("Theme in high-contrast dark"));
    for (QComboBox *list : {m_light, m_dark, m_highContrastLight, m_highContrastDark}) {
        for (int index = 0; index < list->count(); ++index)
            list->setItemText(index, text_themes::shownName(list->itemData(index).toString()));
    }
}

} // namespace chrono_text
