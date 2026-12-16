#include "menus.h"

// --- Version ------------------------------------------------------------
// file_menu.cpp 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: Import... and Export...
// v0.2.91: Printing
// v0.2.90: Sessions and Restore Previous Session
// v0.2.89: File Manager, Terminal, Default Viewer, Rename and Move to Trash
// v0.2.87: Open Containing Folder: Folder as Workspace
// v0.2.85: Open Folder as Workspace
// v0.0.12: Reload from Disk has its command
// v0.0.11: New, Open, the saves and the closes have their commands
// v0.0.5: Every text is marked for translation
// v0.0.2: Initial release

const MenuDefinition &fileMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&File"), {
        {0, QT_TRANSLATE_NOOP("Menu", "&New"), "Ctrl+N", Command::New},
        {0, QT_TRANSLATE_NOOP("Menu", "&Open..."), "Ctrl+O", Command::Open},
        {0, QT_TRANSLATE_NOOP("Menu", "Open Containing &Folder")},
        {1, QT_TRANSLATE_NOOP("Menu", "File Manager"), "", Command::ShowInFileManager},
        {1, QT_TRANSLATE_NOOP("Menu", "Terminal"), "", Command::OpenTerminal},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Folder as Workspace"), "", Command::WorkspaceOfFile},
        {0, QT_TRANSLATE_NOOP("Menu", "Open in &Default Viewer"), "", Command::OpenInDefaultViewer},
        {0, QT_TRANSLATE_NOOP("Menu", "Open Folder as &Workspace..."), "", Command::OpenWorkspaceFolder},
        {0, QT_TRANSLATE_NOOP("Menu", "Re&load from Disk"), "Ctrl+R", Command::ReloadFromDisk},
        {0, QT_TRANSLATE_NOOP("Menu", "&Save"), "Ctrl+S", Command::Save},
        {0, QT_TRANSLATE_NOOP("Menu", "Save &As..."), "Ctrl+Alt+S", Command::SaveAs},
        {0, QT_TRANSLATE_NOOP("Menu", "Save a Cop&y As..."), "", Command::SaveCopyAs},
        {0, QT_TRANSLATE_NOOP("Menu", "Sa&ve All"), "Ctrl+Shift+S", Command::SaveAll},
        {0, QT_TRANSLATE_NOOP("Menu", "&Rename..."), "", Command::Rename},
        {0, QT_TRANSLATE_NOOP("Menu", "&Close"), "Ctrl+W", Command::Close},
        {0, QT_TRANSLATE_NOOP("Menu", "Clos&e All"), "Ctrl+Shift+W", Command::CloseAll},
        {0, QT_TRANSLATE_NOOP("Menu", "Close &Multiple Documents")},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All but Active Document"), "", Command::CloseAllButActive},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All but Pinned Documents"), "", Command::CloseAllButPinned},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All to the Left"), "", Command::CloseAllToLeft},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All to the Right"), "", Command::CloseAllToRight},
        {1, QT_TRANSLATE_NOOP("Menu", "Close All Unchanged"), "", Command::CloseAllUnchanged},
        {0, QT_TRANSLATE_NOOP("Menu", "Move to &Trash"), "", Command::MoveToTrash},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Load Sess&ion..."), "", Command::LoadSession},
        {0, QT_TRANSLATE_NOOP("Menu", "Save Sess&ion..."), "", Command::SaveSession},
        {0, QT_TRANSLATE_NOOP("Menu", "Restore Previous Sess&ion"), "", Command::RestorePreviousSession},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Import..."), "", Command::Import},
        {0, QT_TRANSLATE_NOOP("Menu", "Export..."), "", Command::Export},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "&Print..."), "Ctrl+P", Command::Print},
        {0, QT_TRANSLATE_NOOP("Menu", "Print No&w"), "", Command::PrintNow},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "E&xit"), "Alt+F4", Command::Exit},
    }};
    return menu;
}
