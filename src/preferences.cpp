// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "preferences.h"
#include "chrono/dialog/c_window_blocker.h"

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/updates/c_updater.h"
#include "editor_themes/all_styles.h"
#include "documents/column_editor.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "keyboard_commands.h"
#include "chrono/import_export/c_import_export.h"
#include "import_export/chrono_text_parts.h"
#include "import_export/shortcuts_file.h"
#include "macros/edit_macros_window.h"
#include "main_window.h"
#include "language_editor/language_editor_windows.h"
#include "user_languages/user_language_commands.h"
#include "search/finder.h"
#include "search/incremental_search.h"
#include "search/search_options.h"
#include "settings/installed_fonts.h"
#include "settings/appearance.h"
#include "settings_pages/appearance_section.h"
#include "settings_pages/editing_section.h"
#include "settings_pages/files_section.h"
#include "compare/compare_commands.h"
#include "settings_pages/compare_page.h"
#include "settings_pages/kept_part.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/printing_page.h"
#include "settings_pages/search_page.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "settings_pages/window_section.h"
#include "chrono/program_restart/c_program_restart.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/c_preferences_window.h"
#include "chrono/sections_window/pages/c_regional_formats_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "theme_editor/theme_editor_window.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>

#include <algorithm>
#include <tuple>
#include <utility>

// --- Version ------------------------------------------------------------
// preferences.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: The languages of the user share the changes of the Theme Editor
// v2.0.193: Three files with shortcuts for Import... in Keyboard Shortcuts
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Two kinds of high contrast, and Custom with the UI colors of an imported VS Code theme
// v1.2.174: Paths are shown as Windows writes them
// v1.2.167: The long date of Regional Formats
// v1.2.162: Comment: the window is called Preferences
// v1.2.160: Files with clear names and places
// v1.2.159: The window Settings is a CPreferencesWindow; the names of the classes say what they are
// v1.2.156: The shared CDialogBox
// v1.0.139: Localization is called Regional Formats
// v1.0.135: Check for updates in General: the updater, and how often in Export and Import
// v1.0.133: Uses the Chrono C++ library
// v0.3.132: Keyboard Shortcuts also starts at 760 x 600 and goes no smaller
// v0.3.131: The Settings window starts at 760 x 600 and goes no smaller
// v0.2.117: Localization stands between Search and Languages
// v0.2.114: The windows with lists of fonts look for new ones when they open
// v0.2.109: Edit Macros is a window like the others
// v0.2.108: Opens Edit Macros, after it closed Keyboard Shortcuts
// v0.2.106: Delete All Settings names the macros
// v0.2.105: The choices of an import of shortcuts
// v0.2.104: The ready-made shortcuts of another editor
// v0.2.103: Shortcuts of two keys in a row
// v0.2.98: Localization has only what the program uses
// v0.2.97: Import and Export of the menu File; each window has files of its own
// v0.2.96: Keyboard Shortcuts is a window of its own
// v0.2.91: Printing works
// v0.2.87: Toolbar Settings opens the page
// v0.2.79: Auto-Completion works
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.73: Find in Files
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.69: The tick boxes of Incremental Search
// v0.1.66: Export and Import of the settings
// v0.1.64: Delete All Settings names the own keywords and extensions
// v0.1.60: Opens the Theme Editor
// v0.1.58: A factory reset deletes the changes to the themes too
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.53: Preferences... brings back a minimized Settings window
// v0.1.52: The warning of the factory reset names the custom texts
// v0.1.45: The section Search
// v0.1.43: The section Editing; the Localization settings count in the program
// v0.0.40: Appearance in sub-sections
// v0.0.37: The keys of the UI scaling work in the Settings window
// v0.0.36: Keyboard shortcuts in sub-sections; the keys of the Settings window
// v0.0.33: The Localization section
// v0.0.32: The Appearance section; the text of the factory reset warning
// v0.0.31: The Keyboard shortcuts section
// v0.0.30: The languages come from Appearance
// v0.0.29: Initial release

