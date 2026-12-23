#pragma once

#include "documents/standard_colors.h"

#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// theme_parts.h 1.2.154

// --- Version history ----------------------------------------------------
// v1.2.154: Initial release

namespace chrono_text {

// Every part that a theme can give a look, from data/theme-parts.json: those of the whole text area and those of each language.
namespace theme_parts {

struct Part {
    int number = 0;        // of the style in the language's lexer
    QString name;          // in the theme files of the reference program
    QString keywordClass;  // the list of words that have this look; empty for the others
    StandardColor standard = StandardColor::None;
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
};

const std::vector<Language> &languages();
// Null for a language that isn't in the table.
const Language *language(const QString &name);
const std::vector<General> &general();

} // namespace theme_parts

} // namespace chrono_text
