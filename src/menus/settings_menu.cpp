#include "menus.h"

// --- Version ------------------------------------------------------------
// settings_menu.cpp 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: Keyboard Shortcuts...
// v0.1.60: Theme Editor...
// v0.0.36: Preferences... has the key Ctrl+, (the owner)
// v0.0.29: Initial release: Preferences..., after Language (decision 11)

const MenuDefinition &settingsMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "Se&ttings"), {
        {0, QT_TRANSLATE_NOOP("Menu", "&Preferences..."), "Ctrl+,", Command::Preferences},
        {0, QT_TRANSLATE_NOOP("Menu", "&Keyboard Shortcuts..."), "", Command::KeyboardShortcuts},
        {0, QT_TRANSLATE_NOOP("Menu", "&Theme Editor..."), "", Command::ThemeEditor},
    }};
    return menu;
}
