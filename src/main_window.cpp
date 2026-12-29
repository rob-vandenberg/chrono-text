#include "chrono/dialog/c_window_blocker.h"
#include "files_on_disk/shown_path.h"
#include "main_window.h"

#include "compare/compare_commands.h"
#include "compare/compare_sign.h"
#include "compare/comparisons.h"
#include "compare/navigation_bar.h"
#include "tabs/area_commands.h"
#include "chrono/updates/c_update_steps.h"
#include "documents/text_scaling.h"
#include "tabs/instance_tabs.h"
#include "tabs/tab_buttons.h"
#include "tabs/tab_commands.h"
#include "view/file_view_commands.h"
#include "view/view_commands.h"
#include "toolbar/toolbar.h"
#include "view/window_modes.h"

#include "edit_commands/document_commands.h"
#include "edit_commands/edit_commands.h"
#include "highlights/text_highlights.h"

#include "character_panel/character_panel.h"
#include "completion/auto_completion.h"
#include "completion/completion_list.h"
#include "completion/parameter_box.h"
#include "clipboard_history/clipboard_history.h"
#include "clipboard_history/clipboard_panel.h"
#include "chrono/about_box/c_about_box.h"
#include "language_switch.h"
#include "license_file.h"
#include "macros/macro_commands.h"
#include "macros/macros.h"
#include "menu_bar_keys.h"
#include "menu_bar_view.h"
#include "marks/mark_commands.h"
#include "menu_builder.h"
#include "scale_keys.h"
#include "sounds.h"
#include "system_tray.h"
#include "settings/installed_fonts.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"
#include "settings_pages/theme_choice_page.h"
#include "chrono/look/window_place.h"
#include "workspace/workspace_panel.h"
#include "chrono/look/scaled_sizes.h"
#include "menus/menus.h"
#include "custom_texts/custom_text_inserter.h"
#include "custom_texts/custom_texts.h"
#include "documents/document.h"
#include "documents/languages.h"
#include "document_list/document_list_panel.h"
#include "document_map/document_map_panel.h"
#include "documents/document_tabs.h"
#include "files_on_disk/disk_commands.h"
#include "files_on_disk/file_drops.h"
#include "printing/print_commands.h"
#include "sessions/session_commands.h"
#include "function_list/function_list_panel.h"
#include "documents/file_commands.h"
#include "documents/file_dialogs.h"
#include "documents/questions.h"
#include "documents/recent_files.h"
#include "documents/recent_files_menu.h"
#include "documents/session_store.h"
#include "documents/encoding_commands.h"
#include "documents/begin_end_select.h"
#include "documents/bookmarks.h"
#include "documents/changed_lines.h"
#include "documents/column_editing.h"
#include "documents/column_editor.h"
#include "documents/column_mode_tip.h"
#include "documents/encoding_menu.h"
#include "documents/line_ending_menu.h"
#include "documents/document_status_bar.h"
#include "documents/language_menu.h"
#include "keyboard_commands.h"
#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/pages/c_key_question.h"
#include "documents/text_editing.h"
#include "documents/text_styler.h"
#include "chrono/dialog/c_dialog_box.h"
#include "language_editor/language_editor_windows.h"
#include "user_languages/user_language_commands.h"
#include "user_languages/user_languages.h"
#include "documents/whole_line.h"
#include "search/brackets.h"
#include "search/character_range_window.h"
#include "panels/text_command_keys.h"
#include "search/finder.h"
#include "search/go_to_window.h"
#include "search/incremental_search.h"
#include "search_results/results_panel.h"
#include "view/kept_window_places.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFileInfo>
#include <QAction>
#include <QCloseEvent>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QSessionManager>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// main_window.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The submenu Open Recent Files... below Open...
// v2.0.198: Compare
// v2.0.197: User Defined Languages
// v2.0.194: Ctrl+Shift+R starts and stops recording (D-009)
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.3.180: The windows for files, folders, colors and printing keep their size and place in its settings
// v1.3.175: A later window asks about its unsaved texts at a log out
// v1.2.174: Paths are shown as Windows writes them
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.156: A dialog box for each step of an update; the About box keeps its place by itself; our own modal in place of Qt's
// v1.1.153: Light or dark from the colour table of the library, which also gives the About box its frame colour
// v1.0.139: Localization is called Regional Formats
// v1.0.137: Restore Default Zoom goes back to the standard level, +1
// v1.0.135: The About box has the repository and Check for Update
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: The tabs that go to another instance know the folder of the copies
// v0.3.127: Tabs that go to another instance: Move to New Instance, Open in New Instance, and a tab dragged out of the window
// v0.3.126: The window of a session of its own saves its tabs in the session file when it closes
// v0.2.125: The system tray: minimizing and closing to it, and Exit that always ends the program; the beep when there is no next or previous change, and the sounds muted at the start
// v0.2.121: The level of text area scaling comes back at the start and is kept at once
// v0.2.116: Whether the lists of fonts show only monospaced ones
// v0.2.115: The font, size and line height of Settings
// v0.2.108: Asks for the window Edit Macros
// v0.2.107: Macros with searches
// v0.2.106: The menu Macro
// v0.2.103: The status bar says that a second key is waited for
// v0.2.99: The list and the box of Auto-Completion have the colors of the theme; a window that is open hides before it goes
// v0.2.97: Import... and Export... in the menu File
// v0.2.96: Keyboard Shortcuts...
// v0.2.94: Mark
// v0.2.92: Dropped files, backup in Replace in Files
// v0.2.91: Printing
// v0.2.90: Sessions and Restore Previous Session
// v0.2.89: Commands for the file on disk; the bar of Incremental Search keeps its keys
// v0.2.88: The menu bar can be hidden; panels open again
// v0.2.87: The toolbar; text commands do nothing from a panel
// v0.2.86: Function List
// v0.2.85: Folder as Workspace
// v0.2.84: Document List and Document Map
// v0.2.83: Two texts side by side
// v0.2.82: The submenu Tab, Ctrl+Tab and the preview
// v0.2.81: The modes of the window, the browsers, Summary and Monitoring; back from the taskbar as it was
// v0.2.80: The View menu
// v0.2.79: Auto-Completion
// v0.2.78: The Character Panel and the Clipboard History
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.75: The Edit menu: Indent, Convert Case, Line Operations and Blank Operations
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.70: Bookmarks and changed lines
// v0.2.69: Select and Find, Find (Volatile), Incremental Search, Go to..., brackets and characters in range
// v0.1.66: Import and Export
// v0.1.63: The user's own keywords and extensions
// v0.1.60: Theme Editor...
// v0.1.58: One value for all styles
// v0.1.57: The folder of the copies
// v0.1.56: The settings of Languages
// v0.1.55: The settings of Files
// v0.1.54: The settings of Window
// v0.1.52: Custom texts
// v0.1.49: Replace
// v0.1.46: The menus of the status bar
// v0.1.45: Find..., Find Next and Find Previous
// v0.1.43: The rules of editing; Cut and Copy take the whole line; the numbers follow the Localization settings
// v0.0.40: The text look of the settings
// v0.0.37: Alt and the menu bar
// v0.0.36: keyboardCommands() gives the commands themselves
// v0.0.32: The kept themes of the text
// v0.0.31: Every working command can have a key
// v0.0.29: The Settings menu
// v0.0.26: Edit › Column Editor... opens the Column Editor
// v0.0.25: Begin/End Select, in Column Mode, and the Column Mode Tip
// v0.0.24: Paste puts one line at each caret when the counts match; Delete removes line endings at every caret
// v0.0.23: Edit › EOL Conversion works
// v0.0.21: The text area follows light or dark
// v0.0.20: The text is coloured by the theme
// v0.0.16: The Language menu
// v0.0.15: The status bar
// v0.0.14: The Encoding menu works
// v0.0.13: The open tabs and unsaved changes are kept between starts; Exit does not ask
// v0.0.12: The recent files list, Reload from Disk; the current file is checked on disk when its tab or the window
//          becomes active
// v0.0.11: The documents in tabs, the File menu's commands and the window title
// v0.0.10: The keys of the UI scaling
// v0.0.8: The menu "?" with About, which opens the shared About box
// v0.0.7: comeToFront; the content is at least 320 x 180 at 100%
// v0.0.4: The window icon
// v0.0.3: The text area gets the reference program's default keys
// v0.0.2: Initial release