namespace chrono_text {

namespace {

// The choices without the texts and what goes with one search only.
SearchOptions choicesOf(SearchOptions options)
{
    const SearchOptions none;
    options.text = none.text;
    options.replacement = none.replacement;
    options.filters = none.filters;
    options.folder = none.folder;
    options.isInSelection = none.isInSelection;
    options.mayGoBackWithExpression = none.mayGoBackWithExpression;
    return options;
}

constexpr QSize settingsSize(760, 600);  // the first and the smallest of the Preferences window and of Keyboard Shortcuts

// Opens the window, or brings the open one to the front.
void bringForward(QWidget *window)
{
    window->setWindowState(window->windowState() & ~Qt::WindowMinimized);
    window->show();
    window->raise();
    window->activateWindow();
}

} // namespace

Preferences::Preferences(MainWindow &mainWindow, Appearance &appearance, QSettings &settings)
    : QObject(&mainWindow)
    , m_mainWindow(mainWindow)
    , m_appearance(appearance)
    , m_settings(settings)
{
    connect(&m_mainWindow, &MainWindow::preferencesAsked, this, &Preferences::open);
    connect(&m_mainWindow, &MainWindow::keyboardShortcutsAsked, this, &Preferences::openShortcuts);
    connect(&m_mainWindow, &MainWindow::editMacrosAsked, this, &Preferences::openMacros);
    connect(&m_mainWindow, &MainWindow::toolbarSettingsAsked, this, &Preferences::openToolbarSettings);
    connect(&m_mainWindow, &MainWindow::searchEngineAsked, this, &Preferences::openSearchEngine);
    connect(&m_mainWindow, &MainWindow::themeEditorAsked, this, &Preferences::openThemeEditor);
    // Styler and the Theme Editor show the same.
    m_mainWindow.userLanguages()->themes().setOpenChanges([this] { return m_themeEditor == nullptr ? nullptr : &m_themeEditor->edited().changes(); });
    connect(m_mainWindow.languageEditor(), &LanguageEditorWindows::importAsked, this, [this](QWidget *parent) { m_importExport->importFiles(parent, chrono::FilePart::UserLanguages); });
    m_mainWindow.installEventFilter(this);
    makeImportExport();
    connect(&m_mainWindow, &MainWindow::importAsked, this, [this] { m_importExport->importFiles(&m_mainWindow); });
    connect(&m_mainWindow, &MainWindow::exportAsked, this, [this] { m_importExport->exportFile(&m_mainWindow); });
}

void Preferences::makeImportExport()
{
    const CWindowParts::Window preferences{.open = [this] { return m_window.data(); }, .make = [this] { return makeWindow().first; }};
    const CWindowParts::Window shortcuts{.open = [this] { return m_shortcuts.data(); }, .make = [this] { return makeShortcuts(); }};
    const ChronoTextParts::Windows windows{.themeEditor = [this] { return m_themeEditor.data(); },
                                           .closeThemeEditor = [this] { return closeThemeEditor(); },
                                           .closePreferences = [this] { return m_window == nullptr || CWindowBlocker::close(m_window); },
                                           .settleMacros = [this] { return m_macros == nullptr || m_macros->settleChanges(); }};
    m_importExport = std::make_unique<CImportExport>(
        std::make_unique<ChronoTextParts>(m_settings, *this, preferences, shortcuts, m_mainWindow.keyboardCommands(), *m_mainWindow.textStyler(), *m_mainWindow.userLanguages(), windows), &m_settings);
    // CMakeLists.txt puts them there, and the packages have them there.
    m_importExport->setShortcutFilesFolder(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("keyboard-shortcuts")));
}

Preferences::~Preferences() = default;

