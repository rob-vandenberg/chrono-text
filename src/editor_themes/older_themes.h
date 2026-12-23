#pragma once

#include <QStringList>

// --- Version ------------------------------------------------------------
// older_themes.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: Initial release

namespace chrono_text {

// The user's own themes of before version 1.2.155, in the files of other programs.
namespace older_themes {

// Makes a theme of this program of each of them, once: the names of the files that are done stay in the folder of the themes, so that a theme
// deleted later doesn't come back. The old files stay as they are. Gives the names of the files of which no theme could be made; one that only
// couldn't be written is tried again the next time.
QStringList convert();

} // namespace older_themes

} // namespace chrono_text
