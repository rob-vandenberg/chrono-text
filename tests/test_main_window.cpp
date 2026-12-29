#include "application_arguments.h"
#include "chrono/about_box/c_about_box.h"
#include "license_file.h"
#include "documents/languages.h"
#include "main_window.h"
#include "import_export/reference_program.h"
#include "us_keyboard.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_main_window.cpp 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v2.0.198: Compare
// v2.0.197: The items of User Defined Languages work
// v1.0.137: The standard text area scaling is +1
// v1.0.133: Uses the Chrono C++ library
// v0.2.108: Edit Macros
// v0.2.106: The menu Macro
// v0.2.97: Import... and Export...
// v0.2.96: Keyboard Shortcuts...
// v0.2.95: Text Direction is gone
// v0.2.94: The names of Mark
// v0.2.91: Print works
// v0.2.90: Load Session works
// v0.2.89: Rename works
// v0.2.86: Function List
// v0.2.85: Folder as Workspace
// v0.2.84: Document List and Document Map
// v0.2.83: Clone to Other View
// v0.2.82: The submenu Tab
// v0.2.81: The modes of the window and Summary
// v0.2.80: The View menu: how the text is shown
// v0.2.79: Auto-Completion works
// v0.2.78: The Character Panel and the Clipboard History
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: The Edit menu: comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: The Edit menu: Indent, Convert Case, Line Operations and Blank Operations
// v0.2.73: Find in Files
// v0.2.70: Bookmarks and changed lines
// v0.2.69: The commands of the Search menu that go to a place
// v0.1.60: Theme Editor...
// v0.1.52: Custom Text... and the first custom texts
// v0.1.49: Replace... works
// v0.1.45: Find..., Find Next and Find Previous work
// v0.0.37: The menu Help
// v0.0.31: Ctrl+Shift+Z is a key of Edit › Redo
// v0.0.29: The Settings menu
// v0.0.26: Column Editor... is enabled
// v0.0.25: Begin/End Select, in Column Mode, and Column Mode... are enabled
// v0.0.23: Edit › EOL Conversion's items other than the tab's own line ending are enabled
// v0.0.16: The Language menu follows Encoding
// v0.0.14: Every item of the Encoding menu is enabled
// v0.0.12: Reload from Disk is enabled
// v0.0.11: The title of the first tab; the File menu's working items are enabled
// v0.0.9: The About box's licence is the shared file: Linux line endings, one line per paragraph
// v0.0.8: The menu "?" with About, F1 and the About box
// v0.0.4: The window shows the application icon
// v0.0.3: The text area's keys, and the second shortcuts of Cut, Copy and Paste
// v0.0.2: Initial release

namespace {

QMenu *menuOf(QAction *action)
{
    return action ? action->menu() : nullptr;
}

QList<QAction *> topMenus(const MainWindow &window)
{
    return window.menuBar()->actions();
}

// The action at a path of menu texts, from the menu bar down; null when there is none.
QAction *actionAt(const MainWindow &window, const QStringList &path)
{
    QList<QAction *> level = topMenus(window);
    QAction *found = nullptr;
    for (const QString &text : path) {
        found = nullptr;
        for (QAction *action : level) {
            if (action->text() == text) {
                found = action;
                break;
            }
        }
        if (!found)
            return nullptr;
        level = menuOf(found) ? menuOf(found)->actions() : QList<QAction *>{};
    }
    return found;
}

// Every item that is not a separator and opens no submenu, in every menu.
void collectItems(const QList<QAction *> &actions, QList<QAction *> &items)
{
    for (QAction *action : actions) {
        if (action->isSeparator())
            continue;
        if (QMenu *menu = menuOf(action))
            collectItems(menu->actions(), items);
        else
            items.append(action);
    }
}

QList<QAction *> allItems(const MainWindow &window)
{
    QList<QAction *> items;
    collectItems(topMenus(window), items);
    return items;
}

QByteArray textOf(ScintillaEditBase *textArea)
{
    const auto length = textArea->send(SCI_GETTEXTLENGTH);
    QByteArray text(static_cast<int>(length) + 1, '\0');
    textArea->send(SCI_GETTEXT, static_cast<uptr_t>(length + 1), reinterpret_cast<sptr_t>(text.data()));
    text.chop(1);
    return text;
}

} // namespace

