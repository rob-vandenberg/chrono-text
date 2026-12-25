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
#include "import_export/imported_file.h"
#include "import_export/import_and_export.h"
#include "import_export/color_choices.h"
#include "import_export/import_choices.h"
#include "import_export/imported_file.h"
#include "import_export/shortcuts_file.h"
#include "macros/edit_macros_window.h"
#include "main_window.h"
#include "search/finder.h"
#include "search/incremental_search.h"
#include "search/search_options.h"
#include "settings/installed_fonts.h"
#include "settings/appearance.h"
#include "settings_pages/appearance_section.h"
#include "settings_pages/editing_section.h"
#include "settings_pages/files_section.h"
#include "settings_pages/kept_part.h"
#include "settings_pages/languages_page.h"
#include "settings_pages/printing_page.h"
#include "settings_pages/search_page.h"
#include "settings_pages/custom_colors_part.h"
#include "settings_pages/theme_choice_page.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "settings_pages/themes_part.h"
#include "settings_pages/window_section.h"
#include "chrono/program_restart/c_program_restart.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/c_preferences_window.h"
#include "chrono/sections_window/pages/c_regional_formats_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "files_on_disk/shown_path.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "theme_editor/existing_theme_dialog.h"
#include "theme_editor/theme_editor_window.h"

#include <QApplication>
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
// preferences.cpp 1.3.186

// --- Version history ----------------------------------------------------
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
    connect(&m_appearance, &Appearance::customNotKept, this, [this](const QString &file) {
        CDialogBox message(tr("Import Settings"),
                           tr("The imported UI colors can't be written. They are still shown, but not saved.\n\n%1").arg(shownPath(file)),
                           CDialogBox::Type::Critical, CDialogBox::Ok, m_window);
        message.setTextFormat(Qt::PlainText);
        message.ask();
    });
    connect(&m_mainWindow, &MainWindow::preferencesAsked, this, &Preferences::open);
    connect(&m_mainWindow, &MainWindow::keyboardShortcutsAsked, this, &Preferences::openShortcuts);
    connect(&m_mainWindow, &MainWindow::editMacrosAsked, this, &Preferences::openMacros);
    connect(&m_mainWindow, &MainWindow::toolbarSettingsAsked, this, &Preferences::openToolbarSettings);
    connect(&m_mainWindow, &MainWindow::searchEngineAsked, this, &Preferences::openSearchEngine);
    connect(&m_mainWindow, &MainWindow::themeEditorAsked, this, &Preferences::openThemeEditor);
    m_mainWindow.installEventFilter(this);

    // One that is made for the moment is never shown, and gone at the end.
    const auto settingsWindow = [this](const std::function<void(CSettingsWindow &)> &action) {
        if (m_window != nullptr) {
            action(*m_window);
            return;
        }
        const std::unique_ptr<CSettingsWindow> made(makeWindow().first);
        action(*made);
    };
    const auto shortcuts = [this](const std::function<void(CSettingsWindow &)> &action) {
        if (m_shortcuts != nullptr) {
            action(*m_shortcuts);
            return;
        }
        const std::unique_ptr<CShortcutsWindow> made(makeShortcuts());
        action(*made);
    };
    m_importAndExport = std::make_unique<ImportAndExport>(m_settings, m_mainWindow.keyboardCommands(), *m_mainWindow.textStyler(),
                                                         ImportAndExport::Windows{settingsWindow, shortcuts, [this] { return settleAll(); },
                                                                                  [this](const ImportedColors &colors) { showImported(colors); }});
    connect(&m_mainWindow, &MainWindow::importAsked, this, [this] { m_importAndExport->importFiles(&m_mainWindow); });
    connect(&m_mainWindow, &MainWindow::exportAsked, this, [this] { m_importAndExport->exportFiles(&m_mainWindow); });
}

Preferences::~Preferences() = default;