namespace {

const QString shortTitleKey = QStringLiteral("window/title-only-file-name");

} // namespace

MainWindow::MainWindow(QSettings *settings, const QString &backupFolder, QWidget *parent)
    : QMainWindow(parent)
    , m_settings(settings)
    , m_backupFolder(backupFolder)
    , m_tabs(new chrono_text::DocumentTabs(this))
    , m_files(new chrono_text::FileCommands(m_tabs, this, chrono_text::askWithMessageBox,
                                            chrono_text::standardFileDialogs()))
    , m_recent(new chrono_text::RecentFiles(settings, this))
{
    chrono_text::kept_window_places::keepIn(settings);
    setWindowIcon(QIcon(QStringLiteral(":/chrono-text.svg")));
    auto *center = new QWidget;
    auto *column = new QVBoxLayout(center);  // the bar of Incremental Search comes above or below the tabs
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    auto *texts = new QHBoxLayout;  // beside them comes the navigation bar of a comparison
    texts->setSpacing(0);
    texts->addWidget(m_tabs, 1);
    column->addLayout(texts, 1);
    setCentralWidget(center);
    m_tabs->setSettings(chrono_text::keptTabSettings(settings));
    m_files->useSettings(settings);
    const chrono_text::FileSettings &fileSettings = m_files->settings();
    m_recent->keepMost(fileSettings.recentFiles);
    if (fileSettings.checksRecentFiles)
        m_recent->removeMissing();
    if (m_settings != nullptr)
        m_hasShortTitle = hasKeptShortTitle(*m_settings);
    m_tray = new chrono_text::SystemTray(*this, m_settings);
    if (m_settings != nullptr)
        chrono_text::sounds::setMuted(chrono_text::sounds::isKeptMuted(*m_settings));
    // Queued: the click on the button of the tab that closed is still being answered.
    connect(m_files, &chrono_text::FileCommands::leaveAsked, this, &MainWindow::exit, Qt::QueuedConnection);
    connect(m_tabs, &chrono_text::DocumentTabs::currentChanged, this, [this] { showTitle(); });
    connect(m_tabs, &chrono_text::DocumentTabs::documentChanged, this, [this] { showTitle(); });
    // A tab that becomes current shows whether another program changed its file, once the switch is done.
    connect(m_tabs, &chrono_text::DocumentTabs::currentChanged, this,
            [this] { QTimer::singleShot(0, m_files, &chrono_text::FileCommands::checkCurrentOnDisk); });
    connect(m_files, &chrono_text::FileCommands::fileClosed, m_recent, &chrono_text::RecentFiles::add);
    connect(m_files, &chrono_text::FileCommands::fileOpened, m_recent, &chrono_text::RecentFiles::remove);
    // Every tab is coloured by the theme, from its first moment.
    m_styler = new chrono_text::TextStyler(m_tabs, chrono_text::textModeOf(this), chrono_text::keptModeThemes(settings),
                                            chrono_text::keptTextLook(settings), chrono_text::all_styles::kept(settings),
                                            chrono_text::text_font::kept(settings));
    chrono_text::InstalledFonts::instance().setOnlyMonospaced(chrono_text::text_font::onlyMonospaced(settings));
    if (settings != nullptr)
        m_styler->scaling().setLevel(chrono_text::text_scaling::kept(*settings));
    connect(&m_styler->scaling(), &chrono_text::TextScaling::levelChanged, this, [this](int level) {
        if (m_settings != nullptr)
            chrono_text::text_scaling::keep(*m_settings, level);
    });
    // The languages of the user are there before the tabs that have them.
    m_userLanguages = new chrono_text::UserLanguageCommands(m_tabs, m_styler, m_settings, this);
    m_userLanguages->readFiles();
    m_editing = new chrono_text::TextEditing(m_tabs, chrono_text::keptTypingRules(settings), chrono_text::keptIndentation(settings));
    // Before the tabs of the last time come back.
    const chrono_text::LanguageSettings languages = chrono_text::keptLanguageSettings(settings);
    m_styler->setSqlBackslashEscapes(languages.sqlHasBackslashEscapes);
    m_styler->setOwnKeywords(languages.keywords);
    chrono_text::own_words::useExtensions(languages.extensions);
    // The tabs of the last time, unsaved changes included (decision 12); else one new tab.
    if (!backupFolder.isEmpty())
        m_session = new chrono_text::SessionStore(m_tabs, backupFolder, this);
    if (m_session == nullptr || !m_session->restore(fileSettings)) {
        m_files->newFile();
    } else if (fileSettings.opensNewFile) {
        // An empty new tab that came back is the new file: else there would be one more at every start.
        const std::vector<chrono_text::Document *> open = m_tabs->documents();
        const auto empty = std::find_if(open.begin(), open.end(), [](const chrono_text::Document *document) { return document->isEmptyUnchangedNew(); });
        empty == open.end() ? static_cast<void>(m_files->newFile()) : m_tabs->setCurrent(*empty);
    }

    for (const MenuDefinition *definition : {&fileMenu(), &editMenu(), &searchMenu(), &viewMenu(), &encodingMenu(), &languageMenu(), &settingsMenu(), &macroMenu(), &helpMenu()}) {
        for (const auto &[command, action] : addMenu(menuBar(), *definition)) {
            m_actions[command] = action;
            connect(action, &QAction::triggered, this, [this, command = command] { run(command); });
        }
    }
    if (QAction *exit = actionFor(Command::Exit); exit != nullptr) {
        if (auto *fileMenu = qobject_cast<QMenu *>(exit->parent()))
            m_recentMenu = new chrono_text::RecentFilesMenu(fileMenu, m_recent, m_files);
    }
    m_statusBar = new chrono_text::DocumentStatusBar(statusBar(), m_tabs, m_settings);
    if (m_settings != nullptr)
        m_regionalFormats.read(*m_settings);
    m_statusBar->setRegionalFormats(m_regionalFormats);
    connect(m_statusBar, &chrono_text::DocumentStatusBar::goToAsked, actionFor(Command::GoTo), &QAction::trigger);
    // A result while the Find window is closed, and why a custom text was not put in, show in the status bar for a moment.
    const auto showResult = [this](const QString &result) {
        constexpr int moment = 5000;  // milliseconds
        result.isEmpty() ? statusBar()->clearMessage() : statusBar()->showMessage(result, moment);
    };
    m_finder = new chrono_text::Finder(m_tabs, m_styler, m_settings, showResult,
                                       {actionFor(Command::Find), actionFor(Command::FindNext), actionFor(Command::FindPrevious), actionFor(Command::Replace),
                                        actionFor(Command::FindInFiles), actionFor(Command::Mark)}, this);
    m_finder->setRegionalFormats(m_regionalFormats);
    m_results = new chrono_text::ResultsPanel(m_tabs, m_files, m_styler, m_settings, showResult, this);
    m_finder->setResultsPanel(m_results);
    const auto showUsable = [this] {
        actionFor(Command::SearchResultsWindow)->setEnabled(m_results->isUsable());
        for (const Command command : {Command::NextResult, Command::PreviousResult})
            actionFor(command)->setEnabled(m_results->list()->hasResults());
    };
    connect(m_results, &chrono_text::ResultsPanel::usableChanged, this, showUsable);
    showUsable();
    m_highlights = new chrono_text::TextHighlights(m_tabs, m_styler, chrono_text::keptHighlightRules(m_settings),
                                                   [this] { return m_finder->options(); }, showResult, this);
    m_marks = new chrono_text::MarkCommands({.tabs = m_tabs, .styler = m_styler, .rules = [this] { return m_highlights->rules(); }, .showResult = showResult}, m_actions, this);
    m_finder->setMarkColors([this] { return m_marks->palette(); });
    m_incremental = new chrono_text::IncrementalSearch(m_tabs, m_styler, m_settings, column, actionFor(Command::FindNext), actionFor(Command::FindPrevious), this);
    m_incremental->setRegionalFormats(m_regionalFormats);
    m_languageMenu = new chrono_text::LanguageMenu(menuBar(), m_tabs);
    if (QAction *define = actionFor(Command::DefineLanguage); m_settings == nullptr) {
        define->setEnabled(false);
    } else {
        define->setCheckable(true);
        m_languageEditor = new chrono_text::LanguageEditorWindows(*m_userLanguages, *m_styler, *m_settings, this);
        connect(m_languageEditor, &chrono_text::LanguageEditorWindows::openChanged, define, &QAction::setChecked);
    }
    m_lineEndingMenu = new chrono_text::LineEndingMenu(menuBar(), m_tabs);
    m_beginEndSelect = new chrono_text::BeginEndSelect(m_tabs, actionFor(Command::BeginEndSelect), actionFor(Command::BeginEndSelectColumn), this);
    m_encodingMenu = new chrono_text::EncodingMenu(menuBar(), m_tabs, new chrono_text::EncodingCommands(m_files, this));
    m_statusBar->setMenu(chrono_text::StatusBarSections::Language, m_languageMenu->menu());
    m_statusBar->setMenu(chrono_text::StatusBarSections::LineEnding, m_lineEndingMenu->menu());
    m_statusBar->setMenu(chrono_text::StatusBarSections::Encoding, m_encodingMenu->menu());
    m_customTexts = new chrono_text::CustomTexts(m_settings, this);
    m_textInserter = new chrono_text::CustomTextInserter(m_customTexts, m_tabs, actionFor(Command::CustomText), showResult, this);
    m_textInserter->setRegionalFormats(m_regionalFormats);
    m_documentCommands = new chrono_text::DocumentCommands({.tabs = m_tabs, .files = m_files, .editing = m_editing, .finder = m_finder}, m_actions, showResult, this);
    m_documentCommands->setRegionalFormats(m_regionalFormats);
    m_printing = new chrono_text::PrintCommands({.tabs = m_tabs, .files = m_files, .window = this}, chrono_text::keptPrintSettings(m_settings));
    m_printing->setRegionalFormats(m_regionalFormats);
    m_disk = new chrono_text::DiskCommands({.tabs = m_tabs, .files = m_files, .window = this}, m_actions);
    connect(m_documentCommands, &chrono_text::DocumentCommands::searchEngineAsked, this, &MainWindow::searchEngineAsked);
    m_view = new chrono_text::ViewCommands({.tabs = m_tabs, .styler = m_styler, .editing = m_editing, .settings = m_settings}, m_actions, this);
    m_completion = new chrono_text::AutoCompletion(m_tabs, chrono_text::keptCompletionRules(m_settings),
                                                   [this](const chrono_text::Document &document) { return m_documentCommands->folderOf(document); }, this);
    m_completion->followTheme(m_styler);
    m_fileView = new chrono_text::FileViewCommands({.tabs = m_tabs, .files = m_files, .window = this}, m_actions, showResult, this);
    m_fileView->setRegionalFormats(m_regionalFormats);
    addToolbar();
    addMenuBarView();
    m_modes = new chrono_text::WindowModes({.window = this, .tabs = m_tabs, .statusBar = m_statusBar, .toolbar = m_toolbar, .menuBar = m_menuBarView, .styler = m_styler,
                                            .needsEscape = [this] { return m_completion->list()->isVisible() || m_completion->box()->isVisible(); }}, m_actions, this);
    connect(m_modes, &chrono_text::WindowModes::textAlone, this, [this] { m_incremental->close(); });
    m_tabCommands = new chrono_text::TabCommands({.tabs = m_tabs, .files = m_files, .styler = m_styler, .settings = m_settings, .window = this}, m_actions, this);
    m_areaCommands = new chrono_text::AreaCommands(m_tabs, m_settings, m_actions, this);
    m_compare = new chrono_text::CompareCommands({.tabs = m_tabs, .files = m_files, .styler = m_styler, .window = this, .settings = m_settings}, m_actions);
    connect(m_compare->comparisons(), &chrono_text::Comparisons::changed, this, [this] { m_areaCommands->setCompared(m_compare->comparisons()->inView() != nullptr); });
    m_navigationBar = new chrono_text::NavigationBar(m_compare, m_tabs, m_styler, m_settings);
    texts->addWidget(m_navigationBar);
    m_compareSign = new chrono_text::CompareSign(m_compare);
    m_compareSign->setRegionalFormats(m_regionalFormats);
    statusBar()->addPermanentWidget(m_compareSign);
    m_instanceTabs = new chrono_text::InstanceTabs({.tabs = m_tabs, .files = m_files, .window = this, .leave = [this] { exit(); },
                                                     .copiesFolder = [this] { return m_backupFolder; }}, m_actions);
    // Two panels at one side share it with tabs, never one above the other.
    setDockOptions(AnimatedDocks | AllowTabbedDocks | ForceTabbedDocks);
    const auto insertText = [this](const QByteArray &text) { m_documentCommands->insertText(text); };
    m_characters = new chrono_text::CharacterPanel(m_tabs, [this](const QByteArray &text) { m_documentCommands->insertCharacter(text); }, m_settings, this);
    m_characters->followedBy(actionFor(Command::CharacterPanel));
    m_clipboard = new chrono_text::ClipboardPanel(new chrono_text::ClipboardHistory(this), m_tabs, insertText, m_settings, this);
    m_clipboard->followedBy(actionFor(Command::ClipboardHistory));
    m_documentList = new chrono_text::DocumentListPanel({.tabs = m_tabs, .files = m_files, .actions = m_actions,
                                                         .folderOf = [this](const chrono_text::Document &document) { return m_documentCommands->folderOf(document); }},
                                                        m_tabCommands, m_settings, this);
    m_documentList->followedBy(actionFor(Command::DocumentList));
    m_documentMap = new chrono_text::DocumentMapPanel(m_tabs, m_styler, m_settings, this);
    m_documentMap->followedBy(actionFor(Command::DocumentMap));
    m_workspace = new chrono_text::WorkspacePanel({.tabs = m_tabs, .files = m_files, .findIn = [this](const QString &folder) { m_finder->openIn(folder); },
                                                   .showMessage = showResult}, m_settings, this);
    m_workspace->followedBy(actionFor(Command::FolderAsWorkspace));
    m_sessions = new chrono_text::SessionCommands({.tabs = m_tabs, .files = m_files, .workspace = m_workspace, .store = m_session, .window = this}, m_actions);
    m_files->setSessions({.isSession = [this](const QString &path) { return m_sessions->isSession(path); }, .load = [this](const QString &path) { m_sessions->load(path); }});
    m_files->setFolderTaker([this](const QString &folder) { m_workspace->addFolder(folder); });
    new chrono_text::FileDrops({.tabs = m_tabs, .files = m_files, .window = this});
    m_functions = new chrono_text::FunctionListPanel(m_tabs, m_settings, this);
    m_functions->followedBy(actionFor(Command::FunctionList));
    m_macros = new chrono_text::Macros(m_settings, this);
    guardTextCommands();
    connect(m_tabs, &chrono_text::DocumentTabs::currentChanged, this, &MainWindow::showWorkspaceItem);
    connect(m_tabs, &chrono_text::DocumentTabs::documentChanged, this, &MainWindow::showWorkspaceItem);
    showWorkspaceItem();
    auto *startOrStop = new QAction(this);
    startOrStop->setData(QStringLiteral("Start or Stop Recording"));
    showTranslated(this, [startOrStop] { startOrStop->setText(tr("Start or Stop Recording")); });
    startOrStop->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+R"), QKeySequence::PortableText));
    addAction(startOrStop);
    m_keyboardCommands = new chrono_text::KeyboardCommands(menuBar(), addScaleKeys(this, m_settings), m_customTexts, {m_macros, startOrStop}, m_settings);
    m_keyboardCommands->setRegionalFormats(m_regionalFormats);
    m_macroCommands = new chrono_text::MacroCommands({.tabs = m_tabs, .commands = m_keyboardCommands, .finder = m_finder, .completion = m_completion, .statusBar = m_statusBar,
                                                      .startOrStop = startOrStop,
                                                      .hasShift = [this](const QString &command) {
                                                          return m_keyboardCommands->action(command) == actionFor(Command::RedactSelection) && m_documentCommands->redactsWithDots();
                                                      },
                                                      .setShift = [this](std::optional<bool> hasShift) { m_documentCommands->setShift(hasShift); },
                                                      .window = this, .settings = m_settings}, m_actions);
    new chrono_text::MenuBarKeys(menuBar(), *m_keyboardCommands);
    tellWaiting(*m_keyboardCommands->pairs());
    connect(m_tabs, &chrono_text::DocumentTabs::currentChanged, m_keyboardCommands->pairs(), &CKeyPairs::end);
    // Now that every command has its name, by its place in the menus, the recent files move to their submenu.
    if (m_recentMenu != nullptr)
        m_recentMenu->moveBelow(actionFor(Command::Open));
    connect(m_files, &chrono_text::FileCommands::settingsChanged, this, &MainWindow::takeFileSettings);
    takeFileSettings();
    setLanguageSettings(chrono_text::keptLanguageSettings(m_settings));
    // Log out, where the desktop asks its programs first. Direct: the session manager waits for the answer.
    connect(qApp, &QGuiApplication::commitDataRequest, this, [this](QSessionManager &manager) {
        if (!asksAtLogOut() || !manager.allowsInteraction()) {
            m_userLanguages->saveAll();
            if (m_session != nullptr)
                m_session->storeNow();
            return;
        }
        // Not release() after cancel(): that tells the desktop first that it may go on.
        if (askBeforeLogOut())
            manager.release();
        else
            manager.cancel();
    }, Qt::DirectConnection);
    qApp->installEventFilter(this);
    textArea()->setFocus();
    // The smallest content of the main window (cpp-application-requirements.md, section 2.3 item 7), scaled.
    constexpr int smallestWidth = 320;
    constexpr int smallestHeight = 180;
    chrono_text::setScaledMinimumWidth(this, smallestWidth);
    chrono_text::setScaledMinimumHeight(this, smallestHeight);
}

