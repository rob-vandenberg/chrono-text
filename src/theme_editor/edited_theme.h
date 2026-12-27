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

#include "documents/text_styler.h"
#include "editor_themes/all_styles.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/theme_changes.h"

#include <QMap>
#include <QObject>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>
#include <tuple>
#include <vector>

class QSettings;

// --- Version ------------------------------------------------------------
// edited_theme.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Every part of the text area can differ per language; VS Code themes can be imported and exported
// v1.2.160: Files with clear names and places
// v1.2.155: A new theme that gives nothing itself
// v1.2.155: Changes what the theme itself gives; a color that was switched off comes back until the theme is saved
// v0.2.116: The settings, for the lists of fonts
// v0.2.101: Whether selected text has the color of the theme; what a part looks like without its color
// v0.2.99: Parts that a theme file doesn't have yet
// v0.1.62: Rename
// v0.1.61: The user's own themes
// v0.1.60: Initial release

namespace chrono_text {


// A part of a text that a theme gives a look: a style of a language, or a global one, also a standard color (standard_colors.h). A global one can be
// that of one language alone.
struct ThemePart {
    QString language;  // empty: a global style of all languages
    int style = 0;     // of a language
    QString name;      // of a global style, in the theme file

    bool isGlobal() const { return language.isEmpty() || !name.isEmpty(); }
    // The same global style for one language alone, or with an empty name for all of them.
    ThemePart in(const QString &other) const { return {other, 0, name}; }

    bool operator==(const ThemePart &) const = default;
};

// The default style of a theme, for all languages or for one.
ThemePart normalText(const QString &language = {});
// Its text color counts only when the user chose so, whatever the theme is.
ThemePart selectedText();
// Whether a language can have the global style for itself: it belongs to the text area, not to the tabs or to the theme as a whole.
bool canBeOfOneLanguage(const QString &name);
// What shows in place of a color of a part when that is off; none when it isn't the same everywhere.
std::optional<QColor> colorWithout(const TextTheme &theme, const ThemePart &part, part_colors::Kind kind);

// The theme that the Theme Editor changes, with the values for all styles. Every change shows at once in all tabs.
class EditedTheme : public QObject
{
    Q_OBJECT

public:
    EditedTheme(TextStyler &styler, QSettings &settings, QObject *parent);

    // Edits another theme; what was not saved of the one before is gone.
    void open(const QString &name);
    // The tabs show the theme in use again.
    void close();
    const QString &name() const { return m_name; }
    // What was changed and not saved, of every theme.
    ThemeChanges &changes() { return m_changes; }
    const TextTheme &theme();
    TextStyler &styler() const { return m_styler; }
    QSettings &settings() const { return m_settings; }
    bool isDamaged();

    // What the theme gives itself, and that of one part; each value it leaves out has its box off.
    const LayeredTheme &layers();
    PartValues own(const ThemePart &part);
    // Whether the theme itself has the color, and what shows in its place when it hasn't: the color of the layer above; none when it isn't the same
    // everywhere.
    bool hasOwnColor(const ThemePart &part, part_colors::Kind kind);
    std::optional<QColor> colorAbove(const ThemePart &part, part_colors::Kind kind);
    // The style of a part with everything that the layers give it; null when it has none.
    const ThemeStyle *style(const ThemePart &part);
    void change(const ThemePart &part, const std::function<void(PartValues &)> &one);
    void setColor(const ThemePart &part, part_colors::Kind kind, const QColor &color);
    // Switched on, a color is the one it had before it was switched off, until the theme is saved; else the one that shows, so that nothing changes on
    // screen; and when that isn't one color, `start`.
    void switchOn(const ThemePart &part, const std::vector<part_colors::Kind> &kinds, const QColor &start);
    void switchOff(const ThemePart &part, const std::vector<part_colors::Kind> &kinds);
    const AllStyles &allStyles() const;
    void setAllStyles(const AllStyles &styles);
    // Whether selected text has the text color of the theme, in every theme.
    bool hasSelectionColor();
    void setSelectionColor(bool isOn);

    bool hasChanges() const;
    // Gives the files that could not be written; their changes stay.
    QStringList save();
    void revert();
    bool canBeRestored();
    void restore();

    // Saves what the window shows as a new theme, and goes on with that one. False when the file can't be written.
    bool saveAs(const QString &fileName);
    // Makes a new theme with every box off, and goes on with that one. What was not saved is gone. False when the file can't be written.
    bool makeNew(const QString &fileName, bool isDark);
    // Edits a theme from elsewhere under this name, as a change: save() writes its file, and uses it for the mode that it is for when that is asked;
    // revert() goes back to the theme that was edited before. More than one can come together; the last one is edited.
    void showImported(const QString &fileName, const LayeredTheme &theme, bool isForItsMode);
    // Other settings came, and are kept already: the choices here that are not of one theme are those now.
    void takeKeptChoices();
    // The settings that came with imported themes choose these for their modes, which counts when the themes are saved.
    void chooseWhenSaved(const QMap<TextMode, QString> &names) { m_toChoose = names; }
    // As ThemeChanges::unsaved().
    std::map<QString, std::optional<LayeredTheme>> unsaved() const { return m_changes.unsaved(); }
    // Whether there are such themes that are not saved yet.
    bool hasImported() const { return !m_imported.isEmpty(); }
    // Whether one of them is another theme than the one that is edited.
    bool hasOtherImported() const { return m_imported.size() > (m_imported.contains(m_name) ? 1 : 0); }
    // Theme files came or were replaced: edits this one as its file has it.
    void openAgain(const QString &name);
    // Deletes a theme of the user's own. A mode that used it has its default theme again; the theme in use is edited then.
    bool remove();
    // Gives a theme of the user's own another file name. Its unsaved changes stay, and who used it uses it on.
    bool rename(const QString &fileName);

signals:
    void changed();

private:
    void keepChoices();
    void useImported();
    // Whether an imported theme for a mode isn't yet the one of it: also a change, when its file is here already.
    bool hasImportedToChoose() const;
    ModeThemes modesWithImported() const;
    TextStyler &m_styler;
    QSettings &m_settings;
    ThemeChanges m_changes;
    std::vector<std::tuple<ThemePart, part_colors::Kind, QColor>> m_switchedOff;
    AllStyles m_savedAll;
    std::optional<bool> m_selectionBefore;  // the choice for selected text, until this one is saved
    QString m_name;
    QStringList m_imported;
    QStringList m_forTheirModes;  // of these
    QMap<TextMode, QString> m_toChoose;
    QString m_beforeImport;  // the theme that was edited
};

} // namespace chrono_text
