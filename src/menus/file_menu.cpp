#include "menus.h"

// --- Version ------------------------------------------------------------
// file_menu.cpp 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Every text is marked for translation
// v0.0.2: Initial release

const MenuDefinition &fileMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&File"), {
        {0, QT_TRANSLATE_NOOP("Menu", "&New"), "Ctrl+N"},
        {0, QT_TRANSLATE_NOOP("Menu", "&Open..."), "Ctrl+O"},
        {0, QT_TRANSLATE_NOOP("Menu", "Open Containing &Folder")},
        {1, QT_TRANSLATE_NOOP("Menu", "File Manager")},
        {1, QT_TRANSLATE_NOOP("Menu", "Terminal")},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Folder as Workspace")},
        {0, QT_TRANSLATE_NOOP("Menu", "Open in &Default Viewer")},
        {0, QT_TRANSLATE_NOOP("Menu", "Open Folder as &Workspace...")},
        {0, QT_TRANSLATE_NOOP("Menu", "Re&load from Disk"), "Ctrl+R"},
        {0, QT_TRANSLATE_NOOP("Menu", "&Save"), "Ctrl+S"},
        {0, QT_TRANSLATE_NOOP("Menu", "Save &As..."), "Ctrl+Alt+S"},
        {0, QT_TRANSLATE_NOOP("Menu", "Save a Cop&y As...")},
        {0, QT_TRANSLATE_NOOP("Menu", "Sa&ve All"), "Ctrl+Shift+S"},
        {0, QT_TRANSLATE_NOOP("Menu", "&Rename...")},
        {0, QT_TRANSLATE_NOOP("Menu", "&Close"), "Ctrl+W"},
        {0, QT_TRANSLATE_NOOP("Menu", "Clos&e All"), "Ctrl+Shift+W"},
        {0, QT_TRANSLATE_NOOP("Menu", "Close &Multiple Documents")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All but Active Document")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All but Pinned Documents")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All to the Left")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All to the Right")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All Unchanged")},
        {0, QT_TRANSLATE_NOOP("Menu", "Move to &Trash")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Load Sess&ion...")},
        {0, QT_TRANSLATE_NOOP("Menu", "Save Sess&ion...")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "&Print..."), "Ctrl+P"},
        {0, QT_TRANSLATE_NOOP("Menu", "Print No&w")},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "E&xit"), "Alt+F4", Command::Exit},
    }};
    return menu;
}
