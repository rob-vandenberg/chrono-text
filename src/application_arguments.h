#pragma once

#include <vector>

// --- Version ------------------------------------------------------------
// application_arguments.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

// The arguments given to Qt: the program's own, plus -nograb, so no open menu ever grabs the keyboard and mouse of
// the whole desktop (L-9). Ends with a null pointer, as argv does. The program reads its own options from its
// original arguments, never from these.
std::vector<char *> argumentsForQt(int argc, char *argv[]);
