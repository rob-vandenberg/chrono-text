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


#include "settings/appearance.h"

#include "documents/tab_room_style.h"
#include "language_switch.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_style.h"
#include "chrono/look/ui_theme_file.h"
#include "chrono/look/underlined_letters.h"
#include "settings/settings_folder.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QFont>
#include <QLocale>
#include <QSettings>
#include <QStyleFactory>
#include <QStyleHints>
#include <QWidget>

#include <algorithm>
#include <iterator>

// --- Version ------------------------------------------------------------
// appearance.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.3.181: The room around what is in a tab: TabRoomStyle
// v1.2.162: Comment: the window is called Preferences
// v1.1.153: The library shows the theme: its colours, the palette and that of the menus
// v1.0.133: Uses the Chrono C++ library
// v0.2.112: The underlined letters show only while Alt is held
// v0.1.66: Import and Export
// v0.0.35: CHANGED FROM THE SHARED COPY: the program's font and style hold for every widget, whatever the desktop sets
// v0.0.30: CHANGED FROM THE SHARED COPY: only the languages this version has a translation of are shown or chosen
// v0.0.6: Copied from Chrono IP Scanner 1.5.131

namespace chrono_text {

namespace {

// The group "appearance", never "general": Qt writes that one as [%General] and reads it back as "General", so the
// program would never find its own values (Chrono Rename's D-011).
const QString appearanceGroup = QStringLiteral("appearance/");
constexpr QLatin1StringView themeField("theme");
constexpr QLatin1StringView scaleField("scale");
constexpr QLatin1StringView languageField("language");

QVariant keptValue(const QSettings& settings, QLatin1StringView name, const QVariant& byDefault = {})
{
    return settings.value(appearanceGroup + name, byDefault);
}
constexpr int standardScale = 100;

} // namespace

Appearance::Appearance(QSettings& settings, std::optional<Theme> asked, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(asked.value_or(themeFromName(keptValue(settings, themeField).toString())))
    , m_language(languageOf(settings))
{
    QString problem;
    m_keptCustom = loadUiTheme(customFile(), &problem);
    setCustomColours(m_keptCustom);
    // Its file is gone or broken.
    if (m_theme == Theme::Custom && !m_keptCustom)
        m_theme = Theme::System;
    useProgramStyle();
    UnderlinedLetters::follow();
    // A value that is not a number gives the standard size, never the smallest.
    bool isNumber = false;
    const int scale = keptValue(settings, scaleField, standardScale).toInt(&isNumber);
    setProgramScale(isNumber ? scale : standardScale);
    // The first start of each person chooses the language once (section 8.1 item 8): it is kept from then on.
    if (!settings.contains(appearanceGroup + languageField)) {
        settings.setValue(appearanceGroup + languageField, m_language);
    }
    showTheme();
    qApp->installEventFilter(this);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_theme == Theme::System) {
            showTheme();
        }
    });
}

void Appearance::useProgramStyle()
{
    if (qobject_cast<ScaledStyle*>(QApplication::style()) == nullptr) {
        QApplication::setStyle(new ScaledStyle(new TabRoomStyle(QStyleFactory::create(QStringLiteral("Fusion")))));
    }
    // setStyle() gives each kind of widget the desktop's own font for it (menus, tooltips, lists, buttons and more),
    // over the program's font. Setting the program's font takes every one of those away.
    QApplication::setFont(scaledFont(programFontAtFullSize()));
    // Qt tells the widgets there are already only when the program's font itself is another one.
    const QWidgetList widgets = QApplication::allWidgets();
    for (QWidget* widget : widgets) {
        QEvent change(QEvent::ApplicationFontChange);
        QCoreApplication::sendEvent(widget, &change);
    }
    // A desktop whose widget style changes gives every running program that style: the program puts its own back.
    connect(QApplication::style(), &QObject::destroyed, this, [this] {
        useProgramStyle();
        showTheme();
    }, Qt::QueuedConnection);
}

// A desktop whose font changes gives every running program that font: the program puts its own back.
bool Appearance::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationFontChange) {
        QMetaObject::invokeMethod(this, [] {
            const QFont font = scaledFont(programFontAtFullSize());
            if (QApplication::font() != font) {
                QApplication::setFont(font);
            }
        }, Qt::QueuedConnection);
    }
    return QObject::eventFilter(watched, event);
}

