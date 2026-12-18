// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsWindow, the Settings window of every Chrono program.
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

#include "shared/sections_window/c_settings_window.h"

#include "shared/sections_window/c_settings_buttons.h"
#include "shared/sections_window/c_settings_file.h"
#include "shared/sections_window/c_window_look.h"

#include "c_message_box.h"
#include "shared/sections_window/c_settings_section.h"

#include <QBoxLayout>
#include <QCloseEvent>
#include <QDate>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_settings_window.cpp 0.3.131

// --- Version history ----------------------------------------------------
// v0.3.131: The Settings window can have a smallest height of its own
// v0.2.109: Restore Defaults for all pages at once
// v0.2.105: Import opens the window for a file at once; a program can add something to that window
// v0.2.104: Import can have a menu, with ready-made settings
// v0.2.97: Other windows can have files of their own; unsaved changes can be settled without closing the window
// v0.2.96: A window with other settings can be made of it
// v0.1.67: A message after an export names what it left out
// v0.1.66: Import and Export
// v0.1.63: The three buttons are those of CSettingsButtons
// v0.1.58: The window stays open when a section could not save; Restore Defaults follows the page
// v0.1.43: Restore Defaults is grey on a page without a setting that can be changed
// v0.0.37: The smallest height is without the search field
// v0.0.36: The keys to the search field and the sections are handed in; a section can change its name
// v0.0.34: The search field
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

namespace {

constexpr int smallestContentWidth = 760;
constexpr int edge = 12;
constexpr int aboveButtons = 24;
const QString folderKey = QStringLiteral("settings-window/last-used-folder");

const QString extension = QStringLiteral(".json");

QString withAllFiles(const QString &filter)
{
    return filter + QStringLiteral(";;") + CSettingsWindow::tr("All files (*)");
}

} // namespace

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, QSize firstSize, QSize smallestSize, QWidget *parent)
    : CSettingsWindow(programName, settings, QStringLiteral("settings-window/place"), firstSize, smallestSize, Files::ImportAndExport, parent)
{
}

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, const QString &placeKey, QSize firstSize, Files files, QWidget *parent)
    : CSettingsWindow(programName, settings, placeKey, firstSize, QSize(smallestContentWidth, 0), files, parent)
{
}

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, const QString &placeKey, QSize firstSize, QSize smallestSize,
                                 Files files, QWidget *parent)
    : CSectionsWindow(settings, placeKey, firstSize, smallestSize.expandedTo(QSize(smallestContentWidth, 0)), parent)
    , m_programName(programName)
    , m_settings(settings)
    , m_import(new QPushButton)
    , m_export(new QPushButton)
    , m_restoreDefaults(new QPushButton)
    , m_buttons(new CSettingsButtons)
{
    m_dialogs.chooseImport = [this](QWidget *owner, const QString &folder) {
        const FileTexts texts = fileTexts();
        QFileDialog dialog(owner, texts.importTitle, folder, withAllFiles(texts.importFilter));
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setFileMode(QFileDialog::ExistingFile);
        if (m_setUpImport)
            m_setUpImport(dialog);
        return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    };
    m_dialogs.chooseExport = [this](QWidget *owner, const QString &proposed) {
        const FileTexts texts = fileTexts();
        QFileDialog dialog(owner, texts.exportTitle, QString(), withAllFiles(texts.exportFilter));
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix(extension.mid(1));
        dialog.selectFile(proposed);
        return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    };
    m_reader = [this](const QString &path) { return readOwnFile(path); };
    // Enter never presses a button here; Restore Defaults is never the default.
    m_restoreDefaults->setAutoDefault(false);
    m_restoreDefaults->setDefault(false);
    m_restoreDefaults->setObjectName(QStringLiteral("restoreDefaults"));
    pageButtons()->addWidget(m_restoreDefaults);
    rightButtons()->addWidget(m_buttons);
    for (QPushButton *button : {m_import, m_export}) {  // together as wide as the sections
        button->setAutoDefault(false);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        listButtons()->addWidget(button, 1);
        button->setVisible(files == Files::ImportAndExport);
    }
    connect(m_import, &QPushButton::clicked, this, &CSettingsWindow::importSettings);
    connect(m_export, &QPushButton::clicked, this, &CSettingsWindow::exportSettings);
    connect(m_restoreDefaults, &QPushButton::clicked, this, &CSettingsWindow::restoreDefaults);
    connect(okButton(), &QPushButton::clicked, this, [this] {
        if (saved())
            close();
    });
    connect(applyButton(), &QPushButton::clicked, this, &CSettingsWindow::apply);
    connect(cancelButton(), &QPushButton::clicked, this, &QWidget::close);
    enableSearch();
    setKeys({});
    // Nothing to restore while a search finds nothing.
    connect(this, &CSectionsWindow::currentSectionChanged, this, &CSettingsWindow::showRestoreDefaults);
    showTexts();
    showApply();
}

