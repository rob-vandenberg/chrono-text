#pragma once

#include "documents/language_settings.h"
#include "menu_table.h"

#include "chrono/regional_formats/c_regional_formats.h"

#include <QMainWindow>

#include <map>
#include <vector>

class CAboutBox;
class CUpdateSteps;
class CUpdater;
class CKeyPairs;
class QAction;
class QMenu;
class QSettings;
class ScintillaEditBase;

namespace chrono_text {
class KeyboardCommands;
class MacroCommands;
class Macros;
class DocumentTabs;
class FileCommands;
class FileViewCommands;
class RecentFiles;
class RecentFilesMenu;
class AutoCompletion;
class CharacterPanel;
class ClipboardPanel;
class DocumentListPanel;
class DocumentMapPanel;
class WorkspacePanel;
class FunctionListPanel;
class DiskCommands;
class SessionCommands;
class PrintCommands;
class Toolbar;
class DockPanel;
class MenuBarView;
class TabButtons;
class ResultsPanel;
class SessionStore;
class EncodingMenu;
class DocumentStatusBar;
class LanguageMenu;
class LineEndingMenu;
class BeginEndSelect;
class ColumnEditor;
class AreaCommands;
class CompareCommands;
class CompareSign;
class NavigationBar;
class InstanceTabs;
class TabCommands;
class TextEditing;
class ViewCommands;
class WindowModes;
class TextHighlights;
class MarkCommands;
class TextStyler;
class UserLanguageCommands;
class LanguageEditorWindows;
class Finder;
class IncrementalSearch;
class CharacterRangeWindow;
class CustomTexts;
class CustomTextInserter;
class DocumentCommands;
class SystemTray;
}

// --- Version ------------------------------------------------------------
// main_window.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: User Defined Languages
// v1.3.175: asksAtLogOut()
// v1.2.162: Comment: the window is called Preferences
// v1.2.156: A dialog box for each step of an update
// v1.0.139: Localization is called Regional Formats
// v1.0.135: The update: its updater and window, Check for Update in the About box, the restart through Exit
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: The tabs that go to another instance know the folder of the copies
// v0.3.127: Tabs that go to another instance
// v0.3.126: A window of its own: the folder of the copies it shows, and the session it saves when it closes
// v0.2.125: The system tray, exit() and keepMuted()
// v0.2.108: Asks for the window Edit Macros
// v0.2.106: The menu Macro
// v0.2.103: The status bar says that a second key is waited for
// v0.2.99: Hides itself before it goes
// v0.2.97: Import... and Export... in the menu File
// v0.2.96: Keyboard Shortcuts...
// v0.2.94: Mark
// v0.2.91: Printing
// v0.2.90: Sessions
// v0.2.89: Commands for the file on disk
// v0.2.88: The menu bar can be hidden; panels open again
// v0.2.87: The toolbar; text commands do nothing from a panel
// v0.2.86: Function List
// v0.2.85: Folder as Workspace
// v0.2.84: Document List and Document Map
// v0.2.83: Two texts side by side
// v0.2.82: The submenu Tab, Ctrl+Tab and the preview
// v0.2.81: The modes of the window, the browsers, Summary and Monitoring
// v0.2.80: The View menu
// v0.2.79: Auto-Completion
// v0.2.78: The Character Panel and the Clipboard History
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.72: The list of search results
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.70: Bookmarks and changed lines
// v0.2.69: Select and Find, Find (Volatile), Incremental Search, Go to..., brackets and characters in range
// v0.1.66: Import and Export
// v0.1.63: The user's own keywords and extensions
// v0.1.60: Theme Editor...
// v0.1.57: The folder of the copies
// v0.1.56: The settings of Languages
// v0.1.55: The settings of Files
// v0.1.54: The settings of Window
// v0.1.52: Custom texts
// v0.1.45: Find
// v0.1.43: The rules of editing; the Localization settings
// v0.0.36: keyboardCommands() gives the commands themselves
// v0.0.31: Every working command can have a key
// v0.0.29: The Settings menu
// v0.0.26: The Column Editor
// v0.0.25: Begin/End Select, in Column Mode, and the Column Mode Tip
// v0.0.23: Edit › EOL Conversion works
// v0.0.20: The text is coloured by the theme
// v0.0.16: The Language menu
// v0.0.15: The status bar
// v0.0.14: The Encoding menu works
// v0.0.13: The open tabs and unsaved changes are kept between starts; Exit does not ask
// v0.0.12: The recent files list; the current file is checked on disk when its tab or the window becomes active
// v0.0.11: The documents in tabs, the File menu's commands and the window title
// v0.0.8: The menu "?" with About, which opens the shared About box; the settings keep its place
// v0.0.7: comeToFront, for a second start; the smallest size
// v0.0.2: Initial release

