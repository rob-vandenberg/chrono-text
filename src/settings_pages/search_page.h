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

#pragma once

#include "search/find_settings.h"
#include "settings_pages/settings_page.h"

class QSettings;

// --- Version ------------------------------------------------------------
// search_page.h 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: Sounds: Mute all sounds
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.73: Find in Files and how much it remembers
// v0.2.72: The list of search results
// v0.1.66: Import and Export
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.45: Initial release

namespace chrono_text {

class Finder;

// Search: how Find and Find in Files start and what they show, the search engine of Search on Internet, and the sounds.
class SearchPage : public SettingsPage
{
    Q_OBJECT

public:
    SearchPage(Finder &finder, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *selectionBox() const { return m_selection; }
    QCheckBox *wordBox() const { return m_word; }
    QSpinBox *longestBox() const { return m_longest; }
    QSpinBox *searchInBox() const { return m_searchIn; }
    QCheckBox *monospacedBox() const { return m_monospaced; }
    QCheckBox *matchesBox() const { return m_matches; }

    QCheckBox *askBox() const { return m_ask; }
    QCheckBox *stayBox() const { return m_stay; }
    QCheckBox *expressionsBackBox() const { return m_expressionsBack; }
    QCheckBox *oneResultBox() const { return m_oneResult; }
    QCheckBox *staysOpenBox() const { return m_staysOpen; }
    QSpinBox *textsBox() const { return m_texts; }
    QSpinBox *replacementsBox() const { return m_replacements; }
    QSpinBox *filtersBox() const { return m_filters; }
    QSpinBox *foldersBox() const { return m_folders; }
    QCheckBox *currentFolderBox() const { return m_currentFolder; }
    QCheckBox *savedFilesBox() const { return m_savedFiles; }
    QButtonGroup *engineChoice() const { return m_engine; }
    QLineEdit *addressField() const { return m_address; }
    QCheckBox *muteBox() const { return m_muteBox; }
    // Brings the search engines in view, with the keyboard on them.
    void goToSearchEngine();

private:
    void use(const FindSettings &find);
    void take();
    // The sounds are no find setting: the page keeps them itself.
    void showMuted(bool isMuted);

    Finder &m_finder;
    QSettings &m_settings;
    FindSettings m_saved;
    bool m_savedMuted;
    QCheckBox *m_muteBox;
    QCheckBox *m_selection;
    QCheckBox *m_word;
    QSpinBox *m_longest;
    QSpinBox *m_searchIn;
    QCheckBox *m_monospaced;
    QCheckBox *m_matches;
    QCheckBox *m_ask;
    QCheckBox *m_stay;
    QCheckBox *m_expressionsBack;
    QSpinBox *m_filters;
    QSpinBox *m_folders;
    QCheckBox *m_currentFolder;
    QCheckBox *m_savedFiles;
    QButtonGroup *m_engine;
    QLineEdit *m_address;
    QCheckBox *m_oneResult;
    QCheckBox *m_staysOpen;
    QSpinBox *m_texts;
    QSpinBox *m_replacements;
    bool m_isShowing = false;  // the page itself sets its controls
};

} // namespace chrono_text