int CSettingsWindow::addSection(CSettingsSection *section, int parentSection)
{
    m_sections.push_back(section);
    connect(section, &CSettingsSection::changed, this, [this] {
        showApply();
        showRestoreDefaults();
    });
    connect(section, &CSettingsSection::exportAsked, this, &CSettingsWindow::exportSettings);
    const int index = CSectionsWindow::addSection(section->title(), section, parentSection);
    connect(section, &CSettingsSection::titleChanged, this, [this, section, index] { setSectionName(index, section->title()); });
    return index;
}

CSettingsSection *CSettingsWindow::section(int index) const
{
    return index >= 0 && index < static_cast<int>(m_sections.size()) ? m_sections[static_cast<std::size_t>(index)] : nullptr;
}

bool CSettingsWindow::hasChanges() const
{
    const std::vector<CSettingsPart *> parts = all();
    return std::any_of(parts.begin(), parts.end(), [](const CSettingsPart *part) { return part->hasChanges(); });
}

void CSettingsWindow::addPart(CSettingsPart *part)
{
    m_parts.emplace_back(part);
}

std::vector<CSettingsPart *> CSettingsWindow::all() const
{
    std::vector<CSettingsPart *> parts;
    for (const std::unique_ptr<CSettingsPart> &part : m_parts)
        parts.push_back(part.get());
    parts.insert(parts.end(), m_sections.begin(), m_sections.end());
    return parts;
}

QPushButton *CSettingsWindow::restoreDefaultsButton() const
{
    return m_restoreDefaults;
}

QPushButton *CSettingsWindow::okButton() const
{
    return m_buttons->okButton();
}

QPushButton *CSettingsWindow::applyButton() const
{
    return m_buttons->applyButton();
}

QPushButton *CSettingsWindow::cancelButton() const
{
    return m_buttons->cancelButton();
}

void CSettingsWindow::apply()
{
    for (CSettingsPart *part : all())
        part->save();
    showApply();
}

bool CSettingsWindow::saved()
{
    apply();
    return !hasChanges();
}

void CSettingsWindow::restoreDefaults()
{
    CSettingsSection *current = restorer();
    if (current == nullptr)
        return;
    const QString ownTitle = current->restoreDefaultsTitle();
    const QString ownText = current->restoreDefaultsText();
    CMessageBox ask(CMessageBox::NoIcon, ownTitle.isEmpty() ? tr("Restore defaults") : ownTitle, ownText.isEmpty() ? tr("Restore the default values on this page?") : ownText,
                    CMessageBox::NoButton, this);
    QPushButton *restore = ask.addButton(tr("Restore Defaults"), CMessageBox::ResetRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() != restore)
        return;
    current->restoreDefaults();
    showApply();
    showRestoreDefaults();
}

void CSettingsWindow::setRestorer(CSettingsSection *section)
{
    m_restorer = section;
    showRestoreDefaults();
}

CSettingsSection *CSettingsWindow::restorer() const
{
    return m_restorer != nullptr ? m_restorer : section(currentSection());
}