MainWindow::~MainWindow()
{
    // Panels tell that they are hidden, and what listens needs a whole window.
    hide();
    // It has text areas of the tabs in use.
    delete m_compareSign;
    delete m_navigationBar;
    delete m_compare;
}
void MainWindow::comeToFront(const QByteArray &activationToken)
{
    if (!activationToken.isEmpty()) {
        // Where Qt takes it from when a window is activated: on Wayland it lets this window come to the front.
        qputenv("XDG_ACTIVATION_TOKEN", activationToken);
    }
    if (isMinimized())
        setWindowState(windowState() & ~Qt::WindowMinimized);  // maximized or full screen, it stays so
    show();
    raise();
    activateWindow();
}

ScintillaEditBase *MainWindow::textArea() const
{
    return m_tabs->current()->textArea();
}

chrono_text::DocumentTabs *MainWindow::documentTabs() const
{
    return m_tabs;
}

chrono_text::FileCommands *MainWindow::fileCommands() const
{
    return m_files;
}

chrono_text::RecentFiles *MainWindow::recentFiles() const
{
    return m_recent;
}

chrono_text::RecentFilesMenu *MainWindow::recentFilesMenu() const
{
    return m_recentMenu;
}

chrono_text::EncodingMenu *MainWindow::encodingMenuItems() const
{
    return m_encodingMenu;
}