// The window of Chrono Text: the menus, and the open documents in tabs.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // `settings` keeps the size and place of the windows it opens; without it they open at their first size.
    // `backupFolder` keeps the open tabs and their unsaved changes between starts; without it Exit asks about them.
    explicit MainWindow(QSettings *settings = nullptr, const QString &backupFolder = QString(), QWidget *parent = nullptr);
    ~MainWindow() override;

    // The text area of the current document.
    ScintillaEditBase *textArea() const;
    chrono_text::DocumentTabs *documentTabs() const;
    chrono_text::FileCommands *fileCommands() const;
    chrono_text::RecentFiles *recentFiles() const;
    chrono_text::RecentFilesMenu *recentFilesMenu() const;
    chrono_text::EncodingMenu *encodingMenuItems() const;
    chrono_text::DocumentStatusBar *documentStatusBar() const;
    chrono_text::LanguageMenu *languageMenuItems() const;
    chrono_text::LineEndingMenu *lineEndingMenuItems() const;
    // The Column Editor; null until Edit › Column Editor... first opens it.
    chrono_text::ColumnEditor *columnEditor() const;
    chrono_text::TextStyler *textStyler() const;
    // The languages of the user, and their editor; without settings there is no editor.
    chrono_text::UserLanguageCommands *userLanguages() const { return m_userLanguages; }
    chrono_text::LanguageEditorWindows *languageEditor() const { return m_languageEditor; }
    chrono_text::TextEditing *textEditing() const;
    chrono_text::Finder *finder() const;
    chrono_text::DocumentCommands *documentCommands() const { return m_documentCommands; }
    chrono_text::TextHighlights *textHighlights() const { return m_highlights; }
    chrono_text::MarkCommands *markCommands() const { return m_marks; }
    chrono_text::AutoCompletion *autoCompletion() const { return m_completion; }
    chrono_text::WindowModes *windowModes() const { return m_modes; }
    chrono_text::FileViewCommands *fileViewCommands() const { return m_fileView; }
    chrono_text::TabCommands *tabCommands() const { return m_tabCommands; }
    chrono_text::CharacterPanel *characterPanel() const { return m_characters; }
    chrono_text::ClipboardPanel *clipboardPanel() const { return m_clipboard; }
    chrono_text::DocumentListPanel *documentListPanel() const { return m_documentList; }
    chrono_text::DocumentMapPanel *documentMapPanel() const { return m_documentMap; }
    chrono_text::CompareCommands *compareCommands() const { return m_compare; }
    chrono_text::NavigationBar *navigationBar() const { return m_navigationBar; }
    chrono_text::WorkspacePanel *workspacePanel() const { return m_workspace; }
    chrono_text::FunctionListPanel *functionListPanel() const { return m_functions; }
    chrono_text::MenuBarView *menuBarView() const { return m_menuBarView; }
    chrono_text::TabButtons *tabButtons() const { return m_tabButtons; }
    chrono_text::SystemTray *systemTray() const { return m_tray; }
    // The panels that can open again at the next start, in the order of Settings.
    std::vector<chrono_text::DockPanel *> reopeningPanels() const;
    chrono_text::DiskCommands *diskCommands() const { return m_disk; }
    chrono_text::SessionCommands *sessionCommands() const { return m_sessions; }
    chrono_text::InstanceTabs *instanceTabs() const { return m_instanceTabs; }
    chrono_text::PrintCommands *printCommands() const { return m_printing; }
    chrono_text::Toolbar *toolbar() const { return m_toolbar; }
    chrono_text::ResultsPanel *resultsPanel() const { return m_results; }
    chrono_text::IncrementalSearch *incrementalSearch() const { return m_incremental; }
    // Find characters in range; null until it is first opened.
    chrono_text::CharacterRangeWindow *characterRangeWindow() const { return m_characterRange; }
    chrono_text::CustomTexts *customTexts() const;
    chrono_text::CustomTextInserter *customTextInserter() const;
    // How the numbers the program shows are written; the settings hold it at the start.
    void setRegionalFormats(const CRegionalFormats &regionalFormats);
    const chrono_text::LanguageSettings &languageSettings() const { return m_languageSettings; }
    void setLanguageSettings(const chrono_text::LanguageSettings &settings);
    // The user's own extensions count from now on: for files that are opened, and for the tabs whose language the user didn't choose.
    void useOwnExtensions();
    // Where the open tabs and their unsaved changes are kept; empty when they are not.
    const QString &backupFolder() const { return m_backupFolder; }
    // A later window keeps no tabs between starts, but shows where the first one keeps them (Preferences › Files › Startup).
    void showBackupFolder(const QString &folder);
    // The window of a session of its own: it saves its tabs in this session file when it closes.
    void saveSessionAtClose(const QString &path) { m_sessionAtClose = path; }
    // Whether unsaved texts are asked about at a log out, because the next start doesn't bring them back.
    bool asksAtLogOut() const;
    // The desktop logs out: false when the user wants to stay.
    bool askBeforeLogOut();
    // Whether the title names the file without its folder. Kept only by keepTitle().
    bool hasShortTitle() const { return m_hasShortTitle; }
    void setHasShortTitle(bool isShort);
    void keepTitle();
    void writeTitle(QSettings &settings) const;
    static bool hasKeptShortTitle(const QSettings &settings);
    // Keeps whether the sounds are muted (chrono_text::sounds) for the next start.
    void keepMuted();
    // The action of a menu item with a command; null for a command no menu item has.
    QAction *actionFor(Command command) const;

    // File › Exit: closes the window for good, never into the system tray. False when the user keeps it open.
    bool exit();

    // A second start asked this window to come to the front; the token, when there is one, lets Wayland allow it.
    void comeToFront(const QByteArray &activationToken = {});

    // Opens the About box, or brings it to the front when it is open already.
    CAboutBox *showAbout();

    // The update (cpp-application-requirements.md, section 11), kept in the settings: made by the program, never by a
    // test, so no test reaches the network. Its Restart leaves as Exit does, which keeps the open tabs and their
    // unsaved changes in the backup, or asks about them, and then starts the installed new version.
    void makeUpdates();
    CUpdater *updater() const { return m_updater; }

    // Every working command and its keys.
    chrono_text::KeyboardCommands &keyboardCommands() const;
    // The status bar says when these wait for the second key of a shortcut, also those of another window.
    void tellWaiting(const CKeyPairs &pairs);

