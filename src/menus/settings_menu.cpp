#include "menus.h"

// --- Version ------------------------------------------------------------
// settings_menu.cpp 0.0.29

// --- Version history ----------------------------------------------------
// v0.0.29: Initial release: Preferences..., after Language (decision 11)

const MenuDefinition &settingsMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "Se&ttings"), {
        {0, QT_TRANSLATE_NOOP("Menu", "&Preferences..."), "", Command::Preferences},
    }};
    return menu;
}