chrono_text::DocumentStatusBar *MainWindow::documentStatusBar() const
{
    return m_statusBar;
}

chrono_text::LanguageMenu *MainWindow::languageMenuItems() const
{
    return m_languageMenu;
}

chrono_text::LineEndingMenu *MainWindow::lineEndingMenuItems() const
{
    return m_lineEndingMenu;
}

chrono_text::ColumnEditor *MainWindow::columnEditor() const
{
    return m_columnEditor;
}

chrono_text::TextStyler *MainWindow::textStyler() const
{
    return m_styler;
}

chrono_text::TextEditing *MainWindow::textEditing() const
{
    return m_editing;
}

chrono_text::CustomTexts *MainWindow::customTexts() const
{
    return m_customTexts;
}

chrono_text::CustomTextInserter *MainWindow::customTextInserter() const
{
    return m_textInserter;
}

chrono_text::Finder *MainWindow::finder() const
{
    return m_finder;
}

void MainWindow::setRegionalFormats(const CRegionalFormats &regionalFormats)
{
    m_regionalFormats = regionalFormats;
    m_printing->setRegionalFormats(regionalFormats);
    m_finder->setRegionalFormats(m_regionalFormats);
    m_incremental->setRegionalFormats(m_regionalFormats);
    m_statusBar->setRegionalFormats(m_regionalFormats);
    m_textInserter->setRegionalFormats(m_regionalFormats);
    m_documentCommands->setRegionalFormats(m_regionalFormats);
    m_fileView->setRegionalFormats(m_regionalFormats);
    m_keyboardCommands->setRegionalFormats(m_regionalFormats);
    m_compareSign->setRegionalFormats(m_regionalFormats);
}
void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LocaleChange && m_statusBar != nullptr) {
        // The computer's own formats have changed.
        CRegionalFormats regionalFormats = m_regionalFormats;
        regionalFormats.takeSystem();
        setRegionalFormats(regionalFormats);
    }
    // Not behind a dialog: the desktop can give a blocked window the keyboard for a moment. It is active again once the dialog closes.
    if (event->type() == QEvent::ActivationChange && isActiveWindow()) {
        QTimer::singleShot(0, m_files, [this] {
            if (CWindowBlocker::current() == nullptr)
                m_files->checkWatchedOnDisk();
        });
    }
    // Minimized into the system tray, once the desktop has done minimizing.
    if (event->type() == QEvent::WindowStateChange && isMinimized() && m_tray->minimizesToTray()) {
        QTimer::singleShot(0, m_tray, [this] {
            if (isMinimized() && isVisible())
                m_tray->hideWindow();
        });
    }
}

