#pragma once

#include <vector>

// --- Version ------------------------------------------------------------
// menu_table.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: User Defined Languages
// v0.3.127: Move to New Instance and Open in New Instance
// v0.2.121: Synchronize Zoom is gone
// v0.2.108: Edit Macros
// v0.2.107: Run a Macro Multiple Times
// v0.2.106: The menu Macro
// v0.2.97: Import... and Export... in the menu File
// v0.2.96: Keyboard Shortcuts...
// v0.2.94: Mark
// v0.2.91: Printing
// v0.2.90: Sessions
// v0.2.89: File: where the file is, Rename and Move to Trash
// v0.2.87: The folder of a file in Folder as Workspace
// v0.2.86: Function List
// v0.2.85: Folder as Workspace
// v0.2.84: Document List and Document Map
// v0.2.83: Two texts side by side
// v0.2.82: The submenu Tab
// v0.2.81: The modes of the window, the browsers, Summary and Monitoring
// v0.2.80: The View menu: symbols, word wrap, folding and hidden lines
// v0.2.79: The commands of Auto-Completion
// v0.2.78: The Character Panel and the Clipboard History
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: The Edit menu: Indent, Convert Case, Line Operations and Blank Operations
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.70: Bookmarks and changed lines
// v0.2.69: The commands that go to a place
// v0.1.60: The Theme Editor
// v0.1.52: Custom Text...
// v0.1.49: Replace
// v0.1.45: Find..., Find Next and Find Previous
// v0.0.37: The name of a menu in the settings
// v0.0.29: Preferences...
// v0.0.26: Column Editor...
// v0.0.25: Begin/End Select, in Column Mode, and Column Mode...
// v0.0.12: Reload from Disk
// v0.0.11: New, Open, the saves and the closes
// v0.0.8: About
// v0.0.3: A second shortcut, which the menu does not show
// v0.0.2: Initial release

