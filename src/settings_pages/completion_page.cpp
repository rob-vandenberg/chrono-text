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

#include "settings_pages/completion_page.h"

#include "completion/auto_completion.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>

#include <QVBoxLayout>


// --- Version ------------------------------------------------------------
// completion_page.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: The settings work
// v0.1.44: The name Auto-Completion; matched pairs with an opening and a closing character
// v0.1.43: Initial release

namespace chrono_text {

CompletionPage::CompletionPage(AutoCompletion &completion, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Auto-Completion"))
    , m_completion(completion)
    , m_settings(settings)
    , m_saved(completion.rules())
{
    QVBoxLayout *typing = group(QT_TRANSLATE_NOOP("Settings", "While typing"));
    m_typing[0] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Suggest words"));
    m_kind = shortChoice(typing, QT_TRANSLATE_NOOP("Settings", "Suggest:"),
                         {QT_TRANSLATE_NOOP("Settings", "Functions"), QT_TRANSLATE_NOOP("Settings", "Words"), QT_TRANSLATE_NOOP("Settings", "Both")}, 2,
                         Place::Indented);
    m_from = number(typing, QT_TRANSLATE_NOOP("Settings", "From character:"), nullptr, 1, CompletionRules::mostCharacters, 1, Place::Indented);
    m_typing[1] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Ignore numbers"), false, Place::Indented);
    m_typing[2] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Short list"), false, Place::Indented);
    m_typing[3] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Insert with Tab"), false, Place::Indented);
    m_typing[4] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Insert with Enter"), false, Place::Indented);
    m_typing[5] = tick(typing, QT_TRANSLATE_NOOP("Settings", "Show a function's parameters"));
    QVBoxLayout *closing = group(QT_TRANSLATE_NOOP("Settings", "Close automatically"));
    std::size_t box = 0;
    for (const char *sign : {"(", "[", "{", "\"", "'"})
        m_closing[box++] = tick(closing, sign);
    m_closing[box] = tick(closing, QT_TRANSLATE_NOOP("Settings", "html/xml tags"));
    m_pairs = pairs(closing, QT_TRANSLATE_NOOP("Settings", "Open"), QT_TRANSLATE_NOOP("Settings", "Close"),
                    {QT_TRANSLATE_NOOP("Settings", "Matched pair 1:"), QT_TRANSLATE_NOOP("Settings", "Matched pair 2:"),
                     QT_TRANSLATE_NOOP("Settings", "Matched pair 3:")});

    use(m_saved);
    for (const auto &boxes : {m_typing, m_closing}) {
        for (QCheckBox *each : boxes)
            connect(each, &QCheckBox::toggled, this, &CompletionPage::take);
    }
    connect(m_kind, &QButtonGroup::idToggled, this, &CompletionPage::take);
    connect(m_from, &QSpinBox::valueChanged, this, &CompletionPage::take);
    for (const PairFields &pair : m_pairs) {
        connect(pair.open, &QLineEdit::textChanged, this, &CompletionPage::take);
        connect(pair.close, &QLineEdit::textChanged, this, &CompletionPage::take);
    }
}

bool CompletionPage::hasChanges() const
{
    return m_completion.rules() != m_saved;
}

void CompletionPage::save()
{
    m_saved = m_completion.rules();
    keepCompletionRules(m_settings, m_saved);
}

void CompletionPage::revert()
{
    use(m_saved);
}

void CompletionPage::write(QSettings &settings) const
{
    keepCompletionRules(settings, m_completion.rules());
}

void CompletionPage::load(const QSettings &settings)
{
    use(keptCompletionRules(&settings));
}

void CompletionPage::restoreDefaults()
{
    use({});
}

void CompletionPage::use(const CompletionRules &rules)
{
    m_isShowing = true;
    const std::array<bool, 6> typing{rules.suggests, rules.ignoresNumbers, rules.hasShortList, rules.insertsWithTab, rules.insertsWithEnter, rules.showsParameters};
    for (std::size_t box = 0; box < typing.size(); ++box)
        m_typing[box]->setChecked(typing[box]);
    m_kind->button(static_cast<int>(rules.kind))->setChecked(true);
    m_from->setValue(rules.fromCharacter);
    for (std::size_t box = 0; box < rules.closes.size(); ++box)
        m_closing[box]->setChecked(rules.closes[box]);
    m_closing.back()->setChecked(rules.closesTags);
    for (std::size_t pair = 0; pair < m_pairs.size(); ++pair) {
        m_pairs[pair].open->setText(rules.ownPairs[pair].open);
        m_pairs[pair].close->setText(rules.ownPairs[pair].close);
    }
    m_isShowing = false;
    take();
}

void CompletionPage::take()
{
    if (m_isShowing)
        return;
    CompletionRules rules;
    rules.suggests = m_typing[0]->isChecked();
    rules.ignoresNumbers = m_typing[1]->isChecked();
    rules.hasShortList = m_typing[2]->isChecked();
    rules.insertsWithTab = m_typing[3]->isChecked();
    rules.insertsWithEnter = m_typing[4]->isChecked();
    rules.showsParameters = m_typing[5]->isChecked();
    rules.kind = static_cast<CompletionRules::Kind>(m_kind->checkedId());
    rules.fromCharacter = m_from->value();
    for (std::size_t box = 0; box < rules.closes.size(); ++box)
        rules.closes[box] = m_closing[box]->isChecked();
    rules.closesTags = m_closing.back()->isChecked();
    for (std::size_t pair = 0; pair < m_pairs.size(); ++pair)
        rules.ownPairs[pair] = {m_pairs[pair].open->text(), m_pairs[pair].close->text()};
    // The other settings also count for the commands of the menu.
    setUsable(m_kind, rules.suggests);
    setUsable(m_from, rules.suggests);
    m_completion.setRules(rules);
    emit changed();
}

} // namespace chrono_text