void Preferences::openThemeEditor()
{
    InstalledFonts::instance().readAgain();
    if (m_themeEditor == nullptr) {
        if (!settleImported())
            return;
        TextStyler &styler = *m_mainWindow.textStyler();
        m_themeEditor = new ThemeEditorWindow(styler, m_settings, &m_mainWindow);
        m_themeEditor->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_themeEditor, &ThemeEditorWindow::importAsked, this, [this] { m_importExport->importFiles(m_themeEditor, chrono::FilePart::EditorThemes); });
        m_themeEditor->showLanguage(styler.currentLanguage());
        // The keys to the search field and the sections, as in the Preferences window.
        KeyboardCommands &commands = m_mainWindow.keyboardCommands();
        const auto takeKeys = [editor = m_themeEditor.data(), &commands] { editor->setKeys(commands.settingsWindowKeys()); };
        connect(&commands, &KeyboardCommands::keysChanged, m_themeEditor, takeKeys);
        takeKeys();
        m_mainWindow.tellWaiting(*m_themeEditor->keyPairs());
    }
    bringForward(m_themeEditor);
}

bool Preferences::closeThemeEditor()
{
    return m_themeEditor == nullptr || CWindowBlocker::close(m_themeEditor);
}

bool Preferences::settleImported()
{
    const auto isWaiting = [this] { return m_window != nullptr && m_themePart->hasChanges(); };
    if (!isWaiting())
        return true;
    const CDialogBox::Button save(tr("Save"));
    if (CDialogBox::ask(tr("Imported settings"), tr("You imported settings that are not saved yet. Save them before the Theme Editor opens?"), CDialogBox::Type::Confirmation, {save, CDialogBox::Cancel}, m_window, CDialogBox::Cancel) != save)
        return false;
    m_window->apply();
    return !isWaiting();
}

ThemeEditorWindow *Preferences::themeEditor() const
{
    return m_themeEditor;
}

const CSettingsPart *Preferences::addParts(CSettingsWindow &window)
{
    auto *allStyles = new KeptPart<AllStyles>(m_settings, {.kept = all_styles::kept, .keep = all_styles::keep,
        .show = [styler = m_mainWindow.textStyler()](const AllStyles &styles) { styler->setAllStyles(styles); }, .shown = {}});
    window.addPart(allStyles);
    window.addPart(new KeptPart<ColumnChoices>(m_settings, {.kept = keptColumnChoices, .keep = keepColumnChoices, .show = {}, .shown = {}}));
    window.addPart(new KeptPart<CompareMenuTicks>(m_settings, {.kept = keptCompareTicks, .keep = keepCompareTicks,
        .show = [compare = m_mainWindow.compareCommands()](const CompareMenuTicks &ticks) { compare->setTicks(ticks); },
        .shown = [compare = m_mainWindow.compareCommands()] { return compare->ticks(); }}));
    // The choices in the Find window, without the texts: those are the last search.
    using FindChoices = std::pair<SearchOptions, WindowTransparency>;
    window.addPart(new KeptPart<FindChoices>(m_settings, {
        .kept = [](const QSettings *settings) { return FindChoices(choicesOf(keptSearchOptions(settings)), keptTransparency(settings)); },
        .keep = [](QSettings &settings, const FindChoices &choices) {
            keepSearchChoices(settings, choices.first);
            keepTransparency(settings, choices.second);
        },
        .show = [finder = m_mainWindow.finder()](const FindChoices &choices) { finder->showChoices(choices.first, choices.second); },
        .shown = [finder = m_mainWindow.finder()] { return FindChoices(choicesOf(finder->options()), finder->transparency()); },
    }));
    window.addPart(new KeptPart<IncrementalOptions>(m_settings, {
        .kept = keptIncrementalOptions, .keep = keepIncrementalOptions,
        .show = [bar = m_mainWindow.incrementalSearch()->bar()](const IncrementalOptions &options) {
            const QSignalBlocker quiet(bar);  // its changes are kept at once, these are not
            bar->setOptions(options);
        },
        .shown = [bar = m_mainWindow.incrementalSearch()->bar()] { return bar->options(); },
    }));
    return allStyles;
}

