#pragma once

#include <QString>

// --- Version ------------------------------------------------------------
// application_setup.h 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release: the names, the settings' place and the language

// Sets up the running application before its first window: its names, where its settings live, and its language.
void setUpApplication();

// The language to show at start: the stored one when the program has it, else the computer's when the program has
// it, else US English (application-requirements.md, section 8.1 item 8 and 8.3 item 7).
QString languageAtStart();
