#include "menus.h"

// --- Version ------------------------------------------------------------
// search_menu.cpp 0.2.119

// --- Version history ----------------------------------------------------
// v0.2.119: Mark... has Ctrl+M, Ctrl+M as its default
// v0.2.94: Mark
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.70: Bookmarks and changed lines
// v0.2.69: The commands that go to a place
// v0.1.49: Replace works
// v0.1.45: Find..., Find Next and Find Previous work
// v0.0.5: Every text is marked for translation
// v0.0.2: Initial release

const MenuDefinition &searchMenu()
{
    static const MenuDefinition menu{QT_TRANSLATE_NOOP("Menu", "&Search"), {
        {0, QT_TRANSLATE_NOOP("Menu", "&Find..."), "Ctrl+F", Command::Find},
        {0, QT_TRANSLATE_NOOP("Menu", "Find in Fi&les..."), "Ctrl+Shift+F", Command::FindInFiles},
        {0, QT_TRANSLATE_NOOP("Menu", "Find &Next"), "F3", Command::FindNext},
        {0, QT_TRANSLATE_NOOP("Menu", "Find &Previous"), "Shift+F3", Command::FindPrevious},
        {0, QT_TRANSLATE_NOOP("Menu", "&Select and Find Next"), "Ctrl+F3", Command::SelectAndFindNext},
        {0, QT_TRANSLATE_NOOP("Menu", "&Select and Find Previous"), "Ctrl+Shift+F3", Command::SelectAndFindPrevious},
        {0, QT_TRANSLATE_NOOP("Menu", "Find (&Volatile) Next"), "Ctrl+Alt+F3", Command::FindVolatileNext},
        {0, QT_TRANSLATE_NOOP("Menu", "Find (&Volatile) Previous"), "Ctrl+Alt+Shift+F3", Command::FindVolatilePrevious},
        {0, QT_TRANSLATE_NOOP("Menu", "&Replace..."), "Ctrl+H", Command::Replace},
        {0, QT_TRANSLATE_NOOP("Menu", "&Incremental Search"), "Ctrl+Alt+I", Command::IncrementalSearch},
        {0, QT_TRANSLATE_NOOP("Menu", "Search Results &Window"), "F7", Command::SearchResultsWindow},
        {0, QT_TRANSLATE_NOOP("Menu", "Next Search Resul&t"), "F4", Command::NextResult},
        {0, QT_TRANSLATE_NOOP("Menu", "Previous Search Resul&t"), "Shift+F4", Command::PreviousResult},
        {0, QT_TRANSLATE_NOOP("Menu", "&Go to..."), "Ctrl+G", Command::GoTo},
        {0, QT_TRANSLATE_NOOP("Menu", "Go to &Matching Brace"), "Ctrl+B", Command::GoToMatchingBrace},
        {0, QT_TRANSLATE_NOOP("Menu", "Select All In-betw&een {} [] or ()"), "Ctrl+Alt+B", Command::SelectBetweenBraces},
        {0, QT_TRANSLATE_NOOP("Menu", "Mar&k..."), "Ctrl+M, Ctrl+M", Command::Mark},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Change History")},
        {1, QT_TRANSLATE_NOOP("Menu", "Go to Next Change"), "", Command::NextChange},
        {1, QT_TRANSLATE_NOOP("Menu", "Go to Previous Change"), "", Command::PreviousChange},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Change History"), "", Command::ClearChanges},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Mark &All Occurrences")},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 1"), "", Command::MarkAllInColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 2"), "", Command::MarkAllInColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 3"), "", Command::MarkAllInColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 4"), "", Command::MarkAllInColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 5"), "", Command::MarkAllInColor5},
        {0, QT_TRANSLATE_NOOP("Menu", "Mark &One Occurrence")},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 1"), "", Command::MarkOneInColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 2"), "", Command::MarkOneInColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 3"), "", Command::MarkOneInColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 4"), "", Command::MarkOneInColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 5"), "", Command::MarkOneInColor5},
        {0, QT_TRANSLATE_NOOP("Menu", "Clear Marks")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Color 1"), "", Command::ClearColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Color 2"), "", Command::ClearColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Color 3"), "", Command::ClearColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Color 4"), "", Command::ClearColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Color 5"), "", Command::ClearColor5},
        {1, menuSeparator},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear All Colors"), "", Command::ClearAllColors},
        {0, QT_TRANSLATE_NOOP("Menu", "&Jump Up")},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 1"), "Ctrl+Shift+1", Command::JumpUpToColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 2"), "Ctrl+Shift+2", Command::JumpUpToColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 3"), "Ctrl+Shift+3", Command::JumpUpToColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 4"), "Ctrl+Shift+4", Command::JumpUpToColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 5"), "Ctrl+Shift+5", Command::JumpUpToColor5},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark"), "Ctrl+Shift+0", Command::JumpUpToFindMark},
        {0, QT_TRANSLATE_NOOP("Menu", "Jump &Down")},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 1"), "Ctrl+1", Command::JumpDownToColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 2"), "Ctrl+2", Command::JumpDownToColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 3"), "Ctrl+3", Command::JumpDownToColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 4"), "Ctrl+4", Command::JumpDownToColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 5"), "Ctrl+5", Command::JumpDownToColor5},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark"), "Ctrl+0", Command::JumpDownToFindMark},
        {0, QT_TRANSLATE_NOOP("Menu", "&Copy Marked Text")},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 1"), "", Command::CopyColor1},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 2"), "", Command::CopyColor2},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 3"), "", Command::CopyColor3},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 4"), "", Command::CopyColor4},
        {1, QT_TRANSLATE_NOOP("Menu", "Color 5"), "", Command::CopyColor5},
        {1, QT_TRANSLATE_NOOP("Menu", "All Colors"), "", Command::CopyAllColors},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark"), "", Command::CopyFindMarks},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "&Bookmark")},
        {1, QT_TRANSLATE_NOOP("Menu", "Toggle Bookmark"), "Ctrl+F2", Command::ToggleBookmark},
        {1, QT_TRANSLATE_NOOP("Menu", "Next Bookmark"), "F2", Command::NextBookmark},
        {1, QT_TRANSLATE_NOOP("Menu", "Previous Bookmark"), "Shift+F2", Command::PreviousBookmark},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear All Bookmarks"), "", Command::ClearBookmarks},
        {1, QT_TRANSLATE_NOOP("Menu", "Cut Bookmarked Lines"), "", Command::CutBookmarkedLines},
        {1, QT_TRANSLATE_NOOP("Menu", "Copy Bookmarked Lines"), "", Command::CopyBookmarkedLines},
        {1, QT_TRANSLATE_NOOP("Menu", "Paste to (Replace) Bookmarked Lines"), "", Command::ReplaceBookmarkedLines},
        {1, QT_TRANSLATE_NOOP("Menu", "Remove Bookmarked Lines"), "", Command::RemoveBookmarkedLines},
        {1, QT_TRANSLATE_NOOP("Menu", "Remove Non-Bookmarked Lines"), "", Command::RemoveOtherLines},
        {1, QT_TRANSLATE_NOOP("Menu", "Inverse Bookmarks"), "", Command::InverseBookmarks},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Find characters in rang&e..."), "", Command::FindCharactersInRange},
    }};
    return menu;
}
