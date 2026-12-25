#pragma once

#include "editor_themes/standard_colors.h"

#include <QColor>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// layered_theme.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v1.2.160: Files with clear names and places
// v1.2.155: The root has colors of its own for parts that have no standard color; the standard colors are among the general parts of the complete theme
// v1.2.154: Initial release

namespace chrono_text {

struct TextTheme;

// What a theme itself gives to one part. An empty value has its box off: the layer above decides.
struct PartValues {
    // The values that a changed copy of a shipped theme takes away.
    enum Value { Text = 1, Background = 2, Font = 4, Size = 8, Style = 16, LineSpacing = 32, Border = 64 };

    std::optional<QColor> text;
    std::optional<QColor> background;
    std::optional<QColor> border;  // the frame of a part that can have one
    std::optional<QString> font;
    std::optional<int> size;   // in points
    std::optional<int> style;  // bits: 1 bold, 2 italic, 4 underline
    std::optional<int> lineSpacing;  // of normal text alone
    // Those that a changed copy takes away from its shipped theme; in a theme of its own those that are off, whatever the root theme has.
    int takenAway = 0;

    bool isEmpty() const { return *this == PartValues(); }
    bool operator==(const PartValues &) const = default;
};

struct LanguageValues {
    std::map<int, PartValues> parts;
    // The parts of the whole text area for this language alone, by their names as in LayeredTheme.
    std::map<QString, PartValues> general;
    // Extra words of the user, by the list of words they belong to. Empty words, and empty extensions, are those that a changed copy takes away.
    std::map<QString, QString> words;
    std::optional<QStringList> extensions;

    bool isEmpty() const { return *this == LanguageValues(); }
    bool operator==(const LanguageValues &) const = default;
};

// A theme as its file has it: only what it gives itself. Its layers, for the text color and the background each: a language, the standard color of the
// part, normal text, and for each of these the root theme of the program behind it. A few parts
// without a standard color, as the colors of a terminal, have one of their own in the root theme, before normal text.
struct LayeredTheme {
    bool isDark = false;
    // The shipped theme of which this holds the changes; empty for a theme of its own.
    QString changedTheme;
    std::map<QString, PartValues> general;  // by the name of the part, "Default Style" for normal text
    std::map<StandardColor, PartValues> standard;
    std::map<QString, LanguageValues> languages;
    // Whether selected text has the text color of the theme, also while Preferences says that it keeps its own.
    std::optional<bool> hasSelectionText;

    bool operator==(const LayeredTheme &) const = default;
};

namespace layered_theme {

// The program's own root theme, for dark or for light themes.
const LayeredTheme &root(bool isDark);

// The theme with everything that the layers give, as the text area uses it. A color that every layer leaves out is off (part_colors.h). The standard
// colors are among its global styles, by their names (standard_colors.h).
TextTheme complete(const LayeredTheme &theme);

// What a changed copy of a shipped theme holds, and the theme that such a copy makes of the shipped one.
LayeredTheme changes(const QString &shippedName, const LayeredTheme &shipped, const LayeredTheme &now);
LayeredTheme withChanges(const LayeredTheme &shipped, const LayeredTheme &changed);

// What the layers above a part of a language give it, up to normal text; nothing when it has the color of that.
std::optional<QColor> above(const LayeredTheme &theme, const QString &language, int number, std::optional<QColor> PartValues::*color);

// The layer that a color of a language comes from.
enum class Source { Itself, StandardColor, NormalTextOfLanguage, NormalText, Program };
Source sourceOf(const LayeredTheme &theme, const QString &language, int number, std::optional<QColor> PartValues::*color);

} // namespace layered_theme

} // namespace chrono_text
