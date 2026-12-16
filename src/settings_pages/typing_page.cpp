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

#include "settings_pages/typing_page.h"

#include "documents/text_editing.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QVBoxLayout>


// --- Version ------------------------------------------------------------
// typing_page.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Fold commands works
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.66: Import and Export
// v0.1.57: Control characters
// v0.1.43: Initial release

namespace chrono_text {

TypingPage::TypingPage(TextEditing &editing, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Typing and selecting"),
                   {QStringLiteral("Editing 1"), QStringLiteral("Editing 2"), QStringLiteral("Delimiter"), QStringLiteral("Multi-Instance & Date")})
    , m_editing(editing)
    , m_settings(settings)
    , m_saved(editing.typing())
{
    QVBoxLayout *carets = group(QT_TRANSLATE_NOOP("Settings", "Several carets"));
    m_ctrlClick = tick(carets, QT_TRANSLATE_NOOP("Settings", "Ctrl+click adds a caret"));
    m_columnCarets = tick(carets, QT_TRANSLATE_NOOP("Settings", "A column selection becomes several carets"));
    QVBoxLayout *scrolling = group(QT_TRANSLATE_NOOP("Settings", "Caret and scrolling"));
    m_pastLineEnd = tick(scrolling, QT_TRANSLATE_NOOP("Settings", "The caret may go past the end of a line"));
    m_pastLastLine = tick(scrolling, QT_TRANSLATE_NOOP("Settings", "Scroll past the last line"));
    QVBoxLayout *copying = group(QT_TRANSLATE_NOOP("Settings", "Selecting and copying"));
    m_wholeLine = tick(copying, QT_TRANSLATE_NOOP("Settings", "Copy or cut the whole line when nothing is selected"));
    m_rightClick = tick(copying, QT_TRANSLATE_NOOP("Settings", "Keep the selection on a right click"));
    m_drag = tick(copying, QT_TRANSLATE_NOOP("Settings", "Drag selected text with the mouse"));
    QVBoxLayout *words = group(QT_TRANSLATE_NOOP("Settings", "Words"));
    m_word = field(words, QT_TRANSLATE_NOOP("Settings", "Extra characters that count as part of a word:"));
    m_word->setMaxLength(TypingRules::mostWordCharacters);
    // Letters and signs outside ASCII belong to a word or not by their own kind; the text area can't be told otherwise.
    m_word->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[!-~]*")), m_word));
    QVBoxLayout *control = group(QT_TRANSLATE_NOOP("Settings", "Control characters"));
    m_control = tick(control, QT_TRANSLATE_NOOP("Settings", "Keep control characters out when typing"));
    constexpr int signWidth = 40;
    QVBoxLayout *between = group(QT_TRANSLATE_NOOP("Settings", "Select between two characters"));
    m_opening = field(between, QT_TRANSLATE_NOOP("Settings", "Opening character:"), Place::Normal, signWidth);
    m_closing = field(between, QT_TRANSLATE_NOOP("Settings", "Closing character:"), Place::Normal, signWidth);
    for (QLineEdit *sign : {m_opening, m_closing})
        sign->setMaxLength(1);
    m_acrossLines = tick(between, QT_TRANSLATE_NOOP("Settings", "Across lines"));
    QVBoxLayout *folding = group(QT_TRANSLATE_NOOP("Settings", "Fold commands"));
    m_foldCommands = tick(folding, QT_TRANSLATE_NOOP("Settings", "Fold and unfold with the same command"));
    QVBoxLayout *date = group(QT_TRANSLATE_NOOP("Settings", "Inserted date and time"));
    m_timeFirst = tick(date, QT_TRANSLATE_NOOP("Settings", "Time before date"));
    m_dateFormat = field(date, QT_TRANSLATE_NOOP("Settings", "Own format:"));

    use(m_saved);
    for (QCheckBox *box : {m_ctrlClick, m_columnCarets, m_pastLineEnd, m_pastLastLine, m_wholeLine, m_rightClick, m_drag, m_control, m_acrossLines, m_foldCommands, m_timeFirst})
        connect(box, &QCheckBox::toggled, this, &TypingPage::take);
    for (QLineEdit *each : {m_word, m_opening, m_closing, m_dateFormat})
        connect(each, &QLineEdit::textChanged, this, &TypingPage::take);
}

bool TypingPage::hasChanges() const
{
    return m_editing.typing() != m_saved;
}

void TypingPage::save()
{
    m_saved = m_editing.typing();
    keepTypingRules(m_settings, m_saved);
}

void TypingPage::revert()
{
    use(m_saved);
}

void TypingPage::write(QSettings &settings) const
{
    keepTypingRules(settings, m_editing.typing());
}

void TypingPage::load(const QSettings &settings)
{
    use(keptTypingRules(&settings));
}

void TypingPage::restoreDefaults()
{
    use({});
}

void TypingPage::use(const TypingRules &rules)
{
    m_isShowing = true;
    m_ctrlClick->setChecked(rules.ctrlClickAddsCaret);
    m_columnCarets->setChecked(rules.columnBecomesCarets);
    m_pastLineEnd->setChecked(rules.caretGoesPastLineEnd);
    m_pastLastLine->setChecked(rules.scrollsPastLastLine);
    m_wholeLine->setChecked(rules.copiesWholeLine);
    m_rightClick->setChecked(rules.keepsSelectionOnRightClick);
    m_drag->setChecked(rules.dragsSelection);
    m_word->setText(rules.extraWordCharacters);
    m_control->setChecked(rules.keepsControlCharactersOut);
    m_opening->setText(rules.openingCharacter);
    m_closing->setText(rules.closingCharacter);
    m_acrossLines->setChecked(rules.selectsAcrossLines);
    m_foldCommands->setChecked(rules.foldCommandsSwitch);
    m_timeFirst->setChecked(rules.insertsTimeFirst);
    m_dateFormat->setText(rules.dateFormat);
    m_isShowing = false;
    take();
}

void TypingPage::take()
{
    if (m_isShowing)
        return;
    m_editing.setTyping({m_ctrlClick->isChecked(), m_columnCarets->isChecked(), m_pastLineEnd->isChecked(), m_pastLastLine->isChecked(),
                         m_wholeLine->isChecked(), m_rightClick->isChecked(), m_drag->isChecked(), m_word->text(), m_opening->text(), m_closing->text(), m_acrossLines->isChecked(), m_control->isChecked(),
                         m_timeFirst->isChecked(), m_dateFormat->text(), m_foldCommands->isChecked()});
    emit changed();
}

} // namespace chrono_text
