#include "menus.h"

// --- Version ------------------------------------------------------------
// help_menu.cpp 0.0.8

// --- Version history ----------------------------------------------------
// v0.0.8: Initial release: About, the last item of the last menu, titled "?", with F1 (the owner, Q15)

const MenuDefinition &helpMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "?"), {
        {0, QT_TRANSLATE_NOOP("Menu", "About"), "F1", Command::About},
    }};
    return menu;
}
