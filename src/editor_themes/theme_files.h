#pragma once

#include "editor_themes/layered_theme.h"

#include <QByteArray>
#include <QString>

#include <optional>

// --- Version ------------------------------------------------------------
// theme_files.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: Initial release

namespace chrono_text {

// The theme files as themes with layers: those of the program, and the user's own ones. That of a shipped theme that the user changed holds only
// the changes; here it is the whole theme.
namespace theme_files {

// Nothing when the text is no theme of this program.
std::optional<LayeredTheme> in(const QByteArray &text);
// The theme in a file; nothing when it can't be read as one.
std::optional<LayeredTheme> read(const QString &file);
// The theme with this name as it came with the program; nothing when the program has none.
std::optional<LayeredTheme> shipped(const QString &name);
// The theme in the text of a file from elsewhere, of this program or of another one, as it is under this name; nothing when it is no theme.
std::optional<LayeredTheme> from(const QByteArray &text, const QString &name);

// Writes the user's own file of this theme: of a shipped one only the changes, and without any its file goes. False when that can't be done.
bool save(const QString &name, const LayeredTheme &theme);
// Whether a theme is for the dark mode; nothing when its file is damaged.
std::optional<bool> isDark(const QString &name);

} // namespace theme_files

} // namespace chrono_text
