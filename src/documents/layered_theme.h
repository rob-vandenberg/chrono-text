#pragma once

#include "documents/standard_colors.h"

#include <QColor>
#include <QString>
#include <QStringList>

#include <map>
#include <optional>

// --- Version ------------------------------------------------------------
// layered_theme.h 1.2.154

// --- Version history ----------------------------------------------------
// v1.2.154: Initial release

namespace chrono_text {

struct TextTheme;

// What a theme itself gives to one part. An empty value has its box off: the layer above decides.
struct PartValues {
    // The values that a changed copy of a shipped theme takes away.
    enum Value { Text = 1, Background = 2, Font = 4, Size = 8, Style = 16, LineSpacing = 32 };

    std::optional<QColor> text;
    std::optional<QColor> background;
    std::optional<QString> font;
    std::optional<int> size;   // in points
    std::optional<int> style;  // bits: 1 bold, 2 italic, 4 underline
    std::optional<int> lineSpacing;  // of normal text alone
    int takenAway = 0;

    bool isEmpty() const { return *this == PartValues(); }
    bool operator==(const PartValues &) const = default;
};

struct LanguageValues {
    std::map<int, PartValues> parts;
    // Extra words of the user, by the list of words they belong to. Empty words, and empty extensions, are those that a changed copy takes away.
    std::map<QString, QString> words;
    std::optional<QStringList> extensions;

    bool isEmpty() const { return *this == LanguageValues(); }
    bool operator==(const LanguageValues &) const = default;
};

// A theme as its file has it: only what it gives itself. Its layers, for the text color and the background each: a language, the standard color of the
// part, normal text, and for each of these the root theme of the program behind it.
struct LayeredTheme {
    bool isDark = false;
    // The shipped theme of which this holds the changes; empty for a theme of its own.
    QString changedTheme;
    std::map<QString, PartValues> general;  // by the name of the part, "Default Style" for normal text
    std::map<StandardColor, PartValues> standard;
    std::map<QString, LanguageValues> languages;

    bool operator==(const LayeredTheme &) const = default;
};

namespace layered_theme {

// The program's own root theme, for dark or for light themes.
const LayeredTheme &root(bool isDark);

// The theme with everything that the layers give, as the text area uses it. A color that every layer leaves out stays empty.
TextTheme complete(const LayeredTheme &theme);

// What a changed copy of a shipped theme holds, and the theme that such a copy makes of the shipped one.
LayeredTheme changes(const QString &shippedName, const LayeredTheme &shipped, const LayeredTheme &now);
LayeredTheme withChanges(const LayeredTheme &shipped, const LayeredTheme &changed);

} // namespace layered_theme

} // namespace chrono_text
