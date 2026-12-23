#pragma once

#include "documents/layered_theme.h"

// --- Version ------------------------------------------------------------
// theme_conversion.h 1.2.154

// --- Version history ----------------------------------------------------
// v1.2.154: Initial release

namespace chrono_text {

struct TextTheme;

// Makes a theme with layers of a theme file of the reference program. Every color that the file names looks the same afterwards: what the languages
// share goes into the standard colors, and only what differs from them stays with a language.
namespace theme_conversion {

LayeredTheme layered(const TextTheme &theme);

} // namespace theme_conversion

} // namespace chrono_text