void Preferences::giveKeys(CSectionsWindow &window, const std::function<void(int)> &stepScale)
{
    const auto scaleKey = [&window, &stepScale](int direction) {
        auto *shortcut = new QShortcut(&window);
        connect(shortcut, &QShortcut::activated, &window, [stepScale, direction] { stepScale(direction); });
        return shortcut;
    };
    KeyboardCommands &commands = m_mainWindow.keyboardCommands();
    const auto takeKeys = [&window, &commands, larger = scaleKey(1), smaller = scaleKey(-1), standard = scaleKey(0)] {
        const KeyboardCommands::ScaleKeys scaling = commands.settingsWindowScaleKeys();
        QList<CKeyPairs::Pair> pairs;
        const auto give = [&pairs](QShortcut *shortcut, QList<QKeySequence> keys) {
            for (const QKeySequence &each : std::as_const(keys)) {
                if (CKeyPairs::isPair(each))
                    pairs.append({each, [shortcut] { emit shortcut->activated(); }});
            }
            keys.removeIf([](const QKeySequence &each) { return CKeyPairs::isPair(each); });
            shortcut->setKeys(keys);
        };
        give(larger, scaling.larger);
        give(smaller, scaling.smaller);
        give(standard, scaling.standard);
        window.setKeys(commands.settingsWindowKeys(), pairs);
    };
    connect(&commands, &KeyboardCommands::keysChanged, &window, takeKeys);
    takeKeys();
    m_mainWindow.tellWaiting(*window.keyPairs());
}

CShortcutsWindow *Preferences::makeShortcuts()
{
    KeyboardCommands &commands = m_mainWindow.keyboardCommands();
    auto *window = new CShortcutsWindow(QStringLiteral("Chrono Text"), &m_settings, commands,
                                        {[&commands] { return shortcuts_file::parts(commands); },
                                         [&commands](const QJsonObject &part) { return shortcuts_file::values(shortcuts_file::read(part), commands); }},
                                        settingsSize, settingsSize, &m_mainWindow);
    window->setImportExport(m_importExport.get());
    return window;
}

void Preferences::openShortcuts()
{
    if (m_shortcuts == nullptr) {
        // Both change the keys of the macros. It asks about its own changes first.
        if (m_macros != nullptr && !CWindowBlocker::close(m_macros))
            return;
        KeyboardCommands &commands = m_mainWindow.keyboardCommands();
        m_shortcuts = makeShortcuts();
        m_shortcuts->setAttribute(Qt::WA_DeleteOnClose);
        // It has no setting for the scaling, so a key there counts for good, as in the main window.
        giveKeys(*m_shortcuts, [&commands](int direction) { commands.stepScale(direction); });
    }
    bringForward(m_shortcuts);
}

void Preferences::openMacros()
{
    // Both change the keys of the macros. It asks about its own changes first.
    if (m_shortcuts != nullptr && !CWindowBlocker::close(m_shortcuts))
        return;
    if (m_macros == nullptr) {
        KeyboardCommands &commands = m_mainWindow.keyboardCommands();
        m_macros = new EditMacrosWindow(commands, &m_settings, &m_mainWindow);
        m_macros->setAttribute(Qt::WA_DeleteOnClose);
        giveKeys(*m_macros, [&commands](int direction) { commands.stepScale(direction); });
    }
    bringForward(m_macros);
}

EditMacrosWindow *Preferences::macrosWindow() const
{
    return m_macros;
}

CShortcutsWindow *Preferences::shortcutsWindow() const
{
    return m_shortcuts;
}

