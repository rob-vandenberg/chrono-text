#pragma once

#include "editor_themes/layered_theme.h"

#include <QByteArray>

#include <optional>

// --- Version ------------------------------------------------------------
// theme_json.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.154: Initial release

namespace chrono_text {

// The program's own theme files: JSON with one object, "editor-theme". They hold only what a theme gives itself.
namespace theme_json {

// Nothing when the text is damaged or no such theme.
std::optional<LayeredTheme> read(const QByteArray &text);
QByteArray write(const LayeredTheme &theme);

} // namespace theme_json

} // namespace chrono_text
