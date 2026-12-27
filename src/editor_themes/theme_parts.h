#pragma once

#include "editor_themes/standard_colors.h"

#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// theme_parts.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: User Defined Languages
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.160: Files with clear names and places
// v1.2.155: Which of the two colors a part can have
// v1.2.154: Initial release

namespace chrono_text {

// Every part that a theme can give a look, from data/editor-theme-parts.json: those of the whole text area and those of each language.
namespace theme_parts {

// The colors a part can have: 1 the text color, 2 the background.
constexpr int bothColors = 3;

struct Part {
    int number = 0;        // of the style in the language's lexer
    QString name;          // in the theme files of the reference program
    QString keywordClass;  // the list of words that have this look; empty for the others
    StandardColor standard = StandardColor::None;
    int colors = bothColors;
};

struct Language {
    QString name;
    QString description;
    std::vector<Part> parts;

    // Null when it has no such part.
    const Part *part(int number) const;
};

// A part of the whole text area. The parts that only this program's themes have are in own_parts.h.
struct General {
    QString name;
    int number = 0;
    bool hasFont = false;
    int colors = bothColors;
    bool hasBorder = false;  // it can have a frame
};

const std::vector<Language> &languages();
// The parts of every language that the user makes: their names and numbers are those of the files of such a language.
const Language &userLanguage();
// One of the program or of the user; null for any other.
const Language *language(const QString &name);
const std::vector<General> &general();
// Null when there is no such part.
const General *general(const QString &name);

} // namespace theme_parts

} // namespace chrono_text