class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void qtGetsNoGrab();
    void theMenuBarHoldsTheSixMenusInOrder();
    void itemsHaveTheShortcutsOfTheDescription_data();
    void itemsHaveTheShortcutsOfTheDescription();
    void eachMenuStartsAndEndsAsTheDescriptionSays();
    void theWindowsItemsAreReplaced();
    void onlyTheWorkingItemsAreEnabled();
    void exitClosesTheWindow();
    void typedTextArrivesInTheTextArea();
    void theEditItemsActOnTheTextArea();
    void cutCopyAndPasteHaveTheirSecondShortcuts();
    void theLineKeysAreTheReferenceProgramsOnes();
    void controlShiftZRedoes();
    void controlShiftRightSelectsToTheEndOfTheWord();
    void controlShiftBracketExtendsToTheNextParagraph();
    void controlMinusOnTheMainKeyboardDoesNotZoom();
    void theWindowShowsTheApplicationIcon();
    void aboutAndF1OpenTheAboutBox();
    void theAboutBoxLicenceHasOneLinePerParagraph();
};

void TestMainWindow::qtGetsNoGrab()
{
    char program[] = "chrono-text";
    char file[] = "notes.txt";
    char *argv[] = {program, file, nullptr};
    const std::vector<char *> arguments = argumentsForQt(2, argv);
    QCOMPARE(arguments.size(), std::size_t(4));
    QCOMPARE(QByteArray(arguments[0]), QByteArray("chrono-text"));
    QCOMPARE(QByteArray(arguments[1]), QByteArray("notes.txt"));
    QCOMPARE(QByteArray(arguments[2]), QByteArray("-nograb"));
    QCOMPARE(arguments[3], nullptr);
}

void TestMainWindow::theMenuBarHoldsTheSixMenusInOrder()
{
    MainWindow window;
    QStringList titles;
    for (QAction *action : topMenus(window))
        titles << action->text();
    QCOMPARE(titles, QStringList({"&File", "&Edit", "&Search", "&View", "E&ncoding", "&Language", "Se&ttings", "&Macro", "Help"}));
    QCOMPARE(window.windowTitle(), QStringLiteral("new 1 - Chrono Text"));
}

void TestMainWindow::itemsHaveTheShortcutsOfTheDescription_data()
{
    QTest::addColumn<QStringList>("path");
    QTest::addColumn<QKeySequence>("shortcut");
    QTest::newRow("New") << QStringList{"&File", "&New"} << QKeySequence(Qt::CTRL | Qt::Key_N);
    QTest::newRow("Save As") << QStringList{"&File", "Save &As..."} << QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S);
    QTest::newRow("Exit") << QStringList{"&File", "E&xit"} << QKeySequence(Qt::ALT | Qt::Key_F4);
    QTest::newRow("Delete") << QStringList{"&Edit", "&Delete"} << QKeySequence(Qt::Key_Delete);
    QTest::newRow("UPPERCASE") << QStringList{"&Edit", "Con&vert Case to", "&UPPERCASE"}
                               << QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U);
    QTest::newRow("Insert Blank Line Below") << QStringList{"&Edit", "&Line Operations", "Insert Blank Line Below Current"}
                                             << QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_Return);
    QTest::newRow("Word Completion") << QStringList{"&Edit", "&Auto-Completion", "Word Completion"}
                                     << QKeySequence(Qt::CTRL | Qt::Key_Return);
    QTest::newRow("Column Editor") << QStringList{"&Edit", "Colum&n Editor..."} << QKeySequence(Qt::ALT | Qt::Key_C);
    QTest::newRow("Find Volatile Previous") << QStringList{"&Search", "Find (&Volatile) Previous"}
                                            << QKeySequence(Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_F3);
    QTest::newRow("Jump Up Find Mark") << QStringList{"&Search", "&Jump Up", "Find Mark"}
                                             << QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_0);
    QTest::newRow("Next Bookmark") << QStringList{"&Search", "&Bookmark", "Next Bookmark"} << QKeySequence(Qt::Key_F2);
    QTest::newRow("Zoom In") << QStringList{"&View", "&Zoom", "Zoom &In (Ctrl+Mouse Wheel Up)"}
                             << QKeySequence(Qt::ControlModifier | Qt::KeypadModifier | Qt::Key_Plus);
    QTest::newRow("Restore Default Zoom") << QStringList{"&View", "&Zoom", "&Restore Default Zoom"}
                                          << QKeySequence(Qt::ControlModifier | Qt::KeypadModifier | Qt::Key_Slash);
    QTest::newRow("9th Tab") << QStringList{"&View", "Ta&b", "9th Tab"}
                             << QKeySequence(Qt::ControlModifier | Qt::KeypadModifier | Qt::Key_9);
    QTest::newRow("Move Tab Backward") << QStringList{"&View", "Ta&b", "Move Tab Backward"}
                                       << QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_PageUp);
    QTest::newRow("Unfold Level 8") << QStringList{"&View", "Unfold Level", "8"}
                                    << QKeySequence(Qt::ALT | Qt::SHIFT | Qt::Key_8);
    QTest::newRow("Rename has none") << QStringList{"&File", "&Rename..."} << QKeySequence();
}

