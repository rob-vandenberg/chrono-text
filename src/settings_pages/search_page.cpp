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

#include <QCheckBox>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// search_page.cpp 0.1.45

// --- Version history ----------------------------------------------------
// v0.1.45: Initial release

namespace chrono_text {

SearchPage::SearchPage(Finder &finder, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Search"), {QStringLiteral("Searching"), QStringLiteral("Search Engine")})
    , m_finder(finder)
    , m_settings(settings)
    , m_saved(finder.settings())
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
    QVBoxLayout *inFiles = group(QT_TRANSLATE_NOOP("Settings", "Find in Files"));
    tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Start in the folder of the current file"));
    tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Search the saved file, not the open tab"));
    tick(inFiles, QT_TRANSLATE_NOOP("Settings", "One result per line"), true);
    tick(inFiles, QT_TRANSLATE_NOOP("Settings", "Keep Find open after it"));
    QVBoxLayout *internet = group(QT_TRANSLATE_NOOP("Settings", "Search on Internet"));
    choice(internet, {"DuckDuckGo", "Google", "Bing", "Yahoo!", QT_TRANSLATE_NOOP("Settings", "Own address, with $(CURRENT_WORD) for the word")}, 1);
    constexpr int addressWidth = 300;
    field(internet, QT_TRANSLATE_NOOP("Settings", "Address:"), Place::Indented, addressWidth);
    comesLater(inFiles);
    comesLater(internet);

    use(m_saved);
    for (QCheckBox *box : {m_selection, m_word, m_monospaced, m_matches})
        connect(box, &QCheckBox::toggled, this, &SearchPage::take);
    for (QSpinBox *box : {m_longest, m_searchIn})
        connect(box, &QSpinBox::valueChanged, this, &SearchPage::take);
}

bool SearchPage::hasChanges() const
{
    return m_finder.settings() != m_saved;
}

void SearchPage::save()
{
    m_saved = m_finder.settings();
    keepFindSettings(m_settings, m_saved);
}

void SearchPage::revert()
{
    use(m_saved);
}

void SearchPage::restoreDefaults()
{
    use({});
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
    m_isShowing = false;
    take();
}

void SearchPage::take()
{
    if (m_isShowing)
        return;
    m_finder.setSettings({m_selection->isChecked(), m_word->isChecked(), m_longest->value(), m_searchIn->value(), m_monospaced->isChecked(),
                          m_matches->isChecked()});
    emit changed();
}

} // namespace chrono_text