signals:
    // Settings › Preferences... was chosen.
    void preferencesAsked();
    // Settings › Keyboard Shortcuts... was chosen.
    void keyboardShortcutsAsked();
    // Macro › Edit Macros... was chosen.
    void editMacrosAsked();
    void importAsked();
    void exportAsked();
    // Edit › On Selection › Change Search Engine... was chosen.
    void searchEngineAsked();
    // "Toolbar Settings..." in the menu of the toolbar was chosen.
    void toolbarSettingsAsked();
    // Settings › Theme Editor... was chosen.
    void themeEditorAsked();

protected:
    // No menu for the panels on a right click anywhere.
    QMenu *createPopupMenu() override { return nullptr; }
    // Keeps the tabs for the next start; when there is no backup folder, or it cannot be written, it asks about
    // unsaved documents first, and Cancel keeps the window open.
    void closeEvent(QCloseEvent *event) override;
    // The changes of the user's languages; false when they can't be written and the user wants to stay.
    bool saveLanguages();
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    // The window got the focus back: another program may have changed the current file.
    void changeEvent(QEvent *event) override;

private:
    void run(Command command);
    void showTitle();
    void clearChangeHistory();
    void addToolbar();
    void addMenuBarView();
    void openPanelsAgain();
    void guardTextCommands();
    void showWorkspaceItem();
    void takeFileSettings();

    QSettings *m_settings;
    QString m_backupFolder;
    QString m_sessionAtClose;
    chrono_text::DocumentTabs *m_tabs;
    chrono_text::FileCommands *m_files;
    chrono_text::RecentFiles *m_recent;
    chrono_text::RecentFilesMenu *m_recentMenu = nullptr;
    chrono_text::SessionStore *m_session = nullptr;
    chrono_text::EncodingMenu *m_encodingMenu = nullptr;
    chrono_text::DocumentStatusBar *m_statusBar = nullptr;
    chrono_text::LanguageMenu *m_languageMenu = nullptr;
    chrono_text::LineEndingMenu *m_lineEndingMenu = nullptr;
    chrono_text::BeginEndSelect *m_beginEndSelect = nullptr;
    chrono_text::KeyboardCommands *m_keyboardCommands = nullptr;
    chrono_text::ColumnEditor *m_columnEditor = nullptr;
    chrono_text::TextStyler *m_styler = nullptr;
    chrono_text::UserLanguageCommands *m_userLanguages = nullptr;
    chrono_text::LanguageEditorWindows *m_languageEditor = nullptr;
    chrono_text::TextEditing *m_editing = nullptr;
    chrono_text::IncrementalSearch *m_incremental = nullptr;
    chrono_text::CharacterRangeWindow *m_characterRange = nullptr;
    chrono_text::Finder *m_finder = nullptr;
    chrono_text::ResultsPanel *m_results = nullptr;
    chrono_text::TextHighlights *m_highlights = nullptr;
    chrono_text::MarkCommands *m_marks = nullptr;
    chrono_text::CustomTexts *m_customTexts = nullptr;
    chrono_text::CustomTextInserter *m_textInserter = nullptr;
    chrono_text::Macros *m_macros = nullptr;
    chrono_text::MacroCommands *m_macroCommands = nullptr;
    chrono_text::DocumentCommands *m_documentCommands = nullptr;
    chrono_text::ViewCommands *m_view = nullptr;
    chrono_text::FileViewCommands *m_fileView = nullptr;
    chrono_text::WindowModes *m_modes = nullptr;
    chrono_text::TabCommands *m_tabCommands = nullptr;
    chrono_text::AreaCommands *m_areaCommands = nullptr;
    chrono_text::InstanceTabs *m_instanceTabs = nullptr;
    chrono_text::AutoCompletion *m_completion = nullptr;
    chrono_text::CharacterPanel *m_characters = nullptr;
    chrono_text::ClipboardPanel *m_clipboard = nullptr;
    chrono_text::DocumentListPanel *m_documentList = nullptr;
    chrono_text::DocumentMapPanel *m_documentMap = nullptr;
    chrono_text::CompareCommands *m_compare = nullptr;
    chrono_text::NavigationBar *m_navigationBar = nullptr;
    chrono_text::CompareSign *m_compareSign = nullptr;
    chrono_text::WorkspacePanel *m_workspace = nullptr;
    chrono_text::FunctionListPanel *m_functions = nullptr;
    chrono_text::Toolbar *m_toolbar = nullptr;
    chrono_text::DiskCommands *m_disk = nullptr;
    chrono_text::SessionCommands *m_sessions = nullptr;
    chrono_text::PrintCommands *m_printing = nullptr;
    chrono_text::MenuBarView *m_menuBarView = nullptr;
    chrono_text::TabButtons *m_tabButtons = nullptr;
    bool m_hasPainted = false;
    CRegionalFormats m_regionalFormats;
    bool m_hasShortTitle = false;
    chrono_text::LanguageSettings m_languageSettings;
    bool m_hasAnsweredLogOut = false;  // the program will be told to quit next
    bool m_isQuitting = false;
    bool m_isExiting = false;  // Exit, or the program quits: the window doesn't close into the system tray
    chrono_text::SystemTray *m_tray = nullptr;
    CAboutBox *m_about = nullptr;
    CUpdater *m_updater = nullptr;
    CUpdateSteps *m_updateSteps = nullptr;
    std::map<Command, QAction *> m_actions;
};
