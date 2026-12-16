#pragma once

#include "menu_table.h"

#include <QtGlobal>

// --- Version ------------------------------------------------------------
// menus.h 0.2.106

// --- Version history ----------------------------------------------------
// v0.2.106: The menu Macro
// v0.0.29: The Settings menu
// v0.0.16: The Language menu
// v0.0.8: The menu "?"
// v0.0.5: QT_TRANSLATE_NOOP for the menu files; every menu text is in the context "Menu"
// v0.0.2: Initial release

// The menus of the menu bar, from left to right; each is defined in its own file of this folder.
const MenuDefinition &fileMenu();
const MenuDefinition &editMenu();
const MenuDefinition &searchMenu();
const MenuDefinition &viewMenu();
const MenuDefinition &encodingMenu();
const MenuDefinition &languageMenu();
const MenuDefinition &settingsMenu();
const MenuDefinition &macroMenu();
const MenuDefinition &helpMenu();
