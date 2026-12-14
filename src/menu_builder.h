#pragma once

#include "menu_table.h"

#include <map>

class QAction;
class QMenuBar;

// --- Version ------------------------------------------------------------
// menu_builder.h 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

// Adds the menu of a definition to the menu bar. Every item without a command is greyed out. Returns the action of
// every item that has a command.
std::map<Command, QAction *> addMenu(QMenuBar *menuBar, const MenuDefinition &definition);