void TestMainWindow::itemsHaveTheShortcutsOfTheDescription()
{
    QFETCH(QStringList, path);
    QFETCH(QKeySequence, shortcut);
    MainWindow window;
    QAction *action = actionAt(window, path);
    QVERIFY2(action, qPrintable(path.join(" > ")));
    QCOMPARE(action->shortcut(), shortcut);
}

void TestMainWindow::eachMenuStartsAndEndsAsTheDescriptionSays()
{
    MainWindow window;
    const QList<QStringList> expected = {
        {"&New", "E&xit"},
        {"&Undo", "Read-Only Permission"},
        {"&Find...", "Find characters in rang&e..."},
        {"Always on &Top", "Monito&ring (tail -f)"},
        {"ANSI", "Convert to UTF-16 LE BOM"},
        {"None (Normal Text)", "User-Defined"},
        {"&Preferences...", "&Theme Editor..."},
        {"Start &Recording", "&Edit Macros..."},
        {"About", "About"},
    };
    QCOMPARE(topMenus(window).size(), expected.size());
    const QList<QAction *> menus = topMenus(window);
    for (int index = 0; index < menus.size(); ++index) {
        const QList<QAction *> items = menuOf(menus[index])->actions();
        QCOMPARE(items.first()->text(), expected[index][0]);
        QCOMPARE(items.last()->text(), expected[index][1]);
    }
    QVERIFY(actionAt(window, {"&Edit", "Read-&Only in Chrono Text", "Read-Only on Current Document"}));
    QVERIFY(actionAt(window, {"&Edit", "&On Selection", "&Redact Selection █ (Shift: ●)"}));
    QVERIFY(actionAt(window, {"E&ncoding", "Character sets", "Western European", "OEM-US : CP437"}));
    QVERIFY(actionAt(window, {"E&ncoding", "Character sets", "Vietnamese", "Windows-1258"}));
}

// An item of the Language menu that chooses a language.
bool isLanguageItem(const QAction *action)
{
    const auto &all = chrono_text::languages::all();
    return std::any_of(all.begin(), all.end(), [action](const chrono_text::LanguageInfo &language) {
        return action->data().toString() == QLatin1String(language.menuText);
    });
}

void TestMainWindow::theWindowsItemsAreReplaced()
{
    MainWindow window;
    QStringList openContainingFolder;
    for (QAction *action : menuOf(actionAt(window, {"&File", "Open Containing &Folder"}))->actions())
        openContainingFolder << (action->isSeparator() ? QStringLiteral("----") : action->text());
    QCOMPARE(openContainingFolder, QStringList({"File Manager", "Terminal", "----", "Folder as Workspace"}));
    QVERIFY(actionAt(window, {"&File", "Move to &Trash"}));
    QVERIFY(actionAt(window, {"&Edit", "&On Selection", "Open Containing Folder in File Manager"}));
    QVERIFY(actionAt(window, {"&Edit", "Read-Only Permission"}));
    QStringList browsers;
    for (QAction *action : menuOf(actionAt(window, {"&View", "&View Current File in"}))->actions())
        browsers << action->text();
    QCOMPARE(browsers, QStringList({"&Default Browser", "&Firefox", "&Chrome"}));
    for (QAction *action : allItems(window)) {
        const QString text = action->text();
        if (isLanguageItem(action))
            continue;  // PowerShell the language, not the Windows terminal
        QVERIFY2(!text.contains("Explorer") && !text.contains("PowerShell") && text != "cmd" && !text.contains("Recycle")
                     && !text.contains("in Windows"),
                 qPrintable(text));
    }
}