void MainWindow::setHasShortTitle(bool isShort)
{
    m_hasShortTitle = isShort;
    showTitle();
}

void MainWindow::keepTitle()
{
    if (m_settings != nullptr)
        writeTitle(*m_settings);
}

void MainWindow::showBackupFolder(const QString &folder)
{
    m_backupFolder = folder;
    m_instanceTabs->showUsable();  // a tab with unsaved changes can go to another instance through it
}

void MainWindow::keepMuted()
{
    if (m_settings != nullptr)
        chrono_text::sounds::writeMuted(*m_settings, chrono_text::sounds::isMuted());
}

void MainWindow::writeTitle(QSettings &settings) const
{
    settings.setValue(shortTitleKey, m_hasShortTitle);
}

bool MainWindow::hasKeptShortTitle(const QSettings &settings)
{
    return settings.value(shortTitleKey, false).toBool();
}

void MainWindow::showTitle()
{
    const chrono_text::Document *document = m_tabs->current();
    if (document == nullptr)
        return;
    // As the reference program: the full path, or only the name where the settings say so, an asterisk in front for unsaved changes, then the program's name.
    const QString name = document->isNew() || m_hasShortTitle ? document->displayName() : chrono_text::shownPath(document->path());
    setWindowTitle((document->isUnsaved() ? QStringLiteral("*") : QString()) + name + QStringLiteral(" - Chrono Text"));
}

void MainWindow::setLanguageSettings(const chrono_text::LanguageSettings &settings)
{
    m_languageSettings = settings;
    m_languageMenu->setLook(settings.hidden, settings.isCompact);
    m_files->setHiddenLanguages(settings.hidden);
    m_styler->setSqlBackslashEscapes(settings.sqlHasBackslashEscapes);
    m_styler->setOwnKeywords(settings.keywords);
}

void MainWindow::useOwnExtensions()
{
    const chrono_text::own_words::Extensions before = chrono_text::own_words::extensionsInUse();
    chrono_text::own_words::useExtensions(m_languageSettings.extensions);
    for (chrono_text::Document *document : m_tabs->documents()) {
        if (document->isNew() || document->isLanguageChosen())
            continue;
        // Only where an own extension came, went or goes to another language: else the language stays as it is.
        const QString extension = QFileInfo(document->path()).suffix().toLower();
        if (chrono_text::own_words::languageOf(before, extension) != chrono_text::own_words::languageOf(m_languageSettings.extensions, extension))
            document->setLanguage(chrono_text::languages::recognise(document->path(), document->bytes()));
    }
}

