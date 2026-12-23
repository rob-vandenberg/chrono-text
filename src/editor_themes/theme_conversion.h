#pragma once

#include "editor_themes/layered_theme.h"

// --- Version ------------------------------------------------------------
// theme_conversion.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: A part that the root theme colors itself keeps its look; a changed shipped theme keeps the standard colors of that
// v1.2.154: Initial release

namespace chrono_text {

struct TextTheme;

// Makes a theme with layers of a theme file of the reference program. Every color that the file names looks the same afterwards: what the languages
// share goes into the standard colors, and only what differs from them stays with a language.
namespace theme_conversion {

// `shipped`: the theme of which it is a changed copy, whose standard colors stay, so that little differs from it.
LayeredTheme layered(const TextTheme &theme, const LayeredTheme *shipped = nullptr);

} // namespace theme_conversion

} // namespace chrono_text
