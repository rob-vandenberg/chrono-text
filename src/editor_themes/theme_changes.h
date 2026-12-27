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

#include "editor_themes/layered_theme.h"
#include "editor_themes/text_theme.h"

#include <functional>
#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// theme_changes.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A change that is in the file already
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: VS Code themes can be imported and exported
// v1.2.160: Files with clear names and places
// v1.2.155: The changes are made in the layers of a theme
// v0.1.62: A theme that gets another name
// v0.1.61: The text of a theme with its changes
// v0.1.60: What the theme was when it was opened or saved
// v0.1.58: Initial release

namespace chrono_text {

class TextStyler;

// The changes the user makes to themes. They show at once in the tabs that use the theme; save() writes them to the user's
// own copy. A shipped file is never changed.
class ThemeChanges
{
public:
    explicit ThemeChanges(TextStyler &styler);

    // The theme as the user has it now, with everything that its layers give, and what it gives itself.
    const TextTheme &theme(const QString &name);
    const LayeredTheme &layers(const QString &name);
    // The user's own file can't be read as a theme: it can only be restored.
    bool isDamaged(const QString &name);
    // A shipped theme that the user changed, or whose own copy is damaged.
    bool canBeRestored(const QString &name);
    // Only a shipped theme has defaults.
    static bool hasDefault(const QString &name);

    void change(const QString &name, const LayeredTheme &theme);
    // Something was written in the file of the theme: it is in what was saved and in what the user has now, so that it is no unsaved change. A theme
    // without a file has it as a change like any other.
    void changeSaved(const QString &name, const std::function<void(LayeredTheme &)> &one);
    // Called after such a change, which didn't come from the Theme Editor.
    void setTellChanged(std::function<void()> tell) { m_tellChanged = std::move(tell); }
    // Shows a theme that has no file yet; save() makes it.
    void add(const QString &name, const LayeredTheme &theme);
    // Whether it has no file yet.
    bool isNew(const QString &name) const;
    // Of a theme that was changed or added here.
    bool isDark(const QString &name) const;
    // The shipped theme again; the user's copy goes with save().
    void restore(const QString &name);

    bool hasChanges() const;
    // The themes with changes that save() would write, by name; nothing for one whose own copy would go.
    std::map<QString, std::optional<LayeredTheme>> unsaved() const;
    void revert();
    // The theme has another name; its changes stay.
    void rename(const QString &from, const QString &to);
    // Gives the files that could not be written; their changes stay.
    QStringList save();

private:
    struct Entry {
        LayeredTheme saved;
        LayeredTheme now;
        TextTheme shown;  // the same, complete
        std::optional<LayeredTheme> shipped;
        bool isDamaged = false;
        bool isRestored = false;  // the user's copy has to go
        bool isNew = false;       // it has no file yet
    };

    Entry &entry(const QString &name);
    static bool hasChanged(const Entry &entry);
    static bool write(const QString &name, const Entry &entry);

    TextStyler &m_styler;
    std::map<QString, Entry> m_entries;
    std::function<void()> m_tellChanged;
};

} // namespace chrono_text
