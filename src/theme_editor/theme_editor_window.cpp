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

#include "theme_editor/theme_editor_window.h"
#include "chrono/dialog/c_save_file_dialog.h"
#include "chrono/dialog/c_window_blocker.h"

#include "documents/languages.h"
#include "chrono/dialog/c_dialog_box.h"
#include "documents/text_styler.h"
#include "editor_themes/theme_export.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "editor_themes/vs_code_export.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_parts.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_buttons.h"
#include "chrono/sections_window/c_window_look.h"
#include "files_on_disk/shown_path.h"
#include "theme_editor/existing_theme_dialog.h"
#include "theme_editor/theme_name_dialog.h"
#include "theme_editor/theme_page.h"
#include "view/kept_window_places.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QToolButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// theme_editor_window.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.174: On Windows it opens at 854 x 800
// v1.2.173: It opens at 854 x 790
// v1.2.161: It opens at 840 x 790
// v1.2.160: Files with clear names and places
// v1.2.159: ThemeEditorWindow, before this c_theme_editor.cpp
// v1.2.156: The shared CDialogBox
// v1.2.155: Themes are JSON files; exports a theme for this program or for others; it starts at 840 x 830; a new theme with every box off, or a copy
// v1.0.133: Uses the Chrono C++ library
// v0.3.132: It starts at 840 x 790 and goes no smaller than 760 x 600
// v0.2.72: The list of search results
// v0.1.68: The list of More... is gone
// v0.1.64: The languages have their names of the Language menu; a new theme says what it is a copy of
// v0.1.63: OK, Apply and Cancel, as in the Settings window
// v0.1.62: The theme at the top right, with New, Rename and Delete; the search finds the names of parts
// v0.1.61: The user's own themes: Save as New Theme, Import, Export and Delete Theme
// v0.1.60: Initial release