void TestMainWindow::onlyTheWorkingItemsAreEnabled()
{
    MainWindow window;
    QSet<QString> enabled;
    for (QAction *action : allItems(window)) {
        if (action->isEnabled())
            enabled << action->text();
    }
    const QSet<QString> working = {"E&xit", "&Undo", "&Redo", "Cu&t", "&Copy", "&Paste", "&Delete", "&Select All",
                                   "&UPPERCASE", "&lowercase", "Zoom &In (Ctrl+Mouse Wheel Up)",
                                   "Zoom &Out (Ctrl+Mouse Wheel Down)", "&Restore Default Zoom", "About",
                                   "&New", "&Open...", "&Save", "Save &As...", "Save a Cop&y As...", "Sa&ve All",
                                   "&Close", "Clos&e All", "Close All but Active Document",
                                   "Close All but Pinned Documents", "Close All to the Left", "Close All to the Right",
                                   "Close All Unchanged", "Re&load from Disk",
                                   // A new tab is Unix (LF), so that item is greyed out.
                                   "Windows (CR LF)", "Macintosh (CR)",
                                   "Begin/End &Select", "Begin/End Select in Column Mode", "Column Mode...",
                                   "Colum&n Editor...", "&Preferences...", "&Keyboard Shortcuts...", "&Theme Editor...",
                                   "&Find...", "Find in Fi&les...", "Find &Next", "Find &Previous", "&Replace...",
                                   "&Select and Find Next", "&Select and Find Previous", "Find (&Volatile) Next", "Find (&Volatile) Previous",
                                   "&Incremental Search", "&Go to...", "Go to &Matching Brace", "Select All In-betw&een {} [] or ()",
                                   "Find characters in rang&e...",
                                   "Go to Next Change",
                                   "Go to Previous Change",
                                   "Clear Change History",
                                   "Toggle Bookmark",
                                   "Next Bookmark",
                                   "Previous Bookmark",
                                   "Clear All Bookmarks",
                                   "Cut Bookmarked Lines",
                                   "Copy Bookmarked Lines",
                                   "Paste to (Replace) Bookmarked Lines",
                                   "Remove Bookmarked Lines",
                                   "Remove Non-Bookmarked Lines",
                                   "Inverse Bookmarks",
                                   "Increase Line Indent",
                                   "Decrease Line Indent",
                                   "&Proper Case",
                                   "Proper Case (blend)",
                                   "&Sentence case",
                                   "Sentence case (blend)",
                                   "&iNVERT cASE",
                                   "&ranDOm CasE",
                                   "Duplicate Current Line",
                                   "Remove Duplicate Lines",
                                   "Remove Consecutive Duplicate Lines",
                                   "Split Lines",
                                   "Join Lines",
                                   "Move Up Current Line",
                                   "Move Down Current Line",
                                   "Remove Empty Lines",
                                   "Remove Empty Lines (Containing Blank characters)",
                                   "Insert Blank Line Above Current",
                                   "Insert Blank Line Below Current",
                                   "Reverse Line Order",
                                   "Randomize Line Order",
                                   "Sort Lines Lexicographically Ascending",
                                   "Sort Lines Lex. Ascending Ignoring Case",
                                   "Sort Lines In Locale Order Ascending",
                                   "Sort Lines As Integers Ascending",
                                   "Sort Lines As Decimals (Comma) Ascending",
                                   "Sort Lines As Decimals (Dot) Ascending",
                                   "Sort Lines By Length Ascending",
                                   "Sort Lines Lexicographically Descending",
                                   "Sort Lines Lex. Descending Ignoring Case",
                                   "Sort Lines In Locale Order Descending",
                                   "Sort Lines As Integers Descending",
                                   "Sort Lines As Decimals (Comma) Descending",
                                   "Sort Lines As Decimals (Dot) Descending",
                                   "Sort Lines By Length Descending",
                                   "Trim Trailing Space",
                                   "Trim Leading Space",
                                   "Trim Leading and Trailing Space",
                                   "EOL to Space",
                                   "Trim both and EOL to Space",
                                   "TAB to Space",
                                   "Space to TAB (All)",
                                   "Space to TAB (Leading)",
                                   "Toggle Single Line Comment",
                                   "Single Line Comment",
                                   "Single Line Uncomment",
                                   "Block Comment",
                                   "Block Uncomment",
                                   "Date Time (short)",
                                   "Date Time (long)",
                                   "Date Time (customized)",
                                   "Copy Current Full File path",
                                   "Copy Current Filename",
                                   "Copy Current Dir. Path",
                                   "Copy All Filenames",
                                   "Copy All File Paths",
                                   "Open File",
                                   "Open Containing Folder in File Manager",
                                   "&Redact Selection █ (Shift: ●)",
                                   "Search on Internet",
                                   "Change Search Engine...",
                                   "Paste HTML Content",
                                   "Paste RTF Content",
                                   "Copy Binary Content",
                                   "Cut Binary Content",
                                   "Paste Binary Content",
                                   "Read-Only on Current Document",
                                   "Read-Only for All Documents",
                                   "Clear Read-Only for All Documents",
                                   "Ignore Case && Whole Word",
                                   "Match Case Only",
                                   "Match Whole Word Only",
                                   "Match Case && Whole Word",
                                   "Undo the Latest Added Multi-Select",
                                   "Skip Current && Go to Next Multi-select",
                                   "Always on &Top", "To&ggle Full Screen Mode", "&Post-It", "D&istraction Free Mode", "&Summary...",
                                   "1st Tab", "2nd Tab", "3rd Tab", "4th Tab", "5th Tab", "6th Tab", "7th Tab", "8th Tab", "9th Tab", "First Tab", "Last Tab", "Next Tab", "Previous Tab",
                                   "Move to Start", "Move to End", "Move Tab Forward", "Move Tab Backward", "&Clone to Other View", "D&ocument List", "&Document Map", "Folder as Wor&kspace", "Function &List", "Open Folder as &Workspace...", "Apply Color 1", "Apply Color 2", "Apply Color 3", "Apply Color 4", "Apply Color 5", "Remove Color",
                                   "Show Space and Tab", "Show End of Line", "Show Non-Printing Characters", "Show Control Characters && Unicode EOL",
                                   "Show All Characters", "Show Indent Guide", "Show Wrap Symbol", "&Word wrap",
                                   "&Hide Lines", "Fold All", "Unfold All", "Fold Current Level",
                                   "Unfold Current Level", "1", "2", "3",
                                   "4", "5", "6", "7",
                                   "8",
                                   "Function Completion", "Word Completion", "Function Parameters Hint",
                                   "Function Parameters Previous Hint", "Function Parameters Next Hint", "Path Completion",
                                   "Character &Panel", "Clipboard &History", "&Rename...", "Load Sess&ion...", "Import...", "Export...", "&Print...", "Print No&w",
                                   "Mar&k...", "Color 1", "Color 2", "Color 3", "Color 4", "Color 5", "Find Mark", "All Colors",
                                   "Clear Color 1", "Clear Color 2", "Clear Color 3", "Clear Color 4", "Clear Color 5", "Clear All Colors",
                                   "Set as &First to Compare", "&Compare", "&Diff since last Save", "Compare with Clip&board", "&SVN Diff", "&Git Diff",
                                   "&Ignore Spaces", "Ig&nore Empty Lines", "Igno&re Case", "Detect &Moves", "Navigati&on Bar",
                                   "Start &Recording", "Custom Text...", QString(QChar(0x26a0)), QString(QChar(0x2014)), "%date%"};
    // Every item of the Encoding menu works, and every language of the Language menu.
    QSet<QString> encodingItems;
    for (QAction *top : topMenus(window)) {
        if (top->text() == "&Language") {
            QList<QAction *> items;
            collectItems({top}, items);
            for (QAction *item : items) {
                if (isLanguageItem(item))
                    encodingItems << item->text();
            }
        }
        if (top->text() == "E&ncoding") {
            QList<QAction *> items;
            collectItems({top}, items);
            for (QAction *item : items)
                encodingItems << item->text();
        }
    }
    QVERIFY(encodingItems.contains("Windows-1252"));
    // Those of the User Defined Languages; their editor needs the settings, which this window hasn't.
    encodingItems += {"User-Defined", "Open User Defined Language folder...", chrono_text::reference_program::name + " User Defined Languages Collection"};
    QCOMPARE(enabled, working + encodingItems);
}