void MainWindow::takeFileSettings()
{
    const chrono_text::FileSettings &settings = m_files->settings();
    if (m_session != nullptr)
        m_session->setInterval(settings.backupSeconds);
    m_finder->setDecodeRules({settings.detectsCharacterSet, settings.opensAsciiAsUtf8});
    m_finder->setOldVersionRules(chrono_text::oldVersionRules(settings));
    m_recent->setMost(settings.recentFiles);
    if (m_recentMenu != nullptr)
        m_recentMenu->setLook(settings.recentShown, settings.recentLength);
}

bool MainWindow::askBeforeLogOut()
{
    if (m_session != nullptr)
        m_session->storeNow();  // whatever happens while the questions are open, the texts come back
    m_hasAnsweredLogOut = saveLanguages() && m_files->closeForExit();
    return m_hasAnsweredLogOut;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // After its questions the desktop tells the program to quit, which closes the windows: that doesn't ask again.
    if (watched == qApp && event->type() == QEvent::Quit && m_hasAnsweredLogOut) {
        m_isQuitting = true;
        QTimer::singleShot(0, this, [this] { m_isQuitting = false; });
    }
    // The program is told to quit: the window closes for good, never into the system tray.
    if (watched == qApp && event->type() == QEvent::Quit) {
        m_isExiting = true;
        QTimer::singleShot(0, this, [this] { m_isExiting = false; });
    }
    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::asksAtLogOut() const
{
    // A later window keeps nothing for the next start.
    return m_session == nullptr || !m_files->settings().keepsUnsaved();
}

bool MainWindow::exit()
{
    m_isExiting = true;
    const bool isClosed = CWindowBlocker::close(this);  // also from the tray while a dialog is open
    m_isExiting = false;
    return isClosed;
}

bool MainWindow::saveLanguages()
{
    using Box = CDialogBox;
    if (m_userLanguages->saveAll())
        return true;
    const Box::Button discard(Box::Discard);
    return Box::ask(tr("User Defined Language"),
                    tr("Your changes to a User Defined Language can't be written, and are lost when the program ends.\n\n%1").arg(QDir::toNativeSeparators(chrono_text::UserLanguages::folder())),
                    Box::Type::Critical, {{discard}, {Box::Cancel}}, this, Box::Cancel)
           == discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Closing the window, not Exit: into the system tray when the settings say so.
    if (!m_isExiting && m_tray->closesToTray()) {
        event->ignore();
        m_tray->hideWindow();
        return;
    }
    if (!(m_hasAnsweredLogOut && m_isQuitting) && !saveLanguages()) {
        event->ignore();
        return;
    }
    const chrono_text::FileSettings &settings = m_files->settings();
    // The tabs before the questions close them; a new tab has no place in a session.
    const QByteArray sessionAtClose = m_sessionAtClose.isEmpty() ? QByteArray() : m_sessions->bytesNow();
    // Written in any case, so that the texts come back when the computer stops while a question is open.
    const bool isStored = m_session != nullptr && m_session->storeNow();
    const bool isAnswered = m_hasAnsweredLogOut && m_isQuitting;
    m_hasAnsweredLogOut = false;
    if (isStored && settings.keepsUnsaved()) {
        // Kept for the next start, nothing is asked.
        event->accept();
    } else if (isAnswered || m_files->closeForExit()) {
        // The user has answered for every tab: what was kept of them before must not come back at the next start.
        if (m_session != nullptr && !(isStored && settings.reopensFiles && m_session->storeAnswered())) {
            m_session->keepAsPrevious();  // for Restore Previous Session
            m_session->forget();
        }
        event->accept();
    } else {
        event->ignore();
    }
    if (event->isAccepted()) {
        m_macroCommands->run(Command::StopRecording);  // the recording is there again at the next start
        for (chrono_text::DockPanel *panel : reopeningPanels())
            panel->keepOpen(m_modes->isOpen(panel), m_modes->isInFront(panel));
        m_tray->removeIcon();  // the program ends with its window
        // A session that could not be read at the start is never written over: the user may still save what was in it.
        if (!m_sessionAtClose.isEmpty() && m_sessions->hasLoaded(m_sessionAtClose))
            m_sessions->writeAtClose(m_sessionAtClose, sessionAtClose);
    }
}

QAction *MainWindow::actionFor(Command command) const
{
    const auto found = m_actions.find(command);
    return found == m_actions.end() ? nullptr : found->second;
}

void MainWindow::addToolbar()
{
    m_toolbar = new chrono_text::Toolbar(m_actions, m_settings, this);
    addToolBar(Qt::TopToolBarArea, m_toolbar);
    connect(m_toolbar, &chrono_text::Toolbar::settingsAsked, this, &MainWindow::toolbarSettingsAsked);
    // A button that opened a panel: typing goes on in the text.
    connect(m_toolbar, &chrono_text::Toolbar::used, this, [this] {
        const QWidget *now = QApplication::focusWidget();
        while (now != nullptr && qobject_cast<const chrono_text::DockPanel *>(now) == nullptr)
            now = now->parentWidget();
        if (now == nullptr || m_tabs->current() == nullptr)
            return;
        activateWindow();  // the panel can be loose
        textArea()->setFocus();
    });
}

void MainWindow::addMenuBarView()
{
    m_tabButtons = new chrono_text::TabButtons(m_tabs, actionFor(Command::New), actionFor(Command::Close));
    const auto tell = [this](const QString &message) {
        constexpr int moment = 15000;  // milliseconds
        statusBar()->showMessage(message, moment);
    };
    m_menuBarView = new chrono_text::MenuBarView(this, m_tabButtons, tell, m_settings);
}

std::vector<chrono_text::DockPanel *> MainWindow::reopeningPanels() const
{
    return {m_clipboard, m_documentList, m_characters, m_workspace, m_documentMap, m_functions};
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QMainWindow::paintEvent(event);
    // The panels come once the window with its text is on the screen: they don't slow down the start.
    if (!std::exchange(m_hasPainted, true))
        QTimer::singleShot(0, this, &MainWindow::openPanelsAgain);
}

void MainWindow::openPanelsAgain()
{
    // Those that were behind another one first, so that the one in front is in front again.
    for (const bool isInFront : {false, true}) {
        for (chrono_text::DockPanel *panel : reopeningPanels()) {
            if (panel->isHidden() && panel->wasOpen() && panel->wasInFront() == isInFront)
                panel->open(false);
        }
    }
}

void MainWindow::guardTextCommands()
{
    auto *keys = new chrono_text::TextCommandKeys([this](const QWidget *widget) {
        return widget == this || widget == menuBar() || m_tabs == widget || m_tabs->isAncestorOf(widget);
    }, this);
    for (const auto &[command, action] : m_actions) {
        if (chrono_text::changesText(command))
            keys->guard(action);
    }
    const auto guardTexts = [this, keys] {
        for (const chrono_text::CustomText &text : m_customTexts->all())
            keys->guard(m_customTexts->action(text.id));
        for (const chrono_text::Macro &macro : m_macros->all())
            keys->guard(m_macros->action(macro.id));
    };
    guardTexts();
    for (QAction *ending : m_lineEndingMenu->menu()->actions())
        keys->guard(ending);
    connect(m_customTexts, &chrono_text::CustomTexts::changed, keys, guardTexts);
    connect(m_macros, &chrono_text::Macros::changed, keys, guardTexts);
}

void MainWindow::showWorkspaceItem()
{
    actionFor(Command::WorkspaceOfFile)->setEnabled(m_tabs->current() != nullptr && !m_tabs->current()->isNew());
}

void MainWindow::run(Command command)
{
    switch (command) {
    case Command::None:
    case Command::CharacterPanel:    // the panels follow their own items
    case Command::ClipboardHistory:
    case Command::DocumentList:
    case Command::DocumentMap:
    case Command::FolderAsWorkspace:
    case Command::FunctionList:
        return;
    case Command::OpenWorkspaceFolder:
        m_workspace->chooseFolder();
        return;
    case Command::WorkspaceOfFile:
        m_workspace->addFolder(QFileInfo(m_tabs->current()->path()).absolutePath());
        return;
    case Command::Exit:
        exit();
        return;
    case Command::Undo:
        textArea()->send(SCI_UNDO);
        return;
    case Command::Redo:
        textArea()->send(SCI_REDO);
        return;
    case Command::Cut:
        if (m_editing->typing().copiesWholeLine)
            chrono_text::whole_line::cut(textArea());
        else
            textArea()->send(SCI_CUT);
        return;
    case Command::Copy:
        if (m_editing->typing().copiesWholeLine)
            chrono_text::whole_line::copy(textArea());
        else
            textArea()->send(SCI_COPY);
        return;
    case Command::Paste:
        if (!chrono_text::whole_line::paste(textArea()))
            chrono_text::column_editing::paste(textArea());
        return;
    case Command::Delete:
        chrono_text::column_editing::deleteForward(textArea());
        return;
    case Command::SelectAll:
        textArea()->send(SCI_SELECTALL);
        return;
    case Command::ZoomIn:
        textArea()->send(SCI_ZOOMIN);
        return;
    case Command::ZoomOut:
        textArea()->send(SCI_ZOOMOUT);
        return;
    case Command::RestoreDefaultZoom:
        textArea()->send(SCI_SETZOOM, chrono_text::text_scaling::standard);
        return;
    case Command::Uppercase:
        if (textArea()->send(SCI_GETREADONLY) == 0)  // it would change the selection
            textArea()->send(SCI_UPPERCASE);
        return;
    case Command::About:
        showAbout();
        return;
    case Command::BeginEndSelect:
        m_beginEndSelect->use(false);
        return;
    case Command::BeginEndSelectColumn:
        m_beginEndSelect->use(true);
        return;
    case Command::ColumnModeTip:
        chrono_text::showColumnModeTip(this);
        return;
    case Command::Preferences:
        emit preferencesAsked();
        return;
    case Command::KeyboardShortcuts:
        emit keyboardShortcutsAsked();
        return;
    case Command::EditMacros:
        emit editMacrosAsked();
        return;
    case Command::ThemeEditor:
        emit themeEditorAsked();
        return;
    case Command::DefineLanguage:
        m_languageEditor->isOpen() ? m_languageEditor->close() : m_languageEditor->open();
        return;
    case Command::OpenLanguageFolder:
        chrono_text::UserLanguageCommands::openFolder(this);
        return;
    case Command::LanguageCollection:
        chrono_text::UserLanguageCommands::openCollection();
        return;
    case Command::Import:
        emit importAsked();
        return;
    case Command::Export:
        emit exportAsked();
        return;
    case Command::Find:
        m_finder->open();
        return;
    case Command::Replace:
        m_finder->open(chrono_text::FindWindow::Tab::Replace);
        return;
    case Command::Mark:
        m_finder->open(chrono_text::FindWindow::Tab::Mark);
        return;
    case Command::FindInFiles:
        m_finder->open(chrono_text::FindWindow::Tab::Files);
        return;
    case Command::FindNext:
        m_finder->findNext();
        return;
    case Command::FindPrevious:
        m_finder->findPrevious();
        return;
    case Command::SelectAndFindNext:
        m_finder->selectAndFind(false);
        return;
    case Command::SelectAndFindPrevious:
        m_finder->selectAndFind(true);
        return;
    case Command::FindVolatileNext:
        m_finder->findVolatile(false);
        return;
    case Command::FindVolatilePrevious:
        m_finder->findVolatile(true);
        return;
    case Command::IncrementalSearch:
        m_incremental->use();
        return;
    case Command::GoTo:
        (new chrono_text::GoToWindow(textArea(), m_regionalFormats, this))->show();  // it deletes itself
        return;
    case Command::GoToMatchingBrace:
        chrono_text::brackets::goToPartner(textArea());
        return;
    case Command::SelectBetweenBraces:
        chrono_text::brackets::selectBetween(textArea());
        return;
    case Command::FindCharactersInRange:
        if (m_characterRange == nullptr)
            m_characterRange = new chrono_text::CharacterRangeWindow([this] { return textArea(); }, m_settings, this);
        m_characterRange->show();
        m_characterRange->raise();
        m_characterRange->activateWindow();
        return;
    case Command::NextChange:
        if (!chrono_text::changed_lines::goToNext(textArea()))
            chrono_text::sounds::beep();
        return;
    case Command::PreviousChange:
        if (!chrono_text::changed_lines::goToPrevious(textArea()))
            chrono_text::sounds::beep();
        return;
    case Command::ToggleBookmark:
        chrono_text::bookmarks::toggle(textArea());
        return;
    case Command::NextBookmark:
        chrono_text::bookmarks::goToNext(textArea());
        return;
    case Command::PreviousBookmark:
        chrono_text::bookmarks::goToPrevious(textArea());
        return;
    case Command::ClearBookmarks:
        chrono_text::bookmarks::clear(textArea());
        return;
    case Command::CutBookmarkedLines:
        chrono_text::bookmarks::cutLines(textArea());
        return;
    case Command::CopyBookmarkedLines:
        chrono_text::bookmarks::copyLines(textArea());
        return;
    case Command::ReplaceBookmarkedLines:
        chrono_text::bookmarks::replaceLines(textArea());
        return;
    case Command::RemoveBookmarkedLines:
        chrono_text::bookmarks::removeLines(textArea());
        return;
    case Command::RemoveOtherLines:
        chrono_text::bookmarks::removeOtherLines(textArea());
        return;
    case Command::InverseBookmarks:
        chrono_text::bookmarks::invert(textArea());
        return;
    case Command::ClearChanges:
        clearChangeHistory();
        return;
    case Command::SearchResultsWindow:
        m_results->switchFocus();
        return;
    case Command::NextResult:
        m_results->goToNext(false);
        return;
    case Command::PreviousResult:
        m_results->goToNext(true);
        return;
    case Command::CustomText:
        m_textInserter->showList();
        return;
    case Command::ColumnEditor:
        if (m_columnEditor == nullptr)
            m_columnEditor = new chrono_text::ColumnEditor(m_settings, [this] { return textArea(); }, this);
        m_columnEditor->show();
        m_columnEditor->raise();
        m_columnEditor->activateWindow();
        return;
    case Command::Lowercase:
        if (textArea()->send(SCI_GETREADONLY) == 0)
            textArea()->send(SCI_LOWERCASE);
        return;
    case Command::New:
        m_files->newFile();
        return;
    case Command::Open:
        m_files->open();
        return;
    case Command::Save:
        m_files->save(m_tabs->current());
        return;
    case Command::SaveAs:
        m_files->saveAs(m_tabs->current());
        return;
    case Command::SaveCopyAs:
        m_files->saveCopyAs(m_tabs->current());
        return;
    case Command::SaveAll:
        m_files->saveAll();
        return;
    case Command::Close:
        m_files->close(m_tabs->current());
        return;
    case Command::CloseAll:
        m_files->closeAll();
        return;
    case Command::CloseAllButActive:
        m_files->closeAllButActive();
        return;
    case Command::CloseAllButPinned:
        m_files->closeAllButPinned();
        return;
    case Command::CloseAllToLeft:
        m_files->closeAllToLeft();
        return;
    case Command::CloseAllToRight:
        m_files->closeAllToRight();
        return;
    case Command::CloseAllUnchanged:
        m_files->closeAllUnchanged();
        return;
    case Command::ReloadFromDisk:
        m_files->reloadFromDisk(m_tabs->current());
        return;
    default:
        if (m_macroCommands->run(command) || m_marks->run(command) || m_tabCommands->run(command) || m_areaCommands->run(command) || m_compare->run(command) || m_instanceTabs->run(command) || m_modes->run(command) || m_fileView->run(command) || m_disk->run(command) || m_sessions->run(command) || m_printing->run(command) || m_view->run(command) || m_completion->run(command) || m_documentCommands->run(command))
            return;
        if (const std::optional<std::ptrdiff_t> line = chrono_text::runEditCommand(textArea(), command)) {
            constexpr int moment = 8000;  // milliseconds
            statusBar()->showMessage(tr("Line %1 has no number. Nothing was sorted.").arg(m_regionalFormats.number(static_cast<double>(*line), 0)), moment);
        }
        return;
    }
}

void MainWindow::clearChangeHistory()
{
    const bool hasUndo = textArea()->send(SCI_CANUNDO) != 0 || textArea()->send(SCI_CANREDO) != 0;
    if (!hasUndo && !chrono_text::changed_lines::hasAny(textArea()))
        return;
    chrono_text::Question question;
    question.kind = chrono_text::Question::Kind::Warning;
    question.title = tr("Clear Change History");
    question.text = tr("The marks of changed lines go, and Undo can't go back any more. The text stays as it is.");
    question.answers = {chrono_text::Answer::Clear, chrono_text::Answer::Cancel};
    question.defaultAnswer = chrono_text::Answer::Cancel;
    if (m_files->askQuestion(question) == chrono_text::Answer::Clear)
        m_tabs->current()->clearChangeHistory();
}

CAboutBox *MainWindow::showAbout()
{
    if (m_about == nullptr) {
        // The shared About window (cpp-application-requirements.md, chapter 16): the program's scaling, the repository's
        // link and Check for Update.
        CAboutBox::setScaling([](int pixelsAtFullSize) { return chrono_text::scaledSize(pixelsAtFullSize); });
        CAboutBox::Program program;
        program.displayName = QStringLiteral("Chrono Text");
        program.version = QStringLiteral(CHRONO_TEXT_VERSION);
        constexpr int firstReleaseYear = 2026;
        program.firstReleaseYear = firstReleaseYear;
        program.icon = windowIcon();
        program.licenseFile = licenseFilePath();
        program.repositoryUrl = QStringLiteral("https://github.com/rob-vandenberg/chrono-text");
        m_about = new CAboutBox(program, this);
        if (m_updateSteps != nullptr)
            m_updateSteps->serve(m_about);
        m_about->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_about, &QObject::destroyed, this, [this] { m_about = nullptr; });
        chrono_text::whenScaled(m_about, [about = m_about] { about->rescale(); });
        if (m_settings != nullptr)
            m_about->keepPlace(*m_settings, QStringLiteral("about/place"));
        m_about->show();
    }
    m_about->raise();
    m_about->activateWindow();
    return m_about;
}

void MainWindow::tellWaiting(const CKeyPairs &pairs)
{
    connect(&pairs, &CKeyPairs::waiting, this, [this](const QKeySequence &first) {
        statusBar()->showMessage(tr("%1 was pressed. Waiting for the second key...").arg(CKeyQuestion::text(first)));
    });
    connect(&pairs, &CKeyPairs::ended, statusBar(), &QStatusBar::clearMessage);
    connect(&pairs, &CKeyPairs::unknown, this, [this](const QKeySequence &keys) {
        constexpr int moment = 5000;  // milliseconds
        statusBar()->showMessage(tr("%1 is no shortcut").arg(CKeyQuestion::text(keys)), moment);
    });
}

chrono_text::KeyboardCommands &MainWindow::keyboardCommands() const
{
    return *m_keyboardCommands;
}