std::pair<CSettingsWindow *, const CSettingsPart *> Preferences::makeWindow()
{
    auto *window = new CPreferencesWindow(QStringLiteral("Chrono Text"), &m_settings, settingsSize, settingsSize, &m_mainWindow);
    window->setImportExport(m_importExport.get());
    const CSettingsPart *themePart = addParts(*window);
    auto *general = new CGeneralSection(*this);
    window->addSection(general);
    addAppearancePages(*window, *m_mainWindow.textStyler(), *m_mainWindow.textHighlights(), m_settings);
    addEditingPages(*window, *m_mainWindow.textEditing(), *m_mainWindow.autoCompletion(), m_settings);
    window->addSection(new ComparePage(*m_mainWindow.compareCommands(), m_settings));
    addWindowPages(*window, m_mainWindow, m_settings);
    addFilesPages(*window, m_mainWindow, m_settings);
    window->addSection(new SearchPage(*m_mainWindow.finder(), m_settings));
    // Numbers are used everywhere, dates and times in Edit > Insert, the custom texts and printing; the program has no use for the rest.
    using Group = CRegionalFormats::Group;
    window->addSection(new CRegionalFormatsSection(
        {.groups = {Group::Date, Group::Time, Group::Numbers}, .hasCurrency = false, .hasLongDate = true}, m_settings,
        [this](const CRegionalFormats &regionalFormats) { m_mainWindow.setRegionalFormats(regionalFormats); }));
    window->addSection(new LanguagesPage(m_mainWindow, m_settings));
    window->addSection(new PrintingPage(*m_mainWindow.printCommands(), m_settings));
    giveKeys(*window, [general](int direction) { general->stepScale(direction); });
    return {window, themePart};
}

bool Preferences::open()
{
    // It shows the choices that an import in the Theme Editor changes.
    if (m_themeEditor != nullptr && m_themeEditor->hasImported() && !closeThemeEditor())
        return false;
    InstalledFonts::instance().readAgain();
    if (m_window == nullptr) {
        std::tie(m_window, m_themePart) = makeWindow();
        m_window->setAttribute(Qt::WA_DeleteOnClose);
    }
    bringForward(m_window);
    return true;
}

void Preferences::openToolbarSettings()
{
    if (!open())
        return;
    m_window->searchField()->clear();
    for (int section = 0; section < m_window->sectionCount(); ++section) {
        if (qobject_cast<ToolbarAndMenusPage *>(m_window->section(section)) != nullptr)
            m_window->setCurrentSection(section);
    }
}

void Preferences::openSearchEngine()
{
    if (!open())
        return;
    m_window->searchField()->clear();  // a search there can have hidden the page
    for (int section = 0; section < m_window->sectionCount(); ++section) {
        if (auto *page = qobject_cast<SearchPage *>(m_window->section(section))) {
            m_window->setCurrentSection(section);
            // Once the page has its place.
            QMetaObject::invokeMethod(page, &SearchPage::goToSearchEngine, Qt::QueuedConnection);
        }
    }
}

CSettingsWindow *Preferences::window() const
{
    return m_window;
}

QList<CGeneralProgram::Language> Preferences::languages() const
{
    QList<Language> carried;
    for (const Appearance::Language &language : Appearance::languages())
        carried.append({language.code, language.name});
    return carried;
}

QString Preferences::language() const
{
    return m_appearance.language();
}

QString Preferences::defaultLanguage() const
{
    return Appearance::defaultLanguage(QLocale::system().name());
}

void Preferences::setLanguage(const QString &code)
{
    m_appearance.setLanguage(code);
}

CGeneralProgram::Theme Preferences::theme() const
{
    return themeOf(m_appearance.theme());
}

CGeneralProgram::Theme Preferences::themeOf(chrono_text::Theme theme)
{
    switch (theme) {
    case chrono_text::Theme::Light:
        return Theme::Light;
    case chrono_text::Theme::Dark:
        return Theme::Dark;
    case chrono_text::Theme::HighContrastLight:
        return Theme::HighContrastLight;
    case chrono_text::Theme::HighContrastDark:
        return Theme::HighContrastDark;
    case chrono_text::Theme::Custom:
        return Theme::Custom;
    case chrono_text::Theme::System:
        break;
    }
    return Theme::System;
}

