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


#pragma once

#include "chrono/look/c_custom_ui_theme.h"
#include "chrono/look/theme.h"
#include "chrono_library.h"

#include <QObject>

#include <optional>

// --- Version ------------------------------------------------------------
// appearance.h 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.162: Comment: the window is called Preferences
// v1.0.133: Uses the Chrono C++ library
// v0.1.66: Import and Export
// v0.0.35: CHANGED FROM THE SHARED COPY: keeps the program's font and style when the desktop sets its own
// v0.0.30: CHANGED FROM THE SHARED COPY: the languages this version has a translation of
// v0.0.6: Copied from Chrono IP Scanner 1.5.131

class QSettings;

namespace chrono_text {

// The theme, the scale and the language the program is shown in. What is
// chosen is shown at once, and kept only when it is saved.
class Appearance : public QObject
{
    Q_OBJECT

public:
    // Puts what the settings say in use, and follows the system's theme while that is chosen. A theme asked for
    // (--dark, --light) is shown instead of the stored one; it is stored only when the settings are saved.
    explicit Appearance(QSettings& settings, std::optional<Theme> asked = std::nullopt, QObject* parent = nullptr);

    Theme theme() const { return m_theme; }
    void setTheme(Theme theme);
    // The colors of Theme::Custom. New ones, and the former ones, show with the next setTheme(Theme::Custom).
    CCustomUiTheme& custom() { return m_custom; }
    int scale() const;
    void setScale(int percent);
    // "en_US"; shown at once in every window (cpp-application-requirements.md, section 8.1)
    QString language() const { return m_language; }
    void setLanguage(const QString& language);

    // The theme is not kept while the colors of Custom are not.
    void save();
    // The values in use, into these settings.
    void write(QSettings& settings) const;
    struct Values
    {
        Theme theme = Theme::System;
        QString language{};
        int scale = 100;
    };
    // What these settings say, without putting anything in use; a value that is not there or not allowed is the default.
    static Values kept(const QSettings& settings);

    struct Language
    {
        QString code{};
        QString name{}; // in the language itself
    };
    // The languages this version has a translation of, and US English.
    static QList<Language> languages();
    // The language these settings choose, without putting anything in use.
    static QString languageOf(const QSettings& settings);
    // The language of a first start: the computer's (a QLocale name such as nl_NL) when the program has it.
    static QString defaultLanguage(const QString& computer, const QList<Language>& known = languages());

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    // The colors or the theme changed; what keeps colors of its own makes them again.
    void themeChanged();
    void scaleChanged();
private:
    // All but the theme.
    void writeOthers(QSettings& settings) const;
    void showTheme();
    void useProgramStyle();

    QSettings& m_settings;
    CCustomUiTheme m_custom;
    Theme m_theme = Theme::System;
    QString m_language;
};

} // namespace chrono_text