void TestMainWindow::exitClosesTheWindow()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.actionFor(Command::Exit)->trigger();
    QVERIFY(!window.isVisible());
}

void TestMainWindow::typedTextArrivesInTheTextArea()
{
    MainWindow window;
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::keyClicks(window.textArea(), "hello");
    QCOMPARE(textOf(window.textArea()), QByteArray("hello"));
}

void TestMainWindow::theEditItemsActOnTheTextArea()
{
    MainWindow window;
    ScintillaEditBase *textArea = window.textArea();
    textArea->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>("abc"));
    textArea->send(SCI_EMPTYUNDOBUFFER);
    window.actionFor(Command::SelectAll)->trigger();
    window.actionFor(Command::Uppercase)->trigger();
    QCOMPARE(textOf(textArea), QByteArray("ABC"));
    window.actionFor(Command::Undo)->trigger();
    QCOMPARE(textOf(textArea), QByteArray("abc"));
    window.actionFor(Command::Redo)->trigger();
    QCOMPARE(textOf(textArea), QByteArray("ABC"));
    window.actionFor(Command::SelectAll)->trigger();
    window.actionFor(Command::Delete)->trigger();
    QCOMPARE(textOf(textArea), QByteArray(""));
    window.actionFor(Command::ZoomIn)->trigger();
    window.actionFor(Command::ZoomIn)->trigger();
    QCOMPARE(textArea->send(SCI_GETZOOM), sptr_t(2));
    window.actionFor(Command::RestoreDefaultZoom)->trigger();
    QCOMPARE(textArea->send(SCI_GETZOOM), sptr_t(1));
}

