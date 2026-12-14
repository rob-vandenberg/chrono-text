#include "application_arguments.h"

// --- Version ------------------------------------------------------------
// application_arguments.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

std::vector<char *> argumentsForQt(int argc, char *argv[])
{
    static char noGrab[] = "-nograb";
    std::vector<char *> arguments(argv, argv + argc);
    arguments.push_back(noGrab);
    arguments.push_back(nullptr);
    return arguments;
}
