#include "menus.h"

// --- Version ------------------------------------------------------------
// search_menu.cpp 0.2.73

// --- Version history ----------------------------------------------------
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
        {0, QT_TRANSLATE_NOOP("Menu", "Mar&k..."), "Ctrl+M"},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Change History")},
        {1, QT_TRANSLATE_NOOP("Menu", "Go to Next Change"), "", Command::NextChange},
        {1, QT_TRANSLATE_NOOP("Menu", "Go to Previous Change"), "", Command::PreviousChange},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear Change History"), "", Command::ClearChanges},
        {0, menuSeparator},
        {0, QT_TRANSLATE_NOOP("Menu", "Style &All Occurrences of Token")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 1st Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 2nd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 3rd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 4th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 5th Style")},
        {0, QT_TRANSLATE_NOOP("Menu", "Style &One Token")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 1st Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 2nd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 3rd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 4th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Using 5th Style")},
        {0, QT_TRANSLATE_NOOP("Menu", "Clear Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear 1st Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear 2nd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear 3rd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear 4th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear 5th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "Clear all Styles")},
        {0, QT_TRANSLATE_NOOP("Menu", "&Jump Up")},
        {1, QT_TRANSLATE_NOOP("Menu", "1st Style"), "Ctrl+Shift+1"},
        {1, QT_TRANSLATE_NOOP("Menu", "2nd Style"), "Ctrl+Shift+2"},
        {1, QT_TRANSLATE_NOOP("Menu", "3rd Style"), "Ctrl+Shift+3"},
        {1, QT_TRANSLATE_NOOP("Menu", "4th Style"), "Ctrl+Shift+4"},
        {1, QT_TRANSLATE_NOOP("Menu", "5th Style"), "Ctrl+Shift+5"},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark Style"), "Ctrl+Shift+0"},
        {0, QT_TRANSLATE_NOOP("Menu", "Jump &Down")},
        {1, QT_TRANSLATE_NOOP("Menu", "1st Style"), "Ctrl+1"},
        {1, QT_TRANSLATE_NOOP("Menu", "2nd Style"), "Ctrl+2"},
        {1, QT_TRANSLATE_NOOP("Menu", "3rd Style"), "Ctrl+3"},
        {1, QT_TRANSLATE_NOOP("Menu", "4th Style"), "Ctrl+4"},
        {1, QT_TRANSLATE_NOOP("Menu", "5th Style"), "Ctrl+5"},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark Style"), "Ctrl+0"},
        {0, QT_TRANSLATE_NOOP("Menu", "&Copy Styled Text")},
        {1, QT_TRANSLATE_NOOP("Menu", "1st Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "2nd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "3rd Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "4th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "5th Style")},
        {1, QT_TRANSLATE_NOOP("Menu", "All Styles")},
        {1, QT_TRANSLATE_NOOP("Menu", "Find Mark Style")},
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
