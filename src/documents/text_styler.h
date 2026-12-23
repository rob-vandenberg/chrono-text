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

#include "documents/own_words.h"
#include "editor_themes/all_styles.h"
#include "documents/text_font.h"
#include "documents/text_look.h"
#include "documents/text_scaling.h"
#include "editor_themes/text_theme.h"

#include <QObject>

#include <map>
#include <optional>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_styler.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.155: The themes for the dark or for the light mode
// v1.0.148: installedFont and ownTheme
// v0.2.121: One level of text area scaling for every tab
// v0.2.116: A font that is missing becomes the one given, at last Cascadia Mono
// v0.2.115: The font, size and line height of Settings
// v0.2.114: Fonts that were installed while the program runs
// v0.2.83: Documents with two text areas
// v0.1.66: Import and Export
// v0.1.65: The font of MS-DOS Style
// v0.1.63: The user's own keywords and extensions
// v0.1.62: A theme that gets another name
// v0.1.61: Tells that there are other themes; a theme file from elsewhere can do no harm
// v0.1.60: The theme that is being edited shows in every tab
// v0.1.59: Tells that another theme is in use
// v0.1.58: Changes of a theme show at once, without reading the texts again; one value for all styles
// v0.1.56: A backslash in SQL
// v0.1.45: Tells that the theme changed
// v0.0.40: How the text area looks apart from its theme (TextLook)
// v0.0.32: The themes for light and dark mode can be chosen
// v0.0.22: The theme's extra extensions are used in recognition
// v0.0.21: The light or dark theme
// v0.0.20: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;

// Colours a text area with a theme for a language (description 03 section 3).
void applyTextTheme(ScintillaEditBase *area, const TextTheme &theme, const QString &language);
// Only its colours and fonts, for a text that has the lexer and the words of the theme already.
void applyThemeStyles(ScintillaEditBase *area, const TextTheme &theme, const QString &language);
// The font a theme names, or the program's own monospaced font when the system does not have it. A Cascadia with more signs becomes the plain one.
QString availableFont(const QString &name, const QString &instead = QStringLiteral("Cascadia Mono"));
// The font a theme names as this computer has it, a Cascadia with more signs as the plain one; empty when it has none.
QString installedFont(const QString &name);
// The style as it is used: that of MS-DOS Style has a font of its own when the theme gives it none.
ThemeStyle withFont(const QString &language, ThemeStyle style);

// The themes of the text area in light and in dark mode, by the name of their files.
struct ModeThemes {
    QString light = text_themes::lightDefault;
    QString dark = text_themes::darkDefault;
    bool operator==(const ModeThemes &) const = default;
};

// Keeps every tab coloured: a tab is coloured when it is added and whenever its language changes. The light-mode or
// the dark-mode theme is used, as Chrono's Light, Dark or Follow the system says (03 section 7).
class TextStyler : public QObject
{
    Q_OBJECT

public:
    TextStyler(DocumentTabs *tabs, bool dark, ModeThemes themes = {}, TextLook look = {}, AllStyles allStyles = {}, TextFont textFont = {});

    // The theme as it is shown, with the values for all styles.
    const TextTheme &theme() const;
    // The theme in use with the values for all styles, before Preferences › Text area › Theme gives it its font, size and line spacing.
    TextTheme ownTheme() const;
    const QString &themeInUse() const;
    // Uses this in place of the file of that theme, which is not changed, until forgetChanges().
    void showChanged(const QString &themeName, const TextTheme &theme);
    void forgetChanges(const QString &themeName);
    // Every theme by the name of its file, as text_themes::names(), also one that is used in place of a file that isn't there yet.
    QStringList themeNames() const;
    // Those for the dark or for the light mode, with the one in use there, whatever it is.
    QStringList themeNames(bool isDark) const;
    // While a theme is edited every tab shows it, whichever theme is in use; nothing: the theme in use again.
    void showEdited(const std::optional<QString> &themeName);
    bool isEditing() const { return m_edited.has_value(); }
    // A theme file came, went or was replaced: shows the theme as it is now.
    void readThemesAgain();
    // A theme file has another name: what used it, uses it on.
    void renameTheme(const QString &from, const QString &to);
    // The language of the current tab.
    QString currentLanguage() const;
    const AllStyles &allStyles() const;
    void setAllStyles(const AllStyles &styles);
    const TextFont &textFont() const;
    void setTextFont(const TextFont &font);
    // Uses the dark-mode or the light-mode theme, and colours every tab with it at once.
    void showDark(bool dark);
    const ModeThemes &modeThemes() const;
    // The themes for light and dark mode; colours every tab at once when the one in use is another.
    void setModeThemes(const ModeThemes &themes);
    const TextLook &look() const;
    // Gives every tab the look at once, and each tab added later.
    void setLook(const TextLook &look);
    // Whether a backslash in an SQL text keeps the quote after it from ending the string.
    void setSqlBackslashEscapes(bool escapes);
    // The user's own keywords: the tabs of those languages are colored again at once.
    void setOwnKeywords(const own_words::Keywords &keywords);
    // Colours every tab with another theme.
    void setTheme(const QString &themeName);
    // The level of text area scaling, the same in every tab.
    TextScaling &scaling() const { return *m_scaling; }

signals:
    // Every tab has the colours of another theme.
    void themeChanged();
    // Another theme is in use, whether it looks different or not.
    void themeInUseChanged();
    // isEditing() changed.
    void editingChanged();
    // There are other themes than before, or other ones are chosen for light or dark mode.
    void themesChanged();
    // Comes before themesChanged().
    void themeRenamed(const QString &from, const QString &to);
    void lookChanged();

private:
    const QString &shownTheme() const;
    // Shows a theme in every tab that looks different with it.
    void use(const TextTheme &theme);
    void style(Document *document);
    void styleOther(ScintillaEditBase *textArea, const Document *document) const;
    void useOwnExtensions() const;
    // Other fonts are on this computer than before.
    void showFontsAgain();
    void styleBackslash(const Document *document) const;

    DocumentTabs *m_tabs;
    bool m_dark;
    bool m_sqlBackslashEscapes = true;
    ModeThemes m_themes;
    std::optional<QString> m_edited;
    std::map<QString, TextTheme> m_changed;
    AllStyles m_allStyles;
    TextFont m_textFont;
    TextTheme m_written;  // the theme without the values for all styles
    TextTheme m_theme;
    TextLook m_look;
    std::map<Document *, QString> m_applied;
    TextScaling *m_scaling;
};

} // namespace chrono_text
