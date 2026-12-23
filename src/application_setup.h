#pragma once

#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "chrono_library.h"

#include <QPoint>
#include <QStringList>

#include <optional>

// --- Version ------------------------------------------------------------
// application_setup.h 1.2.155

// --- Version history ----------------------------------------------------
// v1.2.155: The message about older themes
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: movedTabAsked: -movedTab=<list>
// v0.3.127: positionAsked: -position=X,Y
// v0.3.126: multiInstanceAsked: -multiInst
// v0.2.125: trayAsked: -systemtray
// v0.2.93: What to say about the folder of the settings
// v0.0.12: filesAsked: the files given at start
// v0.0.6: The program's fonts, Noto Sans 10pt, and the theme asked with --dark or --light; the language comes from
//         Appearance
// v0.0.5: Initial release: the names, the settings' place and the language

// Sets up the running application before its first window: its names, its fonts and US English underneath every
// other language. The theme, the scale and the language come after it, from chrono_text::Appearance.
void setUpApplication();

// The program's own arguments, as the program was started, without what main() adds for Qt (-nograb).
QStringList ownArguments(int argc, char *argv[]);

// The sentence about older theme files of which no theme could be made; empty without any.
QString olderThemesText(const QStringList &files);
// One sentence when the folder of the settings can't be used; empty when it can.
QString settingsProblemText(const chrono_text::settings_folder::Problem &problem);

// The theme of this run when --dark or --light was given; the stored theme does not change.
std::optional<chrono_text::Theme> themeAsked(const QStringList &arguments);

// Whether -systemtray was given: the program starts in the system tray.
bool trayAsked(const QStringList &arguments);

// Where the window opens, from -position=X,Y: the place on the screen a tab was dragged to. None when it wasn't given.
std::optional<QPoint> positionAsked(const QStringList &arguments);
// -movedTab=<list>: a tab with unsaved changes, or a new one, that comes from another instance; empty when none.
QString movedTabAsked(const QStringList &arguments);

// Whether -multiInst was given: this start has a window of its own, whatever the settings say.
bool multiInstanceAsked(const QStringList &arguments);

// The files and folders given at start, as full paths: every argument after the program's name that is not an option
// (an option starts with "-").
QStringList filesAsked(const QStringList &arguments);