namespace chrono_text {

namespace {

#ifdef Q_OS_WIN
constexpr QSize firstSize(854, 808);  // its fonts are higher
#else
constexpr QSize firstSize(854, 794);
#endif
constexpr QSize smallestSize(760, 600);
constexpr int shownItems = 20;  // before the list needs a scroll bar
constexpr int widestThemeList = 320;
constexpr int smallButton = 28;
constexpr int smallIcon = 16;
constexpr int underNote = 8;
const QString folderKey = QStringLiteral("theme-editor/last-used-folder");

QString themeFiles()
{
    return ThemeEditorWindow::tr("Themes (*.json *.jsonc *.xml)") + QStringLiteral(";;") + ThemeEditorWindow::tr("All files (*)");
}

ThemeFileDialogs standardDialogs()
{
    ThemeFileDialogs dialogs;
    dialogs.chooseImports = [](QWidget *parent, const QString &folder, ColorChoices &choices) {
        QFileDialog dialog(parent, ThemeEditorWindow::tr("Import Themes"), folder, themeFiles());
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setFileMode(QFileDialog::ExistingFiles);
        addColorChoices(dialog, choices);
        kept_window_places::keep(&dialog, QStringLiteral("import-themes"));
        return CWindowBlocker::ask(&dialog) == QDialog::Accepted ? dialog.selectedFiles() : QStringList();
    };
    dialogs.chooseExport = [](QWidget *parent, const QString &proposed) {
        const QString ours = ThemeEditorWindow::tr("Chrono Text theme (*.json)");
        const QString forOthers = ThemeEditorWindow::tr("Theme for other programs (*.xml)");
        CSaveFileDialog dialog(parent, ThemeEditorWindow::tr("Export Theme"));
        const QString forVsCode = ThemeEditorWindow::tr("VS Code theme (*.json)");
        dialog.setNameFilters({ours, forOthers, forVsCode});
        const auto suffixOf = [forOthers](const QString &filter) { return filter == forOthers ? QStringLiteral("xml") : QStringLiteral("json"); };
        dialog.setDefaultSuffix(suffixOf(ours));
        // The name in the field goes along with the kind.
        QObject::connect(&dialog, &QFileDialog::filterSelected, &dialog, [&dialog, suffixOf](const QString &filter) {
            dialog.setDefaultSuffix(suffixOf(filter));
            const QString file = dialog.selectedFiles().value(0);
            const QString other = suffixOf(filter) == QLatin1String("json") ? QStringLiteral(".xml") : QStringLiteral(".json");
            if (file.endsWith(other, Qt::CaseInsensitive))
                dialog.selectFile(file.chopped(other.size()) + QLatin1Char('.') + suffixOf(filter));
        });
        dialog.selectFile(proposed);
        kept_window_places::keep(&dialog, QStringLiteral("export-theme"));
        if (CWindowBlocker::ask(&dialog) != QDialog::Accepted)
            return ThemeExport();
        // The end of the name goes before the kind that is chosen.
        using Kind = ThemeExport::Kind;
        ThemeExport chosen(dialog.selectedFiles().value(0));
        if (chosen.kind == Kind::ForOthers)
            return chosen;
        if (dialog.selectedNameFilter() == forVsCode)
            chosen.kind = Kind::VsCode;
        else if (dialog.selectedNameFilter() == forOthers && !chosen.path.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
            chosen.kind = Kind::ForOthers;
        return chosen;
    };
    return dialogs;
}

} // namespace

ThemeEditorWindow::ThemeEditorWindow(TextStyler &styler, QSettings &settings, QWidget *parent)
    : CSectionsWindow(&settings, QStringLiteral("theme-editor/place"), firstSize, smallestSize, parent)
    , m_settings(settings)
    , m_edited(styler, settings, nullptr)
    , m_dialogs(standardDialogs())
    , m_label(new QLabel)
    , m_themes(new QComboBox)
    , m_newThemeNote(new QLabel)
    , m_new(new QToolButton)
    , m_rename(new QToolButton)
    , m_delete(new QToolButton)
    , m_restoreDefaults(new QPushButton)
    , m_buttons(new CSettingsButtons)
    , m_import(new QPushButton)
    , m_export(new QPushButton)
{
    enableSearch([this](int section, const QString &words) {
        // Also by the name in the theme file, which people know from elsewhere.
        return m_fileNames.value(m_languages[section]).contains(words, Qt::CaseInsensitive) || ThemePage::find(m_edited, m_languages[section], words).has_value();
    });
    abovePage()->addWidget(m_label);
    abovePage()->addWidget(m_themes);
    for (QToolButton *button : {m_new, m_rename, m_delete}) {
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);  // as high as the row
        setScaledFixedWidth(button, smallButton);
        setScaledIconSize(button, smallIcon);
        button->setFocusPolicy(Qt::StrongFocus);
        abovePage()->addWidget(button);
    }
    abovePage()->addStretch(1);
    pageColumn()->insertWidget(0, m_newThemeNote);
    setScaledMargins(m_newThemeNote, QMargins(0, 0, 0, underNote));
    m_newThemeNote->setWordWrap(true);
    m_newThemeNote->hide();
    m_label->setBuddy(m_themes);
    m_themes->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_themes->setMaxVisibleItems(shownItems);
    setScaledMaximumWidth(m_themes, widestThemeList);
    // Enter never presses a button here.
    for (QPushButton *button : {m_restoreDefaults, m_import, m_export})
        button->setAutoDefault(false);
    pageButtons()->addWidget(m_restoreDefaults);
    rightButtons()->addWidget(m_buttons);
    for (QPushButton *button : {m_import, m_export}) {  // together as wide as the sidebar
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        listButtons()->addWidget(button, 1);
    }
    addLanguages();
    showTexts();
    showIcons();
    showButtons();
    showPage();
    connect(this, &CSectionsWindow::currentSectionChanged, this, [this] {
        showPage();
        showFoundPart();
    });
    connect(searchField(), &QLineEdit::textChanged, this, &ThemeEditorWindow::showFoundPart);  // after the search itself
    connect(&m_edited, &EditedTheme::changed, this, [this] {
        if (m_themes->currentData().toString() != m_edited.name())
            showThemes();
        showPage();
        showButtons();
        queueSearch();  // another theme has other parts
    });
    connect(&styler, &TextStyler::themeInUseChanged, this, &ThemeEditorWindow::showThemes);
    connect(&styler, &TextStyler::themesChanged, this, &ThemeEditorWindow::showThemes);
    connect(m_themes, &QComboBox::activated, this, &ThemeEditorWindow::openTheme);
    connect(m_restoreDefaults, &QPushButton::clicked, this, &ThemeEditorWindow::restoreDefaults);
    connect(okButton(), &QPushButton::clicked, this, [this] {
        if (!hasChanges() || save())
            close();
    });
    connect(applyButton(), &QPushButton::clicked, this, &ThemeEditorWindow::save);
    connect(m_new, &QToolButton::clicked, this, &ThemeEditorWindow::makeNewTheme);
    connect(m_rename, &QToolButton::clicked, this, &ThemeEditorWindow::renameTheme);
    connect(m_delete, &QToolButton::clicked, this, &ThemeEditorWindow::deleteTheme);
    connect(m_import, &QPushButton::clicked, this, &ThemeEditorWindow::importThemes);
    connect(m_export, &QPushButton::clicked, this, &ThemeEditorWindow::exportTheme);
    connect(cancelButton(), &QPushButton::clicked, this, &QWidget::close);
}

QPushButton *ThemeEditorWindow::okButton() const
{
    return m_buttons->okButton();
}

QPushButton *ThemeEditorWindow::applyButton() const
{
    return m_buttons->applyButton();
}

QPushButton *ThemeEditorWindow::cancelButton() const
{
    return m_buttons->cancelButton();
}

void ThemeEditorWindow::addLanguages()
{
    // A page is built when it is opened for the first time.
    const auto add = [this](const QString &shown, const QString &name) {
        auto *page = new QWidget;
        auto *inside = new QVBoxLayout(page);
        inside->setContentsMargins(0, 0, 0, 0);
        m_languages.append(name);
        addSection(shown, page);
    };
    add(QString(), QString());
    std::vector<std::pair<QString, QString>> all;
    for (const theme_parts::Language &language : theme_parts::languages()) {
        // Some themes name languages that the program doesn't show here.
        if (language.parts.empty() || !QFile::exists(QStringLiteral(":/data/samples/%1.txt").arg(language.name)))
            continue;
        all.emplace_back(languages::shownName(language.name), language.name);
        m_fileNames[language.name] = language.description;
    }
    std::sort(all.begin(), all.end(), [](const auto &one, const auto &other) { return one.first.compare(other.first, Qt::CaseInsensitive) < 0; });
    for (const auto &[shown, name] : all)
        add(shown, name);
}

void ThemeEditorWindow::showLanguage(const QString &name)
{
    setCurrentSection(std::max(0, static_cast<int>(m_languages.indexOf(name))));
}

ThemePage *ThemeEditorWindow::currentPage()
{
    const int section = currentSection();
    if (section < 0)
        return nullptr;
    QWidget *place = page(section);
    if (auto *built = place->findChild<ThemePage *>(); built != nullptr)
        return built;
    auto *built = new ThemePage(m_edited, m_languages[section]);
    place->layout()->addWidget(built);
    return built;
}

void ThemeEditorWindow::showPage()
{
    ThemePage *current = currentPage();
    if (current == nullptr)
        return;
    current->showTheme();
}

void ThemeEditorWindow::openTheme(int index)
{
    const QString name = m_themes->itemData(index).toString();
    if (name == m_edited.name())
        return;
    if (settleChanges())
        m_edited.open(name);
    showThemes();
}

bool ThemeEditorWindow::save()
{
    const QStringList failed = m_edited.save();
    if (failed.isEmpty()) {
        const bool isKept = !hasImportedUiColors() || m_uiColors.keep();  // tells it itself when it can't
        showButtons();
        return isKept;
    }
    tell(tr("Theme Editor"), tr("The theme file can't be written. Your changes are still in the window.\n\n%1").arg(shownPath(failed.join(QLatin1Char('\n')))));
    return false;
}

void ThemeEditorWindow::tell(const QString &title, const QString &text)
{
    CDialogBox::ask(title, text, CDialogBox::Type::Critical, CDialogBox::Ok, this);
}

void ThemeEditorWindow::showFoundPart()
{
    ThemePage *current = searched().isEmpty() ? nullptr : currentPage();
    // A language that was found by its own name keeps its part.
    if (current == nullptr || hasNameWith(currentSection(), searched()))
        return;
    if (const std::optional<ThemePart> part = ThemePage::find(m_edited, m_languages[currentSection()], searched()))
        current->choose(*part);
}

void ThemeEditorWindow::renameTheme()
{
    const QString before = m_edited.name();
    ThemeNameDialog ask(tr("Rename Theme"), tr("Rename"), text_themes::shownName(before), this, before);
    if (ask.exec() != QDialog::Accepted)
        return;
    const QString file = theme_folder::fileOf(ask.name());
    const bool isNew = m_newTheme == before;
    const bool isRenamed = m_edited.rename(file);
    if (isNew)
        m_newTheme = m_edited.name();
    if (!isRenamed)
        tell(tr("Rename Theme"), tr("The theme file can't be renamed.\n\n%1").arg(shownPath(text_themes::ownFile(before))));
    showThemes();
}

void ThemeEditorWindow::makeNewTheme()
{
    // Imported themes that aren't saved yet are themes of their own: a copy of one doesn't take their place.
    if (m_edited.hasImported() && !settleChanges())
        return;
    ThemeNameDialog ask(tr("New Theme"), tr("Create"), theme_folder::freeName(text_themes::shownName(m_edited.name())), this);
    ask.askForStart(text_themes::shownName(m_edited.name()), m_edited.layers().isDark);
    if (ask.exec() != QDialog::Accepted)
        return;
    const QString file = theme_folder::fileOf(ask.name());
    // A copy takes the changes that are not saved along; else they are asked about, as before another theme from the list.
    if (!ask.isCopy() && !settleChanges())
        return;
    if (ask.isCopy() ? m_edited.saveAs(file) : m_edited.makeNew(file, ask.isDark()))
        showNewTheme(file);
    else if (!ask.isCopy())  // no change is left in the window
        tell(tr("New Theme"), tr("The theme file can't be written.\n\n%1").arg(shownPath(text_themes::ownFile(file))));
    else
        tell(tr("New Theme"), tr("The theme file can't be written. Your changes are still in the window.\n\n%1").arg(shownPath(text_themes::ownFile(file))));
}

void ThemeEditorWindow::showNewTheme(const QString &name)
{
    m_newTheme = name;
    showThemes();
}

void ThemeEditorWindow::deleteTheme()
{
    // Other imported themes that aren't saved yet don't go along with this one. Discard takes this one back too when it was imported.
    const QString chosen = m_edited.name();
    if (m_edited.hasOtherImported() && (!settleChanges() || m_edited.name() != chosen))
        return;
    const QString name = text_themes::shownName(m_edited.name());
    const ModeThemes &modes = m_edited.styler().modeThemes();
    QString text = tr("Delete the theme \"%1\"? This can't be undone.").arg(name);
    if (modes.light == m_edited.name())
        text += QStringLiteral("\n\n") + tr("It is the theme in light mode. That becomes \"%1\" again.").arg(text_themes::shownName(text_themes::lightDefault));
    if (modes.dark == m_edited.name())
        text += QStringLiteral("\n\n") + tr("It is the theme in dark mode. That becomes \"%1\" again.").arg(text_themes::shownName(text_themes::darkDefault));
    if (modes.highContrastLight == m_edited.name())
        text += QStringLiteral("\n\n") + tr("It is the theme in high-contrast light. That becomes \"%1\" again.").arg(text_themes::shownName(text_themes::highContrastLightDefault));
    if (modes.highContrastDark == m_edited.name())
        text += QStringLiteral("\n\n") + tr("It is the theme in high-contrast dark. That becomes \"%1\" again.").arg(text_themes::shownName(text_themes::highContrastDarkDefault));
    const CDialogBox::Button remove(tr("Delete Theme"));
    if (CDialogBox::ask(tr("Delete theme"), text, CDialogBox::Type::Confirmation, {{remove}, {CDialogBox::Cancel}}, this, CDialogBox::Cancel) != remove)
        return;
    const QString file = text_themes::ownFile(m_edited.name());
    if (!m_edited.remove())
        tell(tr("Delete theme"), tr("The theme file can't be deleted.\n\n%1").arg(shownPath(file)));
}

QString ThemeEditorWindow::lastFolder() const
{
    const QString folder = m_settings.value(folderKey).toString();
    return folder.isEmpty() || !QFileInfo(folder).isDir() ? QDir::homePath() : folder;
}

QString ThemeEditorWindow::importedName(const QString &name, const QStringList &names)
{
    const theme_folder::NameProblem problem = theme_folder::problemOf(name);
    if (problem == theme_folder::NameProblem::None || problem == theme_folder::NameProblem::Taken)
        return ExistingThemeDialog::fileFor(name, names, this);
    ThemeNameDialog ask(tr("Import Themes"), tr("Import"), name, this);
    return ask.exec() == QDialog::Accepted ? theme_folder::fileOf(ask.name()) : QString();
}

void ThemeEditorWindow::importThemes()
{
    ColorChoices choices;
    const QStringList paths = m_dialogs.chooseImports(this, lastFolder(), choices);
    if (paths.isEmpty())
        return;
    m_settings.setValue(folderKey, QFileInfo(paths.first()).absolutePath());
    const bool isOne = paths.size() == 1;
    QStringList refused;
    QString edited;  // what is edited afterwards
    bool hasNew = false;
    ImportedColors colors;
    QStringList names = m_edited.styler().themeNames();  // also those that this import adds
    for (const QString &path : paths) {
        if (const std::optional<VsCodeTheme> theme = vsCodeThemeIn(path)) {
            const bool hasEditorColors = choices.editorColors && vs_code_editor_colors::areIn(*theme);
            const QString name = hasEditorColors ? importedName(QFileInfo(path).completeBaseName(), names) : QString();
            if (!hasEditorColors || !name.isEmpty()) {
                colors.add(*theme, name, choices);
                names += name;
            }
            continue;
        }
        const theme_folder::ThemeFile file = theme_folder::read(path);
        if (file.problem != theme_folder::FileProblem::None) {
            const QString reason = file.problem == theme_folder::FileProblem::Unreadable ? tr("can't be read")
                                   : file.problem == theme_folder::FileProblem::TooLarge ? tr("is too large for a theme")
                                                                                         : tr("is no theme");
            refused += QStringLiteral("%1: %2").arg(shownPath(path), reason);
            continue;
        }
        const QString name = importedName(QFileInfo(path).completeBaseName(), names);
        // One file becomes the theme that is edited; of more, only one that replaces it touches its changes.
        if (name.isEmpty() || ((isOne || name == m_edited.name()) && !settleChanges()))
            continue;
        const std::optional<LayeredTheme> theme = theme_files::from(file.text, name);
        if (!theme || !theme_files::save(name, *theme)) {
            refused += QStringLiteral("%1: %2").arg(shownPath(text_themes::ownFile(name)), tr("can't be written"));
            continue;
        }
        hasNew = true;
        names += name;
        if (isOne || name == m_edited.name())
            edited = name;
    }
    if (!edited.isEmpty())
        m_edited.openAgain(edited);
    else if (hasNew)
        m_edited.styler().readThemesAgain();
    if (isOne && hasNew)
        showNewTheme(edited);
    if (!refused.isEmpty())
        tell(tr("Import Themes"), tr("Not imported:\n\n%1").arg(refused.join(QLatin1Char('\n'))));
    showImported(colors);
}

void ThemeEditorWindow::showImported(const ImportedColors &colors)
{
    // It chooses other themes than Preferences shows, so that window closes, after its question about unsaved changes.
    if (colors.isEmpty() || !settleChanges() || (m_uiColors.mayShow && !m_uiColors.mayShow()))
        return;
    for (const auto &[name, theme] : colors.editorThemes)
        m_edited.showImported(name, theme);
    if (colors.uiColors && m_uiColors.show)
        m_uiColors.show(*colors.uiColors);
    showButtons();
}

void ThemeEditorWindow::exportTheme()
{
    const ThemeExport chosen = m_dialogs.chooseExport(this, lastFolder() + QLatin1Char('/') + theme_folder::fileOf(text_themes::shownName(m_edited.name())));
    if (chosen.path.isEmpty())
        return;
    m_settings.setValue(folderKey, QFileInfo(chosen.path).absolutePath());
    const LayeredTheme &theme = m_edited.layers();
    if (!theme_folder::write(chosen.path, chosen.kind == ThemeExport::Kind::ForOthers ? theme_export::text(theme) : chosen.kind == ThemeExport::Kind::VsCode ? vs_code_export::text(theme) : theme_json::write(theme)))
        tell(tr("Export Theme"), tr("The theme file can't be written.\n\n%1").arg(shownPath(chosen.path)));
}

bool ThemeEditorWindow::settleChanges()
{
    if (!hasChanges())
        return true;
    const CDialogBox::Button discard(tr("Discard"));
    const CDialogBox::Button keep(tr("Save"));
    const CDialogBox::Button clicked =
        CDialogBox::ask(tr("Unsaved changes"), m_edited.hasChanges() ? tr("Save the changes you made to the theme \"%1\"?").arg(text_themes::shownName(m_edited.name())) : tr("Save the UI colors you imported?"),
                        CDialogBox::Type::Confirmation, {{discard}, {keep, CDialogBox::Cancel}}, this, CDialogBox::Cancel);
    if (clicked == keep)
        return save();
    if (clicked != discard)
        return false;
    revert();
    return true;
}

void ThemeEditorWindow::revert()
{
    m_edited.revert();
    if (hasImportedUiColors())
        m_uiColors.putBack();
    showButtons();
}

void ThemeEditorWindow::restoreDefaults()
{
    const CDialogBox::Button restore(tr("Restore Defaults"));
    if (CDialogBox::ask(tr("Restore defaults"),
                        tr("Restore the theme \"%1\"? All your changes to it go: its colors, fonts, own keywords and extensions.")
                            .arg(text_themes::shownName(m_edited.name())),
                        CDialogBox::Type::Generic, {{restore}, {CDialogBox::Cancel}}, this, CDialogBox::Cancel) == restore)
        m_edited.restore();
}

void ThemeEditorWindow::closeWithoutAsking()
{
    m_asksOnClose = false;
    revert();
    close();
}

void ThemeEditorWindow::closeEvent(QCloseEvent *event)
{
    if (m_asksOnClose && !settleChanges()) {
        event->ignore();
        return;
    }
    m_edited.close();
    event->accept();
}

void ThemeEditorWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        close();  // a click on Cancel
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return;
    default:
        CSectionsWindow::keyPressEvent(event);
    }
}

