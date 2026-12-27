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


#include "language_editor/language_style_dialog.h"

#include "chrono/look/scaled_sizes.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/font_family_list.h"
#include "user_languages/theme_languages.h"
#include "user_languages/user_language_commands.h"
#include "user_languages/user_languages.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// language_style_dialog.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

constexpr int boldBit = 1;
constexpr int italicBit = 2;
constexpr int underlineBit = 4;
constexpr int sizeWidth = 60;
constexpr int nestingColumns = 3;

// Only inside a comment and a delimiter something else can stand.
bool canNest(int part)
{
    return part == user_style::comment || part == user_style::lineComment || part >= user_style::firstDelimiter;
}

QList<int> sizes()
{
    QList<int> all;
    for (int size = 5; size <= 12; ++size)
        all.append(size);
    for (int size = 14; size <= 28; size += 2)
        all.append(size);
    return all;
}

} // namespace

LanguageStyleDialog::LanguageStyleDialog(const QString &key, int part, const QString &name, ThemeLanguages &themes, const TextStyler &styler, QSettings &settings,
                                         QWidget *parent)
    : CDialogWindow(parent)
    , m_key(key)
    , m_part(part)
    , m_themes(themes)
    , m_before(themes.own(key, part))
    , m_text(new ColorChoice)
    , m_background(new ColorChoice)
    , m_noText(new QCheckBox(tr("Transparent")))
    , m_noBackground(new QCheckBox(tr("Transparent")))
    , m_font(new QComboBox)
    , m_onlyMonospaced(new QCheckBox(QCoreApplication::translate("Settings", "Only monospaced")))
    , m_size(new QComboBox)
    , m_bold(new QCheckBox(tr("Bold")))
    , m_italic(new QCheckBox(tr("Italic")))
    , m_underline(new QCheckBox(tr("Underline")))
{
    setWindowTitle(tr("Styler Dialog"));
    setAccessibleDescription(name);  // of which kind of text this is
    setBlocking(true);
    if (const UserLanguage *language = UserLanguages::instance().find(key))
        m_nestingBefore = language->nesting[static_cast<std::size_t>(part)];
    auto *column = new QVBoxLayout;
    column->addWidget(fontOptions(settings));
    column->addWidget(nestingOptions());
    setContents(column, {Ok, Cancel});
    showValues(styler);
    for (ColorChoice *each : {m_text, m_background})
        connect(each, &ColorChoice::changed, this, &LanguageStyleDialog::showPreview);
    for (const auto &[box, color] : {std::pair(m_noText, m_text), std::pair(m_noBackground, m_background)})
        connect(box, &QCheckBox::toggled, color->box(), [button = color->box()](bool isOn) { button->setChecked(!isOn); });
    for (QComboBox *each : {m_font, m_size})
        connect(each, &QComboBox::activated, this, &LanguageStyleDialog::showPreview);
    for (QCheckBox *each : {m_bold, m_italic, m_underline})
        connect(each, &QCheckBox::toggled, this, &LanguageStyleDialog::showPreview);
    for (QCheckBox *each : m_nesting)
        connect(each, &QCheckBox::toggled, this, &LanguageStyleDialog::showPreview);
}

QWidget *LanguageStyleDialog::fontOptions(QSettings &settings)
{
    auto *box = new QGroupBox(tr("Font options"));
    auto *grid = new QGridLayout(box);
    const auto row = [grid](const QString &text, QWidget *field, QWidget *beside) {
        const int place = grid->rowCount();
        auto *label = new QLabel(text);
        label->setBuddy(field);
        grid->addWidget(label, place, 0);
        grid->addWidget(field, place, 1, Qt::AlignLeft);
        grid->addWidget(beside, place, 2);
        return label;
    };
    row(tr("Name:"), m_font, m_onlyMonospaced);
    m_fonts = new FontFamilyList(m_font, m_onlyMonospaced, settings);
    setScaledMinimumWidth(m_size, sizeWidth);
    row(tr("Size:"), m_size, new QWidget);
    row(tr("Foreground color:"), m_text->button(), m_noText);
    row(tr("Background color:"), m_background->button(), m_noBackground);
    // The buttons stand in the rows; the tick box "Transparent" takes the place of that of the choice itself.
    for (ColorChoice *choice : {m_text, m_background}) {
        choice->setParent(box);
        choice->hide();
    }
    m_text->setName(tr("Foreground color:").remove(QLatin1Char(':')));
    m_background->setName(tr("Background color:").remove(QLatin1Char(':')));
    auto *kinds = new QHBoxLayout;
    for (QCheckBox *each : {m_bold, m_italic, m_underline})
        kinds->addWidget(each);
    kinds->addStretch(1);
    grid->addLayout(kinds, grid->rowCount(), 1, 1, -1);
    grid->setColumnStretch(2, 1);
    return box;
}

