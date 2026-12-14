#pragma once

#include "menu_table.h"

// --- Version ------------------------------------------------------------
// menus.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

// The menus of the menu bar, from left to right; each is defined in its own file of this folder.
const MenuDefinition &fileMenu();
const MenuDefinition &editMenu();
const MenuDefinition &searchMenu();
const MenuDefinition &viewMenu();
const MenuDefinition &encodingMenu();