void ThemeEditorWindow::changeEvent(QEvent *event)
{
    CSectionsWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
    else if (event->type() == QEvent::PaletteChange)
        showIcons();
}

void ThemeEditorWindow::showTexts()
{
    setWindowTitle(tr("Chrono Text - Theme Editor"));
    m_label->setText(tr("Theme:"));
    m_restoreDefaults->setText(tr("Restore Defaults"));
    m_import->setText(tr("Import..."));
    m_export->setText(tr("Export..."));
    m_newThemeNote->setText(tr("To use this theme, choose it in Preferences > Text area > Theme."));
    setSectionName(0, tr("All languages"));
    for (int section = 1; section < static_cast<int>(m_languages.size()); ++section)
        setSectionName(section, languages::shownName(m_languages[section]));
    showThemes();
    showButtons();
}

void ThemeEditorWindow::showThemes()
{
    const QSignalBlocker quiet(m_themes);
    m_themes->clear();
    for (const QString &name : m_edited.styler().themeNames()) {
        const QString shown = text_themes::shownName(name);
        m_themes->addItem(name == m_edited.styler().themeInUse() ? tr("%1 (in use now)").arg(shown) : shown, name);
    }
    m_themes->setCurrentIndex(m_themes->findData(m_edited.name()));
    const ModeThemes &modes = m_edited.styler().modeThemes();
    if (m_newTheme != m_edited.name() || m_newTheme == modes.light || m_newTheme == modes.dark || m_newTheme == modes.highContrastLight
        || m_newTheme == modes.highContrastDark)
        m_newTheme.clear();
    m_newThemeNote->setVisible(!m_newTheme.isEmpty());
}

