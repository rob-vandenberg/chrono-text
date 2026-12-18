#include "menus.h"

// --- Version ------------------------------------------------------------
// view_menu.cpp 0.3.127

// --- Version history ----------------------------------------------------
// v0.3.127: Move to New Instance and Open in New Instance work
// v0.2.121: Synchronize Across Views is gone from Zoom: there is one level for all
// v0.2.95: Text Direction is gone
// v0.2.86: Function List
// v0.2.85: Folder as Workspace
// v0.2.84: Document List and Document Map
// v0.2.83: Two texts side by side
// v0.2.82: The submenu Tab
// v0.2.81: The modes of the window, the browsers, Summary and Monitoring
// v0.2.80: How the text is shown: symbols, word wrap, folding and hidden lines
// v0.0.5: Every text is marked for translation
// v0.0.2: Initial release

const MenuDefinition &viewMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&View"), {
        {0, QT_TRANSLATE_NOOP("Menu", "Always on &Top"), "", Command::AlwaysOnTop},
        {0, QT_TRANSLATE_NOOP("Menu", "To&ggle Full Screen Mode"), "F11", Command::FullScreen},
        {0, QT_TRANSLATE_NOOP("Menu", "&Post-It"), "F12", Command::PostIt},
        {0, QT_TRANSLATE_NOOP("Menu", "D&istraction Free Mode"), "", Command::DistractionFree},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "&View Current File in")},
        {1, QT_TRANSLATE_NOOP("Menu", "&Default Browser"), "", Command::ViewInDefaultBrowser},
        {1, QT_TRANSLATE_NOOP("Menu", "&Firefox"), "", Command::ViewInFirefox},
        {1, QT_TRANSLATE_NOOP("Menu", "&Chrome"), "", Command::ViewInChrome},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Show S&ymbol")},
        {1, QT_TRANSLATE_NOOP("Menu", "Show Space and Tab"), "", Command::ShowSpaces},
        {1, QT_TRANSLATE_NOOP("Menu", "Show End of Line"), "", Command::ShowLineEndings},
        {1, QT_TRANSLATE_NOOP("Menu", "Show Non-Printing Characters"), "", Command::ShowNonPrinting},
        {1, QT_TRANSLATE_NOOP("Menu", "Show Control Characters && Unicode EOL"), "", Command::ShowControl},
        {1, QT_TRANSLATE_NOOP("Menu", "Show All Characters"), "", Command::ShowAllCharacters},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Show Indent Guide"), "", Command::ShowIndentGuides},
        {1, QT_TRANSLATE_NOOP("Menu", "Show Wrap Symbol"), "", Command::ShowWrapSigns},
        {0, QT_TRANSLATE_NOOP("Menu", "&Zoom")},
        {1, QT_TRANSLATE_NOOP("Menu", "Zoom &In (Ctrl+Mouse Wheel Up)"), "Ctrl+Num++", Command::ZoomIn},
        {1, QT_TRANSLATE_NOOP("Menu", "Zoom &Out (Ctrl+Mouse Wheel Down)"), "Ctrl+Num+-", Command::ZoomOut},
        {1, QT_TRANSLATE_NOOP("Menu", "&Restore Default Zoom"), "Ctrl+Num+/", Command::RestoreDefaultZoom},
        {0, QT_TRANSLATE_NOOP("Menu", "&Move/Clone Current Document")},
        {1, QT_TRANSLATE_NOOP("Menu", "&Move to Other View"), "", Command::MoveToOtherView},
        {1, QT_TRANSLATE_NOOP("Menu", "&Clone to Other View"), "", Command::CloneToOtherView},
        {1, QT_TRANSLATE_NOOP("Menu", "Mo&ve to New Instance"), "", Command::MoveToNewInstance},
        {1, QT_TRANSLATE_NOOP("Menu", "&Open in New Instance"), "", Command::OpenInNewInstance},
        {0, QT_TRANSLATE_NOOP("Menu", "Ta&b")},
        {1, QT_TRANSLATE_NOOP("Menu", "1st Tab"), "Ctrl+Num+1", Command::Tab1},
        {1, QT_TRANSLATE_NOOP("Menu", "2nd Tab"), "Ctrl+Num+2", Command::Tab2},
        {1, QT_TRANSLATE_NOOP("Menu", "3rd Tab"), "Ctrl+Num+3", Command::Tab3},
        {1, QT_TRANSLATE_NOOP("Menu", "4th Tab"), "Ctrl+Num+4", Command::Tab4},
        {1, QT_TRANSLATE_NOOP("Menu", "5th Tab"), "Ctrl+Num+5", Command::Tab5},
        {1, QT_TRANSLATE_NOOP("Menu", "6th Tab"), "Ctrl+Num+6", Command::Tab6},
        {1, QT_TRANSLATE_NOOP("Menu", "7th Tab"), "Ctrl+Num+7", Command::Tab7},
        {1, QT_TRANSLATE_NOOP("Menu", "8th Tab"), "Ctrl+Num+8", Command::Tab8},
        {1, QT_TRANSLATE_NOOP("Menu", "9th Tab"), "Ctrl+Num+9", Command::Tab9},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "First Tab"), "", Command::FirstTab},
        {1, QT_TRANSLATE_NOOP("Menu", "Last Tab"), "", Command::LastTab},
        {1, QT_TRANSLATE_NOOP("Menu", "Next Tab"), "Ctrl+PgDown", Command::NextTab},
        {1, QT_TRANSLATE_NOOP("Menu", "Previous Tab"), "Ctrl+PgUp", Command::PreviousTab},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Move to Start"), "", Command::MoveTabToStart},
        {1, QT_TRANSLATE_NOOP("Menu", "Move to End"), "", Command::MoveTabToEnd},
        {1, QT_TRANSLATE_NOOP("Menu", "Move Tab Forward"), "Ctrl+Shift+PgDown", Command::MoveTabForward},
        {1, QT_TRANSLATE_NOOP("Menu", "Move Tab Backward"), "Ctrl+Shift+PgUp", Command::MoveTabBackward},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Apply Color 1"), "", Command::TabColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Apply Color 2"), "", Command::TabColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Apply Color 3"), "", Command::TabColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Apply Color 4"), "", Command::TabColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Apply Color 5"), "", Command::TabColor5},
        {1, QT_TRANSLATE_NOOP("Menu", "Remove Color"), "", Command::RemoveTabColor},
        {0, QT_TRANSLATE_NOOP("Menu", "&Word wrap"), "", Command::WordWrap},
        {0, QT_TRANSLATE_NOOP("Menu", "Focus on &Another View"), "F8", Command::FocusOtherView},
        {0, QT_TRANSLATE_NOOP("Menu", "&Hide Lines"), "Alt+H", Command::HideLines},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Fold All"), "Alt+0", Command::FoldAll},
        {0, QT_TRANSLATE_NOOP("Menu", "Unfold All"), "Alt+Shift+0", Command::UnfoldAll},
        {0, QT_TRANSLATE_NOOP("Menu", "Fold Current Level"), "Ctrl+Alt+F", Command::FoldCurrent},
        {0, QT_TRANSLATE_NOOP("Menu", "Unfold Current Level"), "Ctrl+Alt+Shift+F", Command::UnfoldCurrent},
        {0, QT_TRANSLATE_NOOP("Menu", "Fold Level")},
        {1, QT_TRANSLATE_NOOP("Menu", "1"), "Alt+1", Command::FoldLevel1},
        {1, QT_TRANSLATE_NOOP("Menu", "2"), "Alt+2", Command::FoldLevel2},
        {1, QT_TRANSLATE_NOOP("Menu", "3"), "Alt+3", Command::FoldLevel3},
        {1, QT_TRANSLATE_NOOP("Menu", "4"), "Alt+4", Command::FoldLevel4},
        {1, QT_TRANSLATE_NOOP("Menu", "5"), "Alt+5", Command::FoldLevel5},
        {1, QT_TRANSLATE_NOOP("Menu", "6"), "Alt+6", Command::FoldLevel6},
        {1, QT_TRANSLATE_NOOP("Menu", "7"), "Alt+7", Command::FoldLevel7},
        {1, QT_TRANSLATE_NOOP("Menu", "8"), "Alt+8", Command::FoldLevel8},
        {0, QT_TRANSLATE_NOOP("Menu", "Unfold Level")},
        {1, QT_TRANSLATE_NOOP("Menu", "1"), "Alt+Shift+1", Command::UnfoldLevel1},
        {1, QT_TRANSLATE_NOOP("Menu", "2"), "Alt+Shift+2", Command::UnfoldLevel2},
        {1, QT_TRANSLATE_NOOP("Menu", "3"), "Alt+Shift+3", Command::UnfoldLevel3},
        {1, QT_TRANSLATE_NOOP("Menu", "4"), "Alt+Shift+4", Command::UnfoldLevel4},
        {1, QT_TRANSLATE_NOOP("Menu", "5"), "Alt+Shift+5", Command::UnfoldLevel5},
        {1, QT_TRANSLATE_NOOP("Menu", "6"), "Alt+Shift+6", Command::UnfoldLevel6},
        {1, QT_TRANSLATE_NOOP("Menu", "7"), "Alt+Shift+7", Command::UnfoldLevel7},
        {1, QT_TRANSLATE_NOOP("Menu", "8"), "Alt+Shift+8", Command::UnfoldLevel8},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "&Summary..."), "", Command::Summary},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Pro&ject Panels")},
        {1, QT_TRANSLATE_NOOP("Menu", "Project Panel &1")},
        {1, QT_TRANSLATE_NOOP("Menu", "Project Panel &2")},
        {1, QT_TRANSLATE_NOOP("Menu", "Project Panel &3")},
        {0, QT_TRANSLATE_NOOP("Menu", "Folder as Wor&kspace"), "", Command::FolderAsWorkspace},
        {0, QT_TRANSLATE_NOOP("Menu", "&Document Map"), "", Command::DocumentMap},
        {0, QT_TRANSLATE_NOOP("Menu", "D&ocument List"), "", Command::DocumentList},
        {0, QT_TRANSLATE_NOOP("Menu", "Function &List"), "", Command::FunctionList},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Sy&nchronize Vertical Scrolling"), "", Command::SynchronizeVertical},
        {0, QT_TRANSLATE_NOOP("Menu", "Syn&chronize Horizontal Scrolling"), "", Command::SynchronizeHorizontal},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Monito&ring (tail -f)"), "", Command::Monitoring},
    }};
    return menu;
}
