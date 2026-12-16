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
// c_settings_window.cpp 0.2.96

// --- Version history ----------------------------------------------------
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

QString settingsFiles()
{
    return CSettingsWindow::tr("Settings (*.json)") + QStringLiteral(";;") + CSettingsWindow::tr("All files (*)");
}

CSettingsFileDialogs standardDialogs()
{
    CSettingsFileDialogs dialogs;
    dialogs.chooseImport = [](QWidget *parent, const QString &folder) {
        return QFileDialog::getOpenFileName(parent, CSettingsWindow::tr("Import Settings"), folder, settingsFiles(), nullptr, QFileDialog::DontUseNativeDialog);
    };
    dialogs.chooseExport = [](QWidget *parent, const QString &proposed) {
        QFileDialog dialog(parent, CSettingsWindow::tr("Export Settings"), QString(), settingsFiles());
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix(QStringLiteral("json"));
        dialog.selectFile(proposed);
        return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    };
    return dialogs;
}

} // namespace

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, QSize firstSize, QWidget *parent)
    : CSettingsWindow(programName, settings, QStringLiteral("settings-window/place"), firstSize, Files::ImportAndExport, parent)
{
}

CSettingsWindow::CSettingsWindow(const QString &programName, QSettings *settings, const QString &placeKey, QSize firstSize, Files files, QWidget *parent)
    : CSectionsWindow(settings, placeKey, firstSize, QSize(smallestContentWidth, 0), parent)
    , m_programName(programName)
    , m_settings(settings)
    , m_dialogs(standardDialogs())
    , m_import(new QPushButton)
    , m_export(new QPushButton)
    , m_restoreDefaults(new QPushButton)
    , m_buttons(new CSettingsButtons)
{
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
    CSettingsSection *current = section(currentSection());
    if (current == nullptr)
        return;
    const QString ownText = current->restoreDefaultsText();
    CMessageBox ask(CMessageBox::NoIcon, tr("Restore defaults"), ownText.isEmpty() ? tr("Restore the default values on this page?") : ownText,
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
}

QString CSettingsWindow::lastFolder() const
{
    const QString kept = m_settings == nullptr ? QString() : m_settings->value(folderKey).toString();
    return !kept.isEmpty() && QFileInfo(kept).isDir() ? kept : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

void CSettingsWindow::keepFolder(const QString &path)
{
    if (m_settings != nullptr)
        m_settings->setValue(folderKey, QFileInfo(path).absolutePath());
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
    const QString name = tr("%1 settings %2", "the name of a file: program and date").arg(m_programName, QDate::currentDate().toString(Qt::ISODate));
    const QString path = m_dialogs.chooseExport(this, lastFolder() + QLatin1Char('/') + name + QStringLiteral(".json"));
    if (path.isEmpty())
        return;
    keepFolder(path);
    CPassingSettings shown;
    write(shown.settings());
    if (!CSettingsFile::write(path, m_programName, shown.settings())) {
        tell(tr("Export Settings"), tr("The file can't be written.\n\n%1").arg(path));
        return;
    }
    QStringList notes;
    for (const CSettingsPart *part : all()) {
        if (const QString left = part->exportNote(); !left.isEmpty())
            notes.append(left);
    }
    note(tr("Export Settings"), notes);
}

void CSettingsWindow::importSettings()
{
    const QString path = m_dialogs.chooseImport(this, lastFolder());
    if (path.isEmpty())
        return;
    keepFolder(path);
    const CSettingsFile::Content file = CSettingsFile::read(path, m_programName);
    const QString title = tr("Import Settings");
    switch (file.problem) {
    case CSettingsFile::Problem::None:
        break;
    case CSettingsFile::Problem::Unreadable:
        tell(title, tr("The file can't be read. Nothing was changed.\n\n%1").arg(path));
        return;
    case CSettingsFile::Problem::NoSettings:
        tell(title, tr("This file has no settings of %1, or it is damaged. Nothing was changed.\n\n%2").arg(m_programName, path));
        return;
    case CSettingsFile::Problem::OtherProgram:
        tell(title, tr("This file has the settings of %1, not those of %2. Nothing was changed.\n\n%3").arg(file.program, m_programName, path));
        return;
    }
    if (m_mayImport && !m_mayImport())
        return;
    CPassingSettings given;
    for (auto each = file.values.begin(); each != file.values.end(); ++each)
        given.settings().setValue(each.key(), each.value());
    QStringList notes;
    for (CSettingsPart *part : all()) {
        part->load(given.settings());
        if (const QString note = part->importNote(); !note.isEmpty())
            notes.append(note);
    }
    showApply();
    showRestoreDefaults();
    // What is in use now and differs from the file was not taken.
    CPassingSettings taken;
    write(taken.settings());
    if (const int skipped = file.skipped + CSettingsFile::countMissing(given.settings(), taken.settings()); skipped > 0)
        notes.append(tr("Skipped settings: %1. This version of %2 doesn't know them, or their value isn't allowed.").arg(skipped).arg(m_programName));
    note(title, notes);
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
    if (!m_asksOnClose || !hasChanges()) {
        event->accept();
        return;
    }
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
        event->accept();
    } else if (ask.clickedButton() == save) {
        event->setAccepted(saved());
    } else {
        event->ignore();  // the window stays open with every change as it was
    }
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
    m_import->setToolTip(tr("Import all settings from a file"));
    m_export->setToolTip(tr("Export all settings to a file"));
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
    const CSettingsSection *current = section(currentSection());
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