void TestMainWindow::cutCopyAndPasteHaveTheirSecondShortcuts()
{
    MainWindow window;
    QCOMPARE(window.actionFor(Command::Cut)->shortcuts(),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_X), QKeySequence(Qt::SHIFT | Qt::Key_Delete)}));
    QCOMPARE(window.actionFor(Command::Copy)->shortcuts(),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_C), QKeySequence(Qt::CTRL | Qt::Key_Insert)}));
    QCOMPARE(window.actionFor(Command::Paste)->shortcuts(),
             QList<QKeySequence>({QKeySequence(Qt::CTRL | Qt::Key_V), QKeySequence(Qt::SHIFT | Qt::Key_Insert)}));
}

void TestMainWindow::theLineKeysAreTheReferenceProgramsOnes()
{
    MainWindow window;
    ScintillaEditBase *textArea = window.textArea();
    textArea->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>("abc"));
    textArea->send(SCI_DOCUMENTEND);
    QTest::keyClick(textArea, Qt::Key_D, Qt::ControlModifier);  // duplicates the line when nothing is selected
    QCOMPARE(textOf(textArea), QByteArray("abc\nabc"));
    QTest::keyClick(textArea, Qt::Key_T, Qt::ControlModifier | Qt::ShiftModifier);  // no longer copies the line
    QCOMPARE(textOf(textArea), QByteArray("abc\nabc"));
    QTest::keyClick(textArea, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);  // deletes the (last) line
    QCOMPARE(textOf(textArea), QByteArray("abc"));
}

