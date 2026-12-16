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

#include "settings_pages/highlighting_page.h"

#include "highlights/text_highlights.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// highlighting_page.cpp 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.83: In the other view too
// v0.2.71: The same word elsewhere, matching tags and links
// v0.0.40: Initial release

namespace chrono_text {

HighlightingPage::HighlightingPage(TextHighlights &highlights, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Highlighting"), {QStringLiteral("Cloud & Link")})
    , m_highlights(highlights)
    , m_settings(settings)
    , m_saved(highlights.rules())
{
    QVBoxLayout *word = group(QT_TRANSLATE_NOOP("Settings", "The same word elsewhere"));
    m_sameWord = tick(word, QT_TRANSLATE_NOOP("Settings", "Highlight it"), false);
    m_sameWordCase = tick(word, QT_TRANSLATE_NOOP("Settings", "Match case"), false, Place::Indented);
    m_sameWordWhole = tick(word, QT_TRANSLATE_NOOP("Settings", "Whole word only"), false, Place::Indented);
    m_sameWordAsFind = tick(word, QT_TRANSLATE_NOOP("Settings", "Use the settings of Find"), false, Place::Indented);
    m_sameWordOther = tick(word, QT_TRANSLATE_NOOP("Settings", "In the other view too"), false, Place::Indented);
    QVBoxLayout *all = group(QT_TRANSLATE_NOOP("Settings", "Mark all occurrences"));
    m_marksCase = tick(all, QT_TRANSLATE_NOOP("Settings", "Match case"));
    m_marksWhole = tick(all, QT_TRANSLATE_NOOP("Settings", "Whole word only"));
    QVBoxLayout *tags = group(QT_TRANSLATE_NOOP("Settings", "Matching tags"));
    m_tags = tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight them"), false);
    m_attributes = tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight their attributes"), false, Place::Indented);
    m_zones = tick(tags, QT_TRANSLATE_NOOP("Settings", "Highlight comment/php/asp zones"), false, Place::Indented);
    QVBoxLayout *links = group(QT_TRANSLATE_NOOP("Settings", "Links"));
    m_links = tick(links, QT_TRANSLATE_NOOP("Settings", "Clickable"), false);
    m_underline = tick(links, QT_TRANSLATE_NOOP("Settings", "Underline them"), false, Place::Indented);
    m_box = tick(links, QT_TRANSLATE_NOOP("Settings", "Draw a box around them"), false, Place::Indented);
    m_extraTypes = field(links, QT_TRANSLATE_NOOP("Settings", "Extra link types:"), Place::Indented);
    m_extraTypes->setMaxLength(HighlightRules::mostLinkTypes);

    use(m_saved);
    for (QCheckBox *box : {m_sameWord, m_sameWordCase, m_sameWordWhole, m_sameWordAsFind, m_sameWordOther, m_marksCase, m_marksWhole, m_tags, m_attributes, m_zones, m_links, m_underline, m_box})
        connect(box, &QCheckBox::toggled, this, &HighlightingPage::take);
    connect(m_extraTypes, &QLineEdit::textChanged, this, &HighlightingPage::take);
}

bool HighlightingPage::hasChanges() const
{
    return m_highlights.rules() != m_saved;
}

void HighlightingPage::save()
{
    m_saved = m_highlights.rules();
    keepHighlightRules(m_settings, m_saved);
}

void HighlightingPage::revert()
{
    use(m_saved);
}

void HighlightingPage::write(QSettings &settings) const
{
    keepHighlightRules(settings, m_highlights.rules());
}

void HighlightingPage::load(const QSettings &settings)
{
    use(keptHighlightRules(&settings));
}

void HighlightingPage::restoreDefaults()
{
    use({});
}

void HighlightingPage::use(const HighlightRules &rules)
{
    m_isShowing = true;
    m_sameWord->setChecked(rules.showsSameWord);
    m_sameWordCase->setChecked(rules.sameWordMatchesCase);
    m_sameWordWhole->setChecked(rules.sameWordIsWhole);
    m_sameWordAsFind->setChecked(rules.sameWordIsAsInFind);
    m_sameWordOther->setChecked(rules.sameWordIsInOther);
    m_marksCase->setChecked(rules.marksMatchCase);
    m_marksWhole->setChecked(rules.marksWholeWords);
    m_tags->setChecked(rules.showsTags);
    m_attributes->setChecked(rules.showsAttributes);
    m_zones->setChecked(rules.looksInZones);
    m_links->setChecked(rules.showsLinks);
    m_underline->setChecked(rules.underlinesLinks);
    m_box->setChecked(rules.boxesLinks);
    m_extraTypes->setText(rules.extraLinkTypes);
    m_isShowing = false;
    take();
}

void HighlightingPage::take()
{
    if (m_isShowing)
        return;
    HighlightRules rules;
    rules.showsSameWord = m_sameWord->isChecked();
    rules.sameWordMatchesCase = m_sameWordCase->isChecked();
    rules.sameWordIsWhole = m_sameWordWhole->isChecked();
    rules.sameWordIsAsInFind = m_sameWordAsFind->isChecked();
    rules.sameWordIsInOther = m_sameWordOther->isChecked();
    rules.marksMatchCase = m_marksCase->isChecked();
    rules.marksWholeWords = m_marksWhole->isChecked();
    rules.showsTags = m_tags->isChecked();
    rules.showsAttributes = m_attributes->isChecked();
    rules.looksInZones = m_zones->isChecked();
    rules.showsLinks = m_links->isChecked();
    rules.underlinesLinks = m_underline->isChecked();
    rules.boxesLinks = m_box->isChecked();
    rules.extraLinkTypes = m_extraTypes->text();
    for (QCheckBox *box : {m_sameWordCase, m_sameWordWhole})
        setUsable(box, rules.showsSameWord && !rules.sameWordIsAsInFind);
    setUsable(m_sameWordAsFind, rules.showsSameWord);
    setUsable(m_sameWordOther, rules.showsSameWord);
    for (QCheckBox *box : {m_attributes, m_zones})
        setUsable(box, rules.showsTags);
    for (QWidget *control : {static_cast<QWidget *>(m_underline), static_cast<QWidget *>(m_box), static_cast<QWidget *>(m_extraTypes)})
        setUsable(control, rules.showsLinks);
    m_highlights.setRules(rules);
    emit changed();
}

} // namespace chrono_text
