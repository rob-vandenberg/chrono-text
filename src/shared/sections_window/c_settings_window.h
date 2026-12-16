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

#pragma once

#include "shared/sections_window/c_sections_window.h"

#include <functional>
#include <memory>
#include <utility>
#include <vector>

class CSettingsButtons;
class CSettingsPart;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_settings_window.h 0.2.96

// --- Version history ----------------------------------------------------
// v0.2.96: A window with other settings can be made of it
// v0.1.67: A message after an export names what it left out
// v0.1.66: Import and Export
// v0.1.63: The three buttons are those of CSettingsButtons
// v0.1.58: The window stays open when a section could not save
// v0.0.36: The keys to the search field and the sections are handed in
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

class CSettingsSection;

// The windows that ask for the file of Export and Import. The tests put their own in their place.
struct CSettingsFileDialogs {
    // Empty when cancelled.
    std::function<QString(QWidget *parent, const QString &folder)> chooseImport;
    std::function<QString(QWidget *parent, const QString &proposed)> chooseExport;
};

// The Settings window (application-requirements.md, sections 2.2, 3 and 5): sections added by the program, General
// first, and the buttons Restore Defaults, OK, Apply and Cancel with their rules. Every change takes effect at once;
// OK and Apply save, Cancel puts back what was not saved, after asking when there is something. Import and Export, below the sections,
// are for all settings of the program in one file; an import is a change like any other.
class CSettingsWindow : public CSectionsWindow
{
    Q_OBJECT

public:
    // `programName` goes into the title, "<program> - Settings"; `settings` keeps the window's size and place.
    // Its keys (CSectionsWindow::setKeys) are those of CSectionKeys::Keys until the program hands in others.
    CSettingsWindow(const QString &programName, QSettings *settings, QSize firstSize, QWidget *parent = nullptr);

    int addSection(CSettingsSection *section, int parentSection = -1);
    // The section that shows now; null while a search finds nothing.
    CSettingsSection *shownSection() const { return section(currentSection()); }
    CSettingsSection *section(int index) const;
    // Settings without a page, which go along with those of the pages; the window owns the part. Their values are put in use before those of the pages.
    void addPart(CSettingsPart *part);
    bool hasChanges() const;

    // The buttons, by what they do.
    QPushButton *restoreDefaultsButton() const;
    QPushButton *okButton() const;
    QPushButton *applyButton() const;
    QPushButton *cancelButton() const;

    QPushButton *importButton() const { return m_import; }
    QPushButton *exportButton() const { return m_export; }
    void setFileDialogs(CSettingsFileDialogs dialogs) { m_dialogs = std::move(dialogs); }
    // Asked when the user has chosen a file that can be imported: false when the program can't have other settings now.
    void setMayImport(std::function<bool()> mayImport) { m_mayImport = std::move(mayImport); }

    void apply();
    void restoreDefaults();
    // Closes the window and leaves every unsaved change as it is, without a question (a factory reset).
    void closeWithoutAsking();

protected:
    // For a window with a part of the settings of the program: its place has a key of its own, and Import and Export stay away when the files
    // of the Settings window hold its settings. It calls showTexts() once it is made.
    enum class Files { ImportAndExport, None };
    CSettingsWindow(const QString &programName, QSettings *settings, const QString &placeKey, QSize firstSize, Files files, QWidget *parent);
    // In the language in use.
    virtual QString titleText() const;
    virtual QString closeQuestion() const;
    // That every page keeps in the smallest window, in pixels on the screen.
    virtual int smallestPageHeight() const;
    void showTexts();
    QSettings *settings() const { return m_settings; }

    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;
    // 760 px wide, and as high as the first section, General, needs without a scroll bar.
    QSize smallestContent() const override;

private:
    void showApply();
    void showRestoreDefaults();
    // Saves every section; false when one of them could not.
    bool saved();
    void importSettings();
    void exportSettings();
    // Writes everything that Export writes.
    void write(QSettings &settings) const;
    QString lastFolder() const;
    void keepFolder(const QString &path);
    void tell(const QString &title, const QString &text);
    void note(const QString &title, const QStringList &notes);
    // Every page, and every part without one.
    std::vector<CSettingsPart *> all() const;

    QString m_programName;
    QSettings *m_settings;
    std::vector<CSettingsSection *> m_sections;
    std::vector<std::unique_ptr<CSettingsPart>> m_parts;
    CSettingsFileDialogs m_dialogs;
    std::function<bool()> m_mayImport;
    QPushButton *m_import;
    QPushButton *m_export;
    QPushButton *m_restoreDefaults;
    CSettingsButtons *m_buttons;
    bool m_asksOnClose = true;
};