void TestMainWindow::controlShiftZRedoes()
{
    MainWindow window;
    window.show();  // its key belongs to the Edit menu, which works in the active window
    QVERIFY(QTest::qWaitForWindowActive(&window));
    ScintillaEditBase *textArea = window.textArea();
    textArea->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>("abc"));
    textArea->send(SCI_EMPTYUNDOBUFFER);
    textArea->send(SCI_SELECTALL);
    textArea->send(SCI_UPPERCASE);
    textArea->send(SCI_UNDO);
    QCOMPARE(textOf(textArea), QByteArray("abc"));
    QTest::keyClick(textArea, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(textOf(textArea), QByteArray("ABC"));
}

void TestMainWindow::controlShiftRightSelectsToTheEndOfTheWord()
{
    MainWindow window;
    ScintillaEditBase *textArea = window.textArea();
    textArea->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>("hello world"));
    textArea->send(SCI_GOTOPOS, 0);
    QTest::keyClick(textArea, Qt::Key_Right, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(textArea->send(SCI_GETSELECTIONEND), sptr_t(5));  // the end of "hello", not the start of "world"
}

void TestMainWindow::controlShiftBracketExtendsToTheNextParagraph()
{
    useUsKeyboard();
    MainWindow window;
    ScintillaEditBase *textArea = window.textArea();
    textArea->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>("one\n\ntwo"));
    textArea->send(SCI_GOTOPOS, 0);
    QTest::keyClick(textArea, Qt::Key_BraceRight, Qt::ControlModifier | Qt::ShiftModifier);  // Ctrl+Shift+] on a US keyboard
    QVERIFY(textArea->send(SCI_GETSELECTIONEND) > 0);
    QCOMPARE(textArea->send(SCI_GETSELECTIONSTART), sptr_t(0));
}

void TestMainWindow::controlMinusOnTheMainKeyboardDoesNotZoom()
{
    MainWindow window;
    ScintillaEditBase *textArea = window.textArea();
    QTest::keyClick(textArea, Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(textArea->send(SCI_GETZOOM), sptr_t(0));
}

void TestMainWindow::theWindowShowsTheApplicationIcon()
{
    MainWindow window;
    QVERIFY(!window.windowIcon().pixmap(32, 32).isNull());
}

void TestMainWindow::aboutAndF1OpenTheAboutBox()
{
    MainWindow window;
    window.show();
    QAction *about = window.actionFor(Command::About);
    QVERIFY(about != nullptr);
    QCOMPARE(about->shortcut(), QKeySequence(Qt::Key_F1));
    QCOMPARE(window.findChild<CAboutBox *>(), nullptr);
    about->trigger();
    auto *box = window.findChild<CAboutBox *>();
    QVERIFY(box != nullptr);
    QVERIFY(box->isVisible());
    // A second time brings the same box to the front instead of opening another.
    about->trigger();
    QCOMPARE(window.findChildren<CAboutBox *>().size(), 1);
    const QStringList texts = [box] {
        QStringList all;
        for (const QLabel *label : box->findChildren<QLabel *>())
            all << label->text();
        return all;
    }();
    QVERIFY2(texts.join(QLatin1Char(' ')).contains(QStringLiteral("Chrono Text")), qPrintable(texts.join(QLatin1Char('|'))));
    QVERIFY2(texts.join(QLatin1Char(' ')).contains(QStringLiteral(CHRONO_TEXT_VERSION)), qPrintable(texts.join(QLatin1Char('|'))));
    box->close();
}

void TestMainWindow::theAboutBoxLicenceHasOneLinePerParagraph()
{
    QFile licence(licenseFilePath());
    QVERIFY2(licence.open(QIODevice::ReadOnly), qPrintable(licence.fileName()));
    const QByteArray text = licence.readAll();
    QVERIFY(!text.contains('\r'));
    // The first sentence of the preamble is one line, not broken inside the sentence.
    const QByteArray first = "The GNU Affero General Public License is a free, copyleft license";
    const qsizetype start = text.indexOf(first);
    QVERIFY(start >= 0);
    const QByteArray line = text.mid(start, text.indexOf('\n', start) - start);
    QVERIFY2(line.contains("network server software."), line.constData());
}

QTEST_MAIN(TestMainWindow)
#include "test_main_window.moc"
