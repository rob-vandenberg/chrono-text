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

#include "settings_pages/search_page.h"

#include "search/finder.h"
#include "sounds.h"

#include <QCheckBox>
#include <QScrollArea>
#include <QLineEdit>
#include <QAbstractButton>
#include <QButtonGroup>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// search_page.cpp 0.3.128

// --- Version history ----------------------------------------------------
// v0.3.128: Sounds: Mute all sounds
// v0.2.98: The field for the address takes the room in its row
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.73: Find in Files and how much it remembers
// v0.2.72: The list of search results
// v0.1.66: Import and Export
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered; Stack Overflow
// v0.1.45: Initial release

namespace chrono_text {

SearchPage::SearchPage(Finder &finder, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Search"), {QStringLiteral("Searching"), QStringLiteral("Search Engine")})
    , m_finder(finder)
    , m_settings(settings)
    , m_saved(finder.settings())
    , m_savedMuted(sounds::isMuted())
{
    const char *characters = QT_TRANSLATE_NOOP("Settings", "characters");
    QVBoxLayout *find = group(QT_TRANSLATE_NOOP("Settings", "Find"));
    m_selection = tick(find, QT_TRANSLATE_NOOP("Settings", "Start with the selected text"));
    m_word = tick(find, QT_TRANSLATE_NOOP("Settings", "With no selection, start with the word at the caret"));
    m_longest = number(find, QT_TRANSLATE_NOOP("Settings", "Start with at most:"), characters, FindSettings::fewestCharacters,
                       FindSettings::mostCharacters, m_saved.longestStart);
    m_searchIn = number(find, QT_TRANSLATE_NOOP("Settings", "Search only in a selection from:"), characters, FindSettings::fewestCharacters,
                        FindSettings::mostCharacters, m_saved.selectionToSearchIn);
    m_monospaced = tick(find, QT_TRANSLATE_NOOP("Settings", "Monospaced font in Find"));
    m_matches = tick(find, QT_TRANSLATE_NOOP("Settings", "Highlight all matches while Find is open"));
    m_ask = tick(find, QT_TRANSLATE_NOOP("Settings", "Ask before Replace All in All Opened Documents"));
    m_stay = tick(find, QT_TRANSLATE_NOOP("Settings", "Replace stays at the replaced text and doesn't look for the next match"));
    m_expressionsBack = tick(find, QT_TRANSLATE_NOOP("Settings", "Allow searching backward with a regular expression; results can be unexpected"));
    const char *searches = QT_TRANSLATE_NOOP("Settings", "searches");
    const FindSettings defaults;
    m_texts = number(find, QT_TRANSLATE_NOOP("Settings", "Find what, remember at most:"), searches, 0, FindSettings::mostRemembered, defaults.rememberedTexts);
    m_replacements = number(find, QT_TRANSLATE_NOOP("Settings", "Replace with, remember at most:"), searches, 0, FindSettings::mostRemembered, defaults.rememberedReplacements);
    m_filters = number(find, QT_TRANSLATE_NOOP("Settings", "Filters, remember at most:"), searches, 0, FindSettings::mostRemembered, defaults.rememberedFilters);
    m_folders = number(find, QT_TRANSLATE_NOOP("Settings", "Folder, remember at most:"), searches, 0, FindSettings::mostRemembered, defaults.rememberedFolders);
    QVBoxLayout *inFiles = group(QT_TRANSLATE_NOOP("Settings", "Find in Files"));
    m_currentFolder = tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Start in the folder of the current file"));
    m_savedFiles = tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Search the saved file, not the open tab"));
    m_oneResult = tick(inFiles, QT_TRANSLATE_NOOP("Settings", "One result per line"));
    m_staysOpen = tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Keep Find open after it"));
    QVBoxLayout *internet = group(QT_TRANSLATE_NOOP("Settings", "Search on Internet"));
    m_engine = choice(internet, {"DuckDuckGo", "Google", "Yahoo!", "Stack Overflow", QT_TRANSLATE_NOOP("Settings", "Own address, with $(CURRENT_WORD) for the word")}, 1);
    m_address = wideField(internet, QT_TRANSLATE_NOOP("Settings", "Address:"), Place::Indented);
    m_address->setPlaceholderText(QStringLiteral("https://example.com/?q=$(CURRENT_WORD)"));
    QVBoxLayout *sounds = group(QT_TRANSLATE_NOOP("Settings", "Sounds"));
    m_muteBox = tick(sounds, QT_TRANSLATE_NOOP("Settings", "Mute all sounds"));
    m_muteBox->setChecked(m_savedMuted);

    use(m_saved);
    for (QCheckBox *box : {m_selection, m_word, m_monospaced, m_matches, m_ask, m_stay, m_expressionsBack, m_oneResult, m_staysOpen, m_currentFolder, m_savedFiles})
        connect(box, &QCheckBox::toggled, this, &SearchPage::take);
    for (QSpinBox *box : {m_longest, m_searchIn, m_texts, m_replacements, m_filters, m_folders})
        connect(box, &QSpinBox::valueChanged, this, &SearchPage::take);
    connect(m_engine, &QButtonGroup::idToggled, this, &SearchPage::take);
    connect(m_address, &QLineEdit::textChanged, this, &SearchPage::take);
    connect(m_muteBox, &QCheckBox::toggled, this, [this](bool isMuted) {
        sounds::setMuted(isMuted);
        emit changed();
    });
}

void SearchPage::goToSearchEngine()
{
    for (QWidget *above = parentWidget(); above != nullptr; above = above->parentWidget()) {
        if (auto *scrolling = qobject_cast<QScrollArea *>(above)) {
            scrolling->ensureWidgetVisible(m_address);
            break;
        }
    }
    m_engine->checkedButton()->setFocus();
}

bool SearchPage::hasChanges() const
{
    return m_finder.settings() != m_saved || sounds::isMuted() != m_savedMuted;
}

void SearchPage::save()
{
    m_saved = m_finder.settings();
    keepFindSettings(m_settings, m_saved);
    m_finder.keepSettings();
    m_savedMuted = sounds::isMuted();
    sounds::writeMuted(m_settings, m_savedMuted);
}

void SearchPage::revert()
{
    use(m_saved);
    showMuted(m_savedMuted);
}

void SearchPage::write(QSettings &settings) const
{
    keepFindSettings(settings, m_finder.settings());
    sounds::writeMuted(settings, sounds::isMuted());
}

void SearchPage::load(const QSettings &settings)
{
    use(keptFindSettings(&settings));
    showMuted(sounds::isKeptMuted(settings));
}

void SearchPage::restoreDefaults()
{
    use({});
    showMuted(false);
}

void SearchPage::showMuted(bool isMuted)
{
    m_muteBox->setChecked(isMuted);
    sounds::setMuted(isMuted);
}

void SearchPage::use(const FindSettings &find)
{
    m_isShowing = true;
    m_selection->setChecked(find.startsWithSelection);
    m_word->setChecked(find.startsWithWord);
    m_longest->setValue(find.longestStart);
    m_searchIn->setValue(find.selectionToSearchIn);
    m_monospaced->setChecked(find.isMonospaced);
    m_matches->setChecked(find.showsAllMatches);
    m_ask->setChecked(find.asksBeforeReplacingInAll);
    m_stay->setChecked(find.staysAfterReplace);
    m_expressionsBack->setChecked(find.searchesExpressionsBackward);
    m_oneResult->setChecked(find.hasOneResultPerRow);
    m_staysOpen->setChecked(find.staysOpenAfterFindAll);
    m_texts->setValue(find.rememberedTexts);
    m_replacements->setValue(find.rememberedReplacements);
    m_filters->setValue(find.rememberedFilters);
    m_folders->setValue(find.rememberedFolders);
    m_currentFolder->setChecked(find.startsInCurrentFolder);
    m_savedFiles->setChecked(find.searchesSavedFiles);
    m_engine->button(static_cast<int>(find.searchEngine))->setChecked(true);
    m_address->setText(find.ownSearchAddress);
    m_isShowing = false;
    take();
}

void SearchPage::take()
{
    if (m_isShowing)
        return;
    const auto engine = static_cast<FindSettings::SearchEngine>(m_engine->checkedId());
    setUsable(m_address, engine == FindSettings::SearchEngine::OwnAddress);
    m_finder.setSettings({m_selection->isChecked(), m_word->isChecked(), m_longest->value(), m_searchIn->value(), m_monospaced->isChecked(),
                          m_matches->isChecked(), m_ask->isChecked(), m_stay->isChecked(), m_expressionsBack->isChecked(), m_oneResult->isChecked(),
                          m_staysOpen->isChecked(), m_texts->value(), m_replacements->value(), m_filters->value(), m_folders->value(),
                          m_currentFolder->isChecked(), m_savedFiles->isChecked(), engine, m_address->text()});
    emit changed();
}

} // namespace chrono_text
