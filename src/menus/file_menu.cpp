#include "menus.h"

// --- Version ------------------------------------------------------------
// file_menu.cpp 0.0.2

// --- Version history ----------------------------------------------------
// v0.0.2: Initial release

const MenuDefinition &fileMenu()
{
    static const MenuDefinition menu{"&File", {
        {0, "&New", "Ctrl+N"},
        {0, "&Open...", "Ctrl+O"},
        {0, "Open Containing &Folder"},
        {1, "File Manager"},
        {1, "Terminal"},
        {1, menuSeparator},
        {1, "Folder as Workspace"},
        {0, "Open in &Default Viewer"},
        {0, "Open Folder as &Workspace..."},
        {0, "Re&load from Disk", "Ctrl+R"},
        {0, "&Save", "Ctrl+S"},
        {0, "Save &As...", "Ctrl+Alt+S"},
        {0, "Save a Cop&y As..."},
        {0, "Sa&ve All", "Ctrl+Shift+S"},
        {0, "&Rename..."},
        {0, "&Close", "Ctrl+W"},
        {0, "Clos&e All", "Ctrl+Shift+W"},
        {0, "Close &Multiple Documents"},
        {1, "Close All but Active Document"},
        {1, "Close All but Pinned Documents"},
        {1, "Close All to the Left"},
        {1, "Close All to the Right"},
        {1, "Close All Unchanged"},
        {0, "Move to &Trash"},
        {0, menuSeparator},
        {0, "Load Sess&ion..."},
        {0, "Save Sess&ion..."},
        {0, menuSeparator},
        {0, "&Print...", "Ctrl+P"},
        {0, "Print No&w"},
        {0, menuSeparator},
        {0, "E&xit", "Alt+F4", Command::Exit},
    }};
    return menu;
}