QString CSettingsWindow::lastFolder(const QSettings *settings)
{
    const QString kept = settings == nullptr ? QString() : settings->value(folderKey).toString();
    return !kept.isEmpty() && QFileInfo(kept).isDir() ? kept : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

void CSettingsWindow::keepFolder(QSettings *settings, const QString &folder)
{
    if (settings != nullptr)
        settings->setValue(folderKey, folder);
}

void CSettingsWindow::tell(const QString &title, const QString &text)
{
    CMessageBox message(CMessageBox::Critical, title, text, CMessageBox::Ok, this);
    message.setTextFormat(Qt::PlainText);
    message.exec();
}

void CSettingsWindow::write(QSettings &settings) const
{
    for (const CSettingsPart *part : all())
        part->write(settings);
}

void CSettingsWindow::exportSettings()
{
    const QString title = fileTexts().exportTitle;
    const QString path = m_dialogs.chooseExport(this, lastFolder(m_settings) + QLatin1Char('/') + proposedFileName());
    if (path.isEmpty())
        return;
    keepFolder(m_settings, QFileInfo(path).absolutePath());
    if (!CSettingsFile::write(path, CSettingsFile::text(m_programName, fileParts())).isEmpty()) {
        tell(title, tr("The file can't be written.\n\n%1").arg(path));
        return;
    }
    QStringList notes;
    for (const CSettingsPart *part : all()) {
        if (const QString left = part->exportNote(); !left.isEmpty())
            notes.append(left);
    }
    note(title, notes);
}

QJsonObject CSettingsWindow::fileParts() const
{
    CPassingSettings shown;
    for (const CSettingsPart *part : all()) {
        if (part->isExported())
            part->write(shown.settings());
    }
    return {{CSettingsFile::settingsPart, CSettingsFile::part(shown.settings())}};
}

QString CSettingsWindow::proposedFileName() const
{
    return fileTexts().fileName + extension;
}

void CSettingsWindow::importSettings()
{
    const QString path = m_dialogs.chooseImport(this, lastFolder(m_settings));
    if (path.isEmpty())
        return;
    keepFolder(m_settings, QFileInfo(path).absolutePath());
    const CImportedSettings given = m_reader(path);
    const QString title = fileTexts().importTitle;
    if (!given.refusal.isEmpty()) {
        tell(title, given.refusal);
        return;
    }
    if (given.isCancelled || (m_mayImport && !m_mayImport()))
        return;
    note(title, use(given));
}

CImportedSettings CSettingsWindow::readOwnFile(const QString &path) const
{
    const CSettingsFile::Content file = CSettingsFile::read(path, m_programName);
    CImportedSettings imported;
    switch (file.problem) {
    case CSettingsFile::Problem::None:
        if (file.parts.value(CSettingsFile::settingsPart).isObject()) {
            imported.values = CSettingsFile::values(file.parts.value(CSettingsFile::settingsPart).toObject(), imported.skipped);
            break;
        }
        [[fallthrough]];
    case CSettingsFile::Problem::NoSettings:
        imported.refusal = tr("This file has no settings of %1, or it is damaged. Nothing was changed.\n\n%2").arg(m_programName, path);
        break;
    case CSettingsFile::Problem::Unreadable:
        imported.refusal = tr("The file can't be read. Nothing was changed.\n\n%1").arg(path);
        break;
    case CSettingsFile::Problem::OtherProgram:
        imported.refusal = tr("This file has the settings of %1, not those of %2. Nothing was changed.\n\n%3").arg(file.program, m_programName, path);
        break;
    }
    return imported;
}

CImportedSettings CSettingsWindow::inUse() const
{
    CPassingSettings shown;
    write(shown.settings());
    CImportedSettings all;
    for (const QString &key : shown.settings().allKeys())
        all.values.insert(key, shown.settings().value(key));
    return all;
}

QStringList CSettingsWindow::use(const CImportedSettings &file)
{
    CPassingSettings given;
    for (auto each = file.values.begin(); each != file.values.end(); ++each)
        given.settings().setValue(each.key(), each.value());
    QStringList notes = file.notes;
    int told = 0;
    for (CSettingsPart *part : all()) {
        part->load(given.settings());
        if (const QString note = part->importNote(); !note.isEmpty())
            notes.append(note);
        told += part->importNoteSettings();
    }
    showApply();
    showRestoreDefaults();
    // What is in use now and differs from the file was not taken.
    CPassingSettings taken;
    write(taken.settings());
    if (const int skipped = file.skipped + CSettingsFile::countMissing(given.settings(), taken.settings()) - told; skipped > 0)
        notes.append(fileTexts(skipped).skipped);
    return notes;
}

void CSettingsWindow::note(const QString &title, const QStringList &notes)
{
    if (notes.isEmpty())
        return;
    CMessageBox message(CMessageBox::Information, title, notes.join(QStringLiteral("\n\n")), CMessageBox::Ok, this);
    message.setTextFormat(Qt::PlainText);
    message.exec();
}

void CSettingsWindow::closeWithoutAsking()
{
    m_asksOnClose = false;
    close();
    m_asksOnClose = true;
}

void CSettingsWindow::closeEvent(QCloseEvent *event)
{
    event->setAccepted(!m_asksOnClose || settleChanges());  // else the window stays open with every change as it was
}

bool CSettingsWindow::settleChanges()
{
    if (!hasChanges())
        return true;
    CMessageBox ask(CMessageBox::Question, tr("Unsaved changes"), closeQuestion(), CMessageBox::NoButton, this);
    QPushButton *discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);  // aligned left
    QPushButton *save = ask.addButton(tr("Save"), CMessageBox::AcceptRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == discard) {
        // The pages first: one can still use what a part takes away, such as a theme.
        std::vector<CSettingsPart *> parts = all();
        std::rotate(parts.begin(), parts.begin() + static_cast<std::ptrdiff_t>(m_parts.size()), parts.end());
        for (CSettingsPart *part : parts)
            part->revert();
        showApply();
        return true;
    }
    return ask.clickedButton() == save && saved();
}

void CSettingsWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        close();  // a click on Cancel
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return;  // Enter never presses OK
    default:
        CSectionsWindow::keyPressEvent(event);
    }
}

void CSettingsWindow::changeEvent(QEvent *event)
{
    CSectionsWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
}

QString CSettingsWindow::titleText() const
{
    return tr("%1 - Settings").arg(m_programName);
}

QString CSettingsWindow::closeQuestion() const
{
    return tr("Save the changes you made in Settings?");
}

CSettingsWindow::FileTexts CSettingsWindow::fileTexts(int skipped) const
{
    const QString filter = tr("Settings (*.json)");
    return {.importTitle = tr("Import Settings"),
            .exportTitle = tr("Export Settings"),
            .importTip = tr("Import all settings from a file"),
            .exportTip = tr("Export all settings to a file"),
            .fileName = tr("%1 settings %2", "the name of a file: program and date").arg(m_programName, QDate::currentDate().toString(Qt::ISODate)),
            .importFilter = filter,
            .exportFilter = filter,
            .skipped = tr("Skipped settings: %1. This version of %2 doesn't know them, or their value isn't allowed.").arg(skipped).arg(m_programName)};
}

int CSettingsWindow::smallestPageHeight() const
{
    return m_sections.front()->sizeHint().height();
}

void CSettingsWindow::showTexts()
{
    setWindowTitle(titleText());
    m_restoreDefaults->setText(tr("Restore Defaults"));
    m_import->setText(tr("Import..."));
    m_export->setText(tr("Export..."));
    const FileTexts texts = fileTexts();
    m_import->setToolTip(texts.importTip);
    m_export->setToolTip(texts.exportTip);
    for (int index = 0; index < static_cast<int>(m_sections.size()); ++index)
        setSectionName(index, m_sections[static_cast<std::size_t>(index)]->title());
}

void CSettingsWindow::showApply()
{
    // Greyed while nothing differs from what was saved: after Apply, and when every change was set back by hand.
    applyButton()->setEnabled(hasChanges());
}

void CSettingsWindow::showRestoreDefaults()
{
    const CSettingsSection *current = restorer();
    m_restoreDefaults->setEnabled(current != nullptr && current->canRestoreDefaults());
}

QSize CSettingsWindow::smallestContent() const
{
    QSize smallest = CSectionsWindow::smallestContent();
    if (!m_sections.empty()) {
        const int height = 2 * CWindowLook::scaledSize(edge) + smallestPageHeight()
                           + CWindowLook::scaledSize(aboveButtons) + m_buttons->sizeHint().height();
        smallest.setHeight(std::max(smallest.height(), height));
    }
    return smallest;
}
