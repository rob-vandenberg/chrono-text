#pragma once

#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// standard_colors.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.154: Initial release

namespace chrono_text {

// The standard colors of a theme, which count for all languages: each part of a language has one of them, or none, and then it is as normal text.
enum class StandardColor {
    None,
    Comments,
    DocumentationComments,
    Keywords,
    Types,
    Numbers,
    Strings,
    Characters,
    EscapeSequences,
    RegularExpressions,
    Operators,
    Functions,
    Classes,
    Variables,
    Labels,
    Preprocessor,
    Tags,
    Attributes,
    Headings,
    Errors
};

namespace standard_colors {

// Every one, without None, in the order in which they are shown and written.
const std::vector<StandardColor> &all();
// The name in a theme file; empty for None.
QString nameOf(StandardColor color);
// None for a name that is no standard color.
StandardColor named(const QString &name);

} // namespace standard_colors

} // namespace chrono_text