QWidget *LanguageStyleDialog::nestingOptions()
{
    auto *box = new QGroupBox(tr("Nesting"));
    auto *grid = new QGridLayout(box);
    const auto add = [this](const QString &text, int bit) {
        auto *tick = new QCheckBox(text);
        tick->setChecked((m_nestingBefore & bit) != 0);
        tick->setEnabled(canNest(m_part));
        m_nesting.push_back(tick);
        m_nestingBits.push_back(bit);
    };
    for (int index = 0; index < UserLanguage::delimiters; ++index)
        add(tr("Delimiter %1").arg(index + 1), nesting::delimiter(index));
    for (int index = 0; index < UserLanguage::groups; ++index)
        add(tr("Keyword %1").arg(index + 1), nesting::keywords(index));
    add(tr("Comment"), nesting::comment);
    add(tr("Comment line"), nesting::lineComment);
    add(tr("Operators 1"), nesting::operators1);
    add(tr("Operators 2"), nesting::operators2);
    add(tr("Numbers"), nesting::numbers);
    // Three columns: the delimiters, the keywords and the others, each from the top to the bottom.
    constexpr int inColumn = 8;
    static_assert(UserLanguage::delimiters == inColumn && UserLanguage::groups == inColumn);
    for (std::size_t index = 0; index < m_nesting.size(); ++index)
        grid->addWidget(m_nesting[index], static_cast<int>(index) % inColumn, static_cast<int>(index) / inColumn);
    for (int column = 0; column < nestingColumns; ++column)
        grid->setColumnStretch(column, 1);
    return box;
}

void LanguageStyleDialog::showValues(const TextStyler &styler)
{
    // What there is without the values of its own, for the colors that are off.
    m_themes.show(m_key, m_part, PartValues());
    const TextTheme theme = styler.ownTheme();
    const LexerTheme *lexer = theme.lexer(m_key);
    ThemeStyle below;
    if (lexer != nullptr) {
        const auto found = std::find_if(lexer->styles.begin(), lexer->styles.end(), [this](const ThemeStyle &style) { return style.id == m_part; });
        if (found != lexer->styles.end())
            below = *found;
    }
    const QColor normalText = theme.normalText();
    const QColor normalBackground = theme.normalBackground();
    m_themes.show(m_key, m_part, m_before);
    m_styleBelow = below.fontStyle.value_or(0);
    const auto showColor = [](ColorChoice *choice, QCheckBox *without, const std::optional<QColor> &own, const std::optional<QColor> &layers, const QColor &start) {
        choice->show(own, own.has_value(), true, layers.value_or(start), start);
        choice->box()->hide();
        without->setChecked(!own.has_value());
    };
    showColor(m_text, m_noText, m_before.text, below.foreground, normalText);
    showColor(m_background, m_noBackground, m_before.background, below.background, normalBackground);
    m_fonts->show(m_before.font.value_or(QString()), QStringLiteral(" "));
    m_size->addItem(QString(), 0);
    QList<int> all = sizes();
    if (const int own = m_before.size.value_or(0); own > 0 && !all.contains(own)) {
        all.append(own);
        std::sort(all.begin(), all.end());
    }
    for (const int size : all)
        m_size->addItem(QString::number(size), size);
    m_size->setCurrentIndex(m_size->findData(m_before.size.value_or(0)));
    const int bits = m_before.style.value_or(m_styleBelow);
    m_bold->setChecked((bits & boldBit) != 0);
    m_italic->setChecked((bits & italicBit) != 0);
    m_underline->setChecked((bits & underlineBit) != 0);
}

PartValues LanguageStyleDialog::chosen() const
{
    PartValues values = m_before;
    values.text = m_noText->isChecked() ? std::nullopt : m_text->color();
    values.background = m_noBackground->isChecked() ? std::nullopt : m_background->color();
    values.font = m_fonts->chosen().isEmpty() ? std::nullopt : std::optional(m_fonts->chosen());
    const int size = m_size->currentData().toInt();
    values.size = size == 0 ? std::nullopt : std::optional(size);
    const int bits = (m_bold->isChecked() ? boldBit : 0) | (m_italic->isChecked() ? italicBit : 0) | (m_underline->isChecked() ? underlineBit : 0);
    if (m_before.style || bits != m_styleBelow)
        values.style = bits;
    return values;
}

int LanguageStyleDialog::nesting() const
{
    int bits = m_nestingBefore;
    for (std::size_t index = 0; index < m_nesting.size(); ++index)
        bits = m_nesting[index]->isChecked() ? bits | m_nestingBits[index] : bits & ~m_nestingBits[index];
    return bits;
}

void LanguageStyleDialog::showPreview()
{
    m_themes.show(m_key, m_part, chosen());
    UserLanguages &languages = UserLanguages::instance();
    const auto place = static_cast<std::size_t>(m_part);
    if (const UserLanguage *known = languages.find(m_key); known != nullptr && known->nesting[place] != nesting()) {
        UserLanguage language = *known;
        language.nesting[place] = nesting();
        languages.change(m_key, language);
    }
}

void LanguageStyleDialog::accept()
{
    if (chosen() != m_before && !m_themes.keep(m_key, m_part, chosen())) {
        UserLanguageCommands::tellUnwritten(text_themes::ownFile(m_themes.shownTheme()), this);
        return;
    }
    m_themes.forget(m_key);
    CDialogWindow::accept();
}

void LanguageStyleDialog::reject()
{
    m_themes.forget(m_key);
    UserLanguages &languages = UserLanguages::instance();
    const auto place = static_cast<std::size_t>(m_part);
    if (const UserLanguage *known = languages.find(m_key); known != nullptr && known->nesting[place] != m_nestingBefore) {
        UserLanguage language = *known;
        language.nesting[place] = m_nestingBefore;
        languages.change(m_key, language);
    }
    CDialogWindow::reject();
}

} // namespace chrono_text