void ThemeEditorWindow::showButtons()
{
    applyButton()->setEnabled(hasChanges());
    m_restoreDefaults->setEnabled(m_edited.canBeRestored());
    const bool isShipped = ThemeChanges::hasDefault(m_edited.name());
    m_new->setEnabled(!m_edited.isDamaged());
    m_rename->setEnabled(!isShipped);
    m_delete->setEnabled(!isShipped);
    const auto hint = [](QToolButton *button, const QString &name, const QString &text) {
        button->setAccessibleName(name);
        button->setToolTip(text);
    };
    hint(m_new, tr("New theme"), m_edited.isDamaged() ? tr("A damaged theme can't be copied") : tr("New theme"));
    hint(m_rename, tr("Rename the theme"), isShipped ? tr("This theme came with Chrono Text and can't be renamed") : tr("Rename the theme"));
    hint(m_delete, tr("Delete the theme"), isShipped ? tr("This theme came with Chrono Text and can't be deleted") : tr("Delete the theme"));
    m_export->setEnabled(!m_edited.isDamaged());
}

void ThemeEditorWindow::showIcons()
{
    m_new->setIcon(CWindowLook::icon(QStringLiteral("add")));
    m_rename->setIcon(CWindowLook::icon(QStringLiteral("rename")));
    m_delete->setIcon(CWindowLook::icon(QStringLiteral("remove")));
}

} // namespace chrono_text
