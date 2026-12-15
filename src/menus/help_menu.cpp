#include "menus.h"

// --- Version ------------------------------------------------------------
// help_menu.cpp 0.0.37

// --- Version history ----------------------------------------------------
// v0.0.37: Named Help (the owner)
// v0.0.8: Initial release: About, the last item of the last menu, titled "?", with F1 (the owner, Q15)

const MenuDefinition &helpMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "Help"), {
        {0, QT_TRANSLATE_NOOP("Menu", "About"), "F1", Command::About},
    }, "?"};  // its name before 0.0.37, under which the settings keep its keys
    return menu;
}