void Preferences::setTheme(Theme theme)
{
    switch (theme) {
    case Theme::Light:
        m_appearance.setTheme(chrono_text::Theme::Light);
        break;
    case Theme::Dark:
        m_appearance.setTheme(chrono_text::Theme::Dark);
        break;
    case Theme::System:
        m_appearance.setTheme(chrono_text::Theme::System);
        break;
    case Theme::HighContrastLight:
        m_appearance.setTheme(chrono_text::Theme::HighContrastLight);
        break;
    case Theme::HighContrastDark:
        m_appearance.setTheme(chrono_text::Theme::HighContrastDark);
        break;
    case Theme::Custom:
        m_appearance.setTheme(chrono_text::Theme::Custom);
        break;
    }
}

CCustomUiTheme &Preferences::customTheme()
{
    return m_appearance.custom();
}

int Preferences::scale() const
{
    return m_appearance.scale();
}

void Preferences::setScale(int percent)
{
    m_appearance.setScale(percent);
}

void Preferences::save()
{
    m_appearance.save();
}

void Preferences::write(QSettings &settings) const
{
    m_appearance.write(settings);
    if (const CUpdater *update = updater(); update != nullptr)
        settings.setValue(QStringLiteral("update/how_often_to_check"), CUpdateCheck::nameOf(update->howOften()));
}

CGeneralProgram::Values Preferences::read(const QSettings &settings) const
{
    const Appearance::Values kept = Appearance::kept(settings);
    const CUpdater *update = updater();
    const CUpdateCheck::HowOften now = update != nullptr ? update->howOften() : CUpdateCheck::HowOften::Daily;
    return {kept.language, themeOf(kept.theme), kept.scale,
            CUpdateCheck::howOftenFromName(settings.value(QStringLiteral("update/how_often_to_check")).toString(), now)};
}

CUpdater *Preferences::updater() const
{
    return m_mainWindow.updater();
}

QString Preferences::factoryResetText() const
{
    return tr("Every setting will be deleted, your keyboard shortcuts, custom texts, macros, own keywords and extensions, and your changes to the themes that come with the program included. "
              "Your files, unsaved texts and your own themes are kept. "
              "A factory reset cannot be undone.");
}

void Preferences::factoryReset()
{
    if (m_shortcuts != nullptr && m_shortcuts->hasChanges() && !CWindowBlocker::close(m_shortcuts))
        return;
    if (m_macros != nullptr && !m_macros->settleChanges())
        return;
    // The changes to a shipped theme go anyway; a theme of the user's own stays, so its changes are asked about.
    if (m_themeEditor != nullptr && !ThemeChanges::hasDefault(m_themeEditor->edited().name()) && !m_themeEditor->settleChanges())
        return;
    // The main window closes first, and keeps its tabs and unsaved changes as at every Exit. When it stays open
    // (they could not be kept), nothing is reset.
    m_resetting = true;
    const bool closed = CWindowBlocker::close(&m_mainWindow);
    m_resetting = false;
    if (!closed)
        return;
    if (m_window != nullptr)
        m_window->closeWithoutAsking();
    if (m_shortcuts != nullptr)
        m_shortcuts->closeWithoutAsking();
    if (m_macros != nullptr)
        m_macros->closeWithoutAsking();
    if (m_themeEditor != nullptr)
        m_themeEditor->closeWithoutAsking();
    CProgramRestart::ask(QStringList(m_settings.fileName()) + text_themes::changedShipped());
    QApplication::quit();
}

bool Preferences::exportFirst(QWidget *parent)
{
    m_importExport->exportFile(parent->window());
    return true;
}

bool Preferences::eventFilter(QObject *watched, QEvent *event)
{
    // Leaving the program with unsaved changes in the Preferences window, Keyboard Shortcuts, the Theme Editor or Edit Macros asks about them first,
    // as closing it does.
    if (watched == &m_mainWindow && event->type() == QEvent::Close && !m_resetting) {
        for (QWidget *window : {static_cast<QWidget *>(m_window.data()), static_cast<QWidget *>(m_shortcuts.data()), static_cast<QWidget *>(m_themeEditor.data()),
                                static_cast<QWidget *>(m_macros.data())}) {
            if (window != nullptr && !CWindowBlocker::close(window)) {
                event->ignore();
                return true;
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