void Preferences::openThemeEditor()
{
    InstalledFonts::instance().readAgain();
    if (m_themeEditor == nullptr) {
        if (!settleImported(m_themeParts, tr("You imported settings that are not saved yet. Save them before the Theme Editor opens?")))
            return;
        TextStyler &styler = *m_mainWindow.textStyler();
        m_themeEditor = new ThemeEditorWindow(styler, m_settings, &m_mainWindow);
        m_themeEditor->setAttribute(Qt::WA_DeleteOnClose);
        giveUiColors(*m_themeEditor);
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

bool Preferences::settleAll()
{
    for (CSettingsWindow *window : {m_window.data(), static_cast<CSettingsWindow *>(m_shortcuts.data())}) {
        if (window != nullptr && !window->settleChanges())
            return false;
    }
    return (m_macros == nullptr || m_macros->settleChanges()) && closeThemeEditor();
}

bool Preferences::settleImported(const std::vector<const CSettingsPart *> &parts, const QString &question)
{
    const auto isWaiting = [this, &parts] {
        return m_window != nullptr && std::any_of(parts.begin(), parts.end(), [](const CSettingsPart *part) { return part->hasChanges(); });
    };
    if (!isWaiting())
        return true;
    const CDialogBox::Button save(tr("Save"));
    if (CDialogBox::ask(tr("Imported settings"), question, CDialogBox::Type::Confirmation, {save, CDialogBox::Cancel}, m_window, CDialogBox::Cancel) != save)
        return false;
    m_window->apply();
    return !isWaiting();
}

ThemeEditorWindow *Preferences::themeEditor() const
{
    return m_themeEditor;
}

std::vector<const CSettingsPart *> Preferences::addParts(CSettingsWindow &window)
{
    // The themes come first: the choice of a theme needs them.
    auto *themes = new ThemesPart(*m_mainWindow.textStyler(), [this](const QStringList &files) {
        CDialogBox message(tr("Import Settings"),
                           tr("These theme files can't be written. The themes are still shown, but not saved.\n\n%1").arg(shownPath(files.join(QLatin1Char('\n')))),
                           CDialogBox::Type::Critical, CDialogBox::Ok, m_window);
        message.setTextFormat(Qt::PlainText);
        message.ask();
    });
    auto *allStyles = new KeptPart<AllStyles>(m_settings, {.kept = all_styles::kept, .keep = all_styles::keep,
        .show = [styler = m_mainWindow.textStyler()](const AllStyles &styles) { styler->setAllStyles(styles); }, .shown = {}});
    window.addPart(themes);
    window.addPart(allStyles);
    window.addPart(new KeptPart<ColumnChoices>(m_settings, {.kept = keptColumnChoices, .keep = keepColumnChoices, .show = {}, .shown = {}}));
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
    window.setMayImport([this] { return closeThemeEditor(); });
    auto *customColors = new CustomColorsPart(m_appearance);
    window.addPart(customColors);
    m_customColors[&window] = customColors;
    connect(&window, &QObject::destroyed, this, [this, gone = &window] { m_customColors.remove(gone); });
    const auto choices = std::make_shared<ColorChoices>();
    window.setImportDialogSetup([choices](QFileDialog &dialog) {
        addColorChoices(dialog, *choices);
        // Themes of VS Code can have this ending too.
        dialog.setNameFilters(dialog.nameFilters().replaceInStrings(QStringLiteral("(*.json)"), QStringLiteral("(*.json *.jsonc)")));
    });
    window.setFileReader([this, choices, &window, customColors](const QString &path) { return readFile(path, *choices, window, *customColors); });
    return {themes, allStyles, customColors};
}

CImportedSettings Preferences::readFile(const QString &path, ColorChoices choices, CSettingsWindow &window, CustomColorsPart &customColors) const
{
    const KeyboardCommands &commands = m_mainWindow.keyboardCommands();
    const ImportedFile found = findParts(path, commands);
    const ImportedPart *theme = found.part(ImportedPart::Kind::Theme);
    if (theme == nullptr || !theme->colors)
        return readForPreferences(path, commands, m_mainWindow.textStyler()->themeNames(), &window);
    CImportedSettings nothing;
    nothing.isCancelled = true;
    QString file = theme->theme;
    if (choices.editorColors && vs_code_editor_colors::areIn(*theme->colors)) {
        file = ExistingThemeDialog::fileFor(text_themes::shownName(file), m_mainWindow.textStyler()->themeNames(), &window);
        if (file.isEmpty())
            return nothing;
    }
    ImportedColors colors;
    colors.add(*theme->colors, file, choices);
    if (!colors.isEmpty())
        return withColors(colors, window, customColors);
    return nothing;  // both tick boxes are off
}

CImportedSettings Preferences::withColors(const ImportedColors &colors, const CSettingsWindow &window, CustomColorsPart &customColors)
{
    CImportedSettings settings = window.inUse();
    colors.addTo(settings.values);
    customColors.offer(colors.uiColors);
    return settings;
}

void Preferences::showImported(const ImportedColors &colors)
{
    if (!open())
        return;
    const QStringList notes = m_window->use(withColors(colors, *m_window, *m_customColors.value(m_window)));
    // Where the choice stands that the import made.
    for (int section = 0; section < m_window->sectionCount(); ++section) {
        if (colors.uiColors ? qobject_cast<CGeneralSection *>(m_window->section(section)) != nullptr : qobject_cast<ThemeChoicePage *>(m_window->section(section)) != nullptr)
            m_window->setCurrentSection(section);
    }
    if (!notes.isEmpty()) {
        CDialogBox message(tr("Import Settings"), notes.join(QStringLiteral("\n\n")), CDialogBox::Type::Information, CDialogBox::Ok, m_window);
        message.setTextFormat(Qt::PlainText);
        message.ask();
    }
}

void Preferences::giveUiColors(ThemeEditorWindow &editor)
{
    editor.setImportedUiColors({
        .mayShow = [this] { return m_window == nullptr || CWindowBlocker::close(m_window); },
        .show = [this](const chrono::ColourTable &colors) {
            if (!m_appearance.isCustomNew())
                m_beforeImport = m_appearance.theme();
            m_appearance.showCustom(colors);
        },
        .areNew = [this] { return m_appearance.isCustomNew(); },
        .keep = [this] {
            m_appearance.save();
            return !m_appearance.isCustomNew();
        },
        .putBack = [this] {
            m_appearance.putBackCustom();
            m_appearance.setTheme(m_beforeImport);
        },
    });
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
    const auto choices = std::make_shared<ImportChoices>();
    auto *window = new CShortcutsWindow(QStringLiteral("Chrono Text"), &m_settings, commands,
                                {[&commands] { return shortcuts_file::parts(commands); },
                                 [this, &commands, choices](const QString &path) { return readForShortcuts(path, commands, *choices, m_shortcuts); }},
                                settingsSize, settingsSize, &m_mainWindow);
    window->setImportDialogSetup([choices](QFileDialog &dialog) { addImportChoices(dialog, *choices); });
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

std::pair<CSettingsWindow *, std::vector<const CSettingsPart *>> Preferences::makeWindow()
{
    auto *window = new CPreferencesWindow(QStringLiteral("Chrono Text"), &m_settings, settingsSize, settingsSize, &m_mainWindow);
    const std::vector<const CSettingsPart *> themeParts = addParts(*window);
    auto *general = new CGeneralSection(*this);
    window->addSection(general);
    addAppearancePages(*window, *m_mainWindow.textStyler(), *m_mainWindow.textHighlights(), m_settings);
    addEditingPages(*window, *m_mainWindow.textEditing(), *m_mainWindow.autoCompletion(), m_settings);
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
    return {window, themeParts};
}

bool Preferences::open()
{
    // It shows the choices that an import in the Theme Editor changes.
    if (m_themeEditor != nullptr && m_themeEditor->hasImported() && !closeThemeEditor())
        return false;
    InstalledFonts::instance().readAgain();
    if (m_window == nullptr) {
        std::tie(m_window, m_themeParts) = makeWindow();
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

CGeneralProgram::CustomTheme Preferences::customTheme() const
{
    return m_appearance.hasCustom() ? CustomTheme::There : CustomTheme::Empty;
}

bool Preferences::isCustomThemeNew() const
{
    return m_appearance.isCustomNew();
}

void Preferences::putBackCustomTheme()
{
    m_appearance.putBackCustom();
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
    // The settings of a computer with an imported theme, on one without.
    const Theme theme = kept.theme == chrono_text::Theme::Custom && !m_appearance.hasCustom() ? Theme::System : themeOf(kept.theme);
    return {kept.language, theme, kept.scale,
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
    m_importAndExport->exportBeforeDeleting(parent->window());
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