QList<Appearance::Language> Appearance::languages()
{
    // Each language named in its own language, never translated, so a person finds their own whatever the program
    // shows (as in Chrono Viewer); in the order of those names.
    const QList<Language> everyProgram = {
        {.code = QStringLiteral("da"), .name = QStringLiteral("Dansk")},
        {.code = QStringLiteral("de"), .name = QStringLiteral("Deutsch")},
        {.code = QStringLiteral("en_GB"), .name = QStringLiteral("English (United Kingdom)")},
        {.code = QStringLiteral("en_US"), .name = QStringLiteral("English (United States)")},
        {.code = QStringLiteral("es"), .name = QStringLiteral("Español")},
        {.code = QStringLiteral("fr"), .name = QStringLiteral("Français")},
        {.code = QStringLiteral("it"), .name = QStringLiteral("Italiano")},
        {.code = QStringLiteral("nl"), .name = QStringLiteral("Nederlands")},
        {.code = QStringLiteral("nb"), .name = QStringLiteral("Norsk bokmål")},
        {.code = QStringLiteral("pt_PT"), .name = QStringLiteral("Português (Portugal)")},
        {.code = QStringLiteral("fi"), .name = QStringLiteral("Suomi")},
        {.code = QStringLiteral("sv"), .name = QStringLiteral("Svenska")},
        {.code = QStringLiteral("ja"), .name = QStringLiteral("日本語")},
    };
    // Only those this version has a translation of (cpp-application-requirements.md, section 8.1 items 1 and 8).
    QList<Language> carried;
    std::copy_if(everyProgram.cbegin(), everyProgram.cend(), std::back_inserter(carried),
                 [](const Language& language) { return isLanguageCarried(language.code); });
    return carried;
}

QString Appearance::defaultLanguage(const QString& computer, const QList<Language>& known)
{
    // The computer's language when the program has it, else US English (cpp-application-requirements.md, section 8.1
    // item 8): first the language with its country (en_GB, pt_PT), then the language alone (nl_BE gives nl).
    const auto has = [&known](const QString& code) {
        return std::any_of(known.cbegin(), known.cend(), [&code](const Language& language) { return language.code == code; });
    };
    if (has(computer)) {
        return computer;
    }
    const QString alone = computer.section(QLatin1Char('_'), 0, 0);
    // English and Portuguese are kept by their country: another English is US English, Brazilian is not pt_PT.
    if (alone != QLatin1String("en") && alone != QLatin1String("pt") && has(alone)) {
        return alone;
    }
    // Norwegian without its written form is Bokmål.
    if (alone == QLatin1String("no") && has(QStringLiteral("nb"))) {
        return QStringLiteral("nb");
    }
    return QStringLiteral("en_US");
}

QString Appearance::languageOf(const QSettings& settings)
{
    const QString kept = keptValue(settings, languageField, defaultLanguage(QLocale::system().name())).toString();
    // A language this version does not have shows US English.
    const QList<Language> known = languages();
    const bool isKnown = std::any_of(known.cbegin(), known.cend(), [&kept](const Language& language) {
        return language.code == kept;
    });
    return isKnown ? kept : QStringLiteral("en_US");
}

void Appearance::showTheme()
{
    // The colours the library paints with, the palette of every window, and that of its menus and dropdown lists.
    useTheme(m_theme);
    emit themeChanged();
}

void Appearance::setTheme(Theme theme)
{
    if (theme != m_theme || (theme == Theme::Custom && m_showsOlderCustom)) {
        m_showsOlderCustom = false;
        m_theme = theme;
        showTheme();
    }
}

QString Appearance::customFile()
{
    return settings_folder::folder() + QStringLiteral("ui-themes/custom.json");
}

void Appearance::showCustom(const ColourTable& colours)
{
    setCustomColours(colours);
    m_isCustomNew = true;
    m_theme = Theme::Custom;
    m_showsOlderCustom = false;
    showTheme();
}

void Appearance::putBackCustom()
{
    setCustomColours(m_keptCustom);
    m_isCustomNew = false;
    m_showsOlderCustom = true;
}

void Appearance::save()
{
    if (m_isCustomNew) {
        QString problem;
        const QString file = customFile();
        if (!QDir().mkpath(QFileInfo(file).absolutePath())
            || !saveUiTheme(file, *customColours(), QStringLiteral("Chrono Text"), QCoreApplication::applicationVersion(), &problem)) {
            // Everything else is kept, and the theme stays the former one.
            writeOthers(m_settings);
            emit customNotKept(file);
            return;
        }
        m_keptCustom = customColours();
        m_isCustomNew = false;
    }
    write(m_settings);
}

int Appearance::scale() const
{
    return programScale();
}

void Appearance::setScale(int percent)
{
    if (validProgramScale(percent) != programScale()) {
        setProgramScale(percent);
        emit scaleChanged();
    }
}

void Appearance::setLanguage(const QString& language)
{
    m_language = language;
    showLanguage(language);
}

void Appearance::write(QSettings& settings) const
{
    settings.setValue(appearanceGroup + themeField, themeName(m_theme));
    writeOthers(settings);
}

void Appearance::writeOthers(QSettings& settings) const
{
    settings.setValue(appearanceGroup + scaleField, scale());
    settings.setValue(appearanceGroup + languageField, m_language);
}

Appearance::Values Appearance::kept(const QSettings& settings)
{
    bool isNumber = false;
    const int scale = keptValue(settings, scaleField, standardScale).toInt(&isNumber);
    return {.theme = themeFromName(keptValue(settings, themeField).toString()), .language = languageOf(settings),
            .scale = isNumber ? validProgramScale(scale) : standardScale};
}

} // namespace chrono_text