// What a menu item does. None: the item has no behaviour yet and is shown greyed out.
enum class Command {
    None,
    Exit,
    Undo,
    Redo,
    Cut,
    Copy,
    Paste,
    Delete,
    SelectAll,
    ZoomIn,
    ZoomOut,
    RestoreDefaultZoom,
    Uppercase,
    Lowercase,
    About,
    New,
    Open,
    Save,
    SaveAs,
    SaveCopyAs,
    SaveAll,
    Close,
    CloseAll,
    CloseAllButActive,
    CloseAllButPinned,
    CloseAllToLeft,
    CloseAllToRight,
    CloseAllUnchanged,
    ReloadFromDisk,
    BeginEndSelect,
    BeginEndSelectColumn,
    ColumnModeTip,
    ColumnEditor,
    Preferences,
    KeyboardShortcuts,
    ThemeEditor,
    DefineLanguage,
    OpenLanguageFolder,
    LanguageCollection,
    Find,
    FindNext,
    FindPrevious,
    Replace,
    SelectAndFindNext,
    SelectAndFindPrevious,
    FindVolatileNext,
    FindVolatilePrevious,
    IncrementalSearch,
    GoTo,
    GoToMatchingBrace,
    SelectBetweenBraces,
    FindCharactersInRange,
    FindInFiles,
    SearchResultsWindow,
    NextResult,
    PreviousResult,
    NextChange,
    PreviousChange,
    ClearChanges,
    ToggleBookmark,
    NextBookmark,
    PreviousBookmark,
    ClearBookmarks,
    CutBookmarkedLines,
    CopyBookmarkedLines,
    ReplaceBookmarkedLines,
    RemoveBookmarkedLines,
    RemoveOtherLines,
    InverseBookmarks,
    Mark,
    // The colors of each row stand one after the other: MarkCommands counts on it.
    MarkAllInColor1,
    MarkAllInColor2,
    MarkAllInColor3,
    MarkAllInColor4,
    MarkAllInColor5,
    MarkOneInColor1,
    MarkOneInColor2,
    MarkOneInColor3,
    MarkOneInColor4,
    MarkOneInColor5,
    ClearColor1,
    ClearColor2,
    ClearColor3,
    ClearColor4,
    ClearColor5,
    ClearAllColors,
    JumpUpToColor1,
    JumpUpToColor2,
    JumpUpToColor3,
    JumpUpToColor4,
    JumpUpToColor5,
    JumpUpToFindMark,
    JumpDownToColor1,
    JumpDownToColor2,
    JumpDownToColor3,
    JumpDownToColor4,
    JumpDownToColor5,
    JumpDownToFindMark,
    CopyColor1,
    CopyColor2,
    CopyColor3,
    CopyColor4,
    CopyColor5,
    CopyFindMarks,
    CopyAllColors,
    CustomText,
    IncreaseLineIndent,
    DecreaseLineIndent,
    ProperCase,
    ProperCaseBlend,
    SentenceCase,
    SentenceCaseBlend,
    InvertCase,
    RandomCase,
    DuplicateLine,
    RemoveDuplicateLines,
    RemoveConsecutiveDuplicateLines,
    SplitLines,
    JoinLines,
    MoveLineUp,
    MoveLineDown,
    RemoveEmptyLines,
    RemoveBlankLines,
    InsertLineAbove,
    InsertLineBelow,
    ReverseLines,
    RandomizeLines,
    SortCharacterAscending,
    SortCharacterIgnoringCaseAscending,
    SortLocaleAscending,
    SortIntegersAscending,
    SortDecimalCommaAscending,
    SortDecimalDotAscending,
    SortLengthAscending,
    SortCharacterDescending,
    SortCharacterIgnoringCaseDescending,
    SortLocaleDescending,
    SortIntegersDescending,
    SortDecimalCommaDescending,
    SortDecimalDotDescending,
    SortLengthDescending,
    TrimTrailing,
    TrimLeading,
    TrimBoth,
    EndingsToSpaces,
    TrimBothAndEndingsToSpaces,
    TabsToSpaces,
    SpacesToTabs,
    LeadingSpacesToTabs,
    ToggleLineComment,
    AddLineComment,
    RemoveLineComment,
    AddBlockComment,
    RemoveBlockComment,
    InsertShortDate,
    InsertLongDate,
    InsertOwnDate,
    CopyFilePath,
    CopyFileName,
    CopyFolder,
    CopyAllFileNames,
    CopyAllFilePaths,
    OpenSelectedFile,
    OpenSelectedFolder,
    RedactSelection,
    SearchOnInternet,
    ChangeSearchEngine,
    PasteHtml,
    PasteRtf,
    CopyBinary,
    CutBinary,
    PasteBinary,
    ReadOnlyCurrent,
    ReadOnlyAll,
    ClearReadOnlyAll,
    ReadOnlyPermission,
    MultiSelectAll,
    MultiSelectAllCase,
    MultiSelectAllWord,
    MultiSelectAllBoth,
    MultiSelectNext,
    MultiSelectNextCase,
    MultiSelectNextWord,
    MultiSelectNextBoth,
    MultiSelectUndo,
    MultiSelectSkip,
    CharacterPanel,
    ClipboardHistory,
    DocumentList,
    DocumentMap,
    FolderAsWorkspace,
    FunctionList,
    OpenWorkspaceFolder,
    WorkspaceOfFile,
    ShowInFileManager,
    OpenTerminal,
    OpenInDefaultViewer,
    Rename,
    MoveToTrash,
    LoadSession,
    SaveSession,
    RestorePreviousSession,
    Import,
    Export,
    Print,
    PrintNow,
    FunctionCompletion,
    WordCompletion,
    ParametersHint,
    ParametersPrevious,
    ParametersNext,
    PathCompletion,
    AlwaysOnTop,
    FullScreen,
    PostIt,
    DistractionFree,
    ViewInDefaultBrowser,
    ViewInFirefox,
    ViewInChrome,
    Summary,
    Monitoring,
    ShowSpaces,
    ShowLineEndings,
    ShowNonPrinting,
    ShowControl,
    ShowAllCharacters,
    ShowIndentGuides,
    ShowWrapSigns,
    WordWrap,
    HideLines,
    FoldAll,
    UnfoldAll,
    FoldCurrent,
    UnfoldCurrent,
    FoldLevel1,
    FoldLevel2,
    FoldLevel3,
    FoldLevel4,
    FoldLevel5,
    FoldLevel6,
    FoldLevel7,
    FoldLevel8,
    UnfoldLevel1,
    UnfoldLevel2,
    UnfoldLevel3,
    UnfoldLevel4,
    UnfoldLevel5,
    UnfoldLevel6,
    UnfoldLevel7,
    UnfoldLevel8,
    Tab1,
    Tab2,
    Tab3,
    Tab4,
    Tab5,
    Tab6,
    Tab7,
    Tab8,
    Tab9,
    FirstTab,
    LastTab,
    NextTab,
    PreviousTab,
    MoveTabToStart,
    MoveTabToEnd,
    MoveTabForward,
    MoveTabBackward,
    TabColor1,
    TabColor2,
    TabColor3,
    TabColor4,
    TabColor5,
    RemoveTabColor,
    MoveToOtherView,
    CloneToOtherView,
    FocusOtherView,
    SynchronizeVertical,
    SynchronizeHorizontal,
    StartRecording,
    StopRecording,
    PlayMacro,
    SaveMacro,
    RunMacro,
    EditMacros,
    MoveToNewInstance,
    OpenInNewInstance,
    CompareSetFirst,
    CompareFiles,
    CompareSelections,
    CompareClear,
    CompareClearAll,
    CompareLastSave,
    CompareClipboard,
    CompareSvn,
    CompareGit,
    CompareIgnoreSpaces,
    CompareIgnoreEmptyLines,
    CompareIgnoreCase,
    CompareDetectMoves,
    CompareNavigationBar,
    ComparePrevious,
    CompareNext,
    CompareFirst,
    CompareLast,
};

// The text of a separator line.
inline constexpr const char *menuSeparator = "----";

// One line of a menu, top to bottom. Level 0 lies in the menu itself; a line followed by lines one level deeper is a
// submenu holding them. The shortcut is in Qt's portable form ("Ctrl+N"), empty for none; the second shortcut works
// too, but the menu shows only the first.
struct MenuLine {
    int level;
    const char *text;
    const char *shortcut = "";
    Command command = Command::None;
    const char *secondShortcut = "";
};

struct MenuDefinition {
    const char *title;
    std::vector<MenuLine> lines;
    const char *savedName = nullptr;  // in the keys the settings keep, when it is not the title
};
