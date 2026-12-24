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

#include "settings_pages/language_fields.h"

#include "documents/languages.h"
#include "editor_themes/text_theme.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "theme_editor/style_names.h"

#include <QComboBox>
#include <QEvent>
#include <QFontMetrics>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <SciLexer.h>

#include <algorithm>
#include <map>

// --- Version ------------------------------------------------------------
// language_fields.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: The kinds of keywords can be read whole
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.98: Its labels wrap where the page is narrow
// v0.1.64: The name of a language comes from languages
// v0.1.63: Initial release

namespace chrono_text {

namespace {

constexpr int underLabel = 3;
constexpr int betweenFields = 8;
constexpr int leastLines = 2;  // of a field with words

// A kind of keyword: a part of the text with a style of its own, and the lists of words that color it. The user's own words go to the first.
struct Kind {
    QString name;
    QStringList lists;
};

// The parts that lists color whose style names no list, or another one, in the theme files.
int styleOf(const QString &language, const QString &list)
{
    static const std::map<std::pair<QString, QString>, int> table{
        {{"cpp", "type2"}, SCE_C_COMMENTDOCKEYWORD}, {{"rc", "type1"}, SCE_C_WORD2},
        {{"cmake", "instre2"}, SCE_CMAKE_PARAMETERS}, {{"haskell", "instre1"}, SCE_HA_KEYWORD}, {{"smalltalk", "instre1"}, SCE_ST_SPEC_SEL},
        {{"verilog", "instre2"}, SCE_V_WORD2},
        {{"postscript", "instre2"}, SCE_PS_KEYWORD}, {{"postscript", "type1"}, SCE_PS_KEYWORD}, {{"postscript", "type2"}, SCE_PS_KEYWORD},
        {{"raku", "type2"}, SCE_RAKU_TYPEDEF}, {{"raku", "type3"}, SCE_RAKU_TYPEDEF}, {{"raku", "type4"}, SCE_RAKU_TYPEDEF},
    };
    const auto found = table.find({language, list});
    return found == table.end() ? -1 : found->second;
}

// Under the plain names of the parts, as in the Theme Editor. A list that colors nothing is left out: adding to it would do nothing.
std::vector<Kind> kindsOf(const QString &language)
{
    // The default theme has every style there is.
    static const TextTheme theme = text_themes::read(text_themes::shippedFile(text_themes::lightDefault)).value_or(TextTheme());
    std::vector<Kind> kinds;
    const LexerTheme *lexer = theme.lexer(language);
    if (lexer == nullptr)
        return kinds;
    for (const QString &list : own_words::listsOf(language)) {
        const int number = styleOf(language, list);
        const auto style = std::find_if(lexer->styles.begin(), lexer->styles.end(),
                                        [&](const ThemeStyle &each) { return number >= 0 ? each.id == number : each.keywordClass == list; });
        if (style == lexer->styles.end())
            continue;
        const QString plain = style_names::ofLanguage(language, style->id);
        const QString name = plain.isEmpty() ? style->name : plain;
        const auto same = std::find_if(kinds.begin(), kinds.end(), [&name](const Kind &kind) { return kind.name == name; });
        if (same == kinds.end())
            kinds.push_back({name, {list}});
        else
            same->lists.append(list);
    }
    return kinds;
}

void addField(QBoxLayout *column, QLabel *label, QWidget *field, int stretch = 0)
{
    label->setBuddy(field);
    column->addWidget(label);
    auto *gap = new QSpacerItem(0, 0);
    column->addSpacerItem(gap);
    column->addWidget(field, stretch);
    whenScaled(field, [gap, column] {
        gap->changeSize(0, scaledSize(underLabel));
        column->invalidate();
    });
}

void addGap(QBoxLayout *column, QWidget *owner)
{
    auto *gap = new QSpacerItem(0, 0);
    column->addSpacerItem(gap);
    whenScaled(owner, [gap, column] {
        gap->changeSize(0, scaledSize(betweenFields));
        column->invalidate();
    });
}

} // namespace

LanguageFields::LanguageFields(QWidget *parent)
    : QWidget(parent)
    , m_itsExtensionsLabel(new QLabel)
    , m_itsExtensions(new QLineEdit)
    , m_ownExtensionsLabel(new QLabel)
    , m_ownExtensions(new QLineEdit)
    , m_sameNote(new QLabel)
    , m_words(new QWidget)
    , m_kindLabel(new QLabel)
    , m_kind(new QComboBox)
    , m_itsKeywordsLabel(new QLabel)
    , m_itsKeywords(new QPlainTextEdit)
    , m_ownKeywordsLabel(new QLabel)
    , m_ownKeywords(new QPlainTextEdit)
{
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    addField(column, m_itsExtensionsLabel, m_itsExtensions);
    addGap(column, this);
    addField(column, m_ownExtensionsLabel, m_ownExtensions);
    column->addWidget(m_sameNote);
    column->addWidget(m_words, 1);
    column->addStretch(0);
    auto *words = new QVBoxLayout(m_words);
    words->setContentsMargins(0, 0, 0, 0);
    words->setSpacing(0);
    addGap(words, this);
    addField(words, m_kindLabel, m_kind);
    addGap(words, this);
    addField(words, m_itsKeywordsLabel, m_itsKeywords, 1);
    addGap(words, this);
    addField(words, m_ownKeywordsLabel, m_ownKeywords, 1);
    for (QLabel *label : {m_itsExtensionsLabel, m_ownExtensionsLabel, m_sameNote, m_kindLabel, m_itsKeywordsLabel, m_ownKeywordsLabel})
        label->setWordWrap(true);
    m_itsExtensions->setReadOnly(true);
    m_itsKeywords->setReadOnly(true);
    m_kind->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);  // every kind can be read; the other fields are as wide
    for (QPlainTextEdit *field : {m_itsKeywords, m_ownKeywords}) {
        field->setTabChangesFocus(true);
        field->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);  // as high as there is room, never making the page higher
        whenScaled(field, [field] { field->setMinimumHeight(leastLines * field->fontMetrics().lineSpacing() + 2 * (field->frameWidth() + scaledSize(underLabel))); });
    }
    connect(m_ownExtensions, &QLineEdit::textEdited, this, &LanguageFields::takeExtensions);
    connect(m_ownExtensions, &QLineEdit::editingFinished, this, &LanguageFields::showExtensions);  // as they count
    connect(m_kind, &QComboBox::currentIndexChanged, this, &LanguageFields::showKeywords);
    connect(m_ownKeywords, &QPlainTextEdit::textChanged, this, &LanguageFields::takeKeywords);
    showTexts();
}

void LanguageFields::showLanguage(const QString &language)
{
    m_language = language;
    showExtensions();
    showKinds();
}

void LanguageFields::use(const own_words::Extensions &extensions, const own_words::Keywords &keywords)
{
    m_extensions = extensions;
    m_keywords = keywords;
    showExtensions();
    showKeywords();
}

QStringList LanguageFields::names() const
{
    return {tr("Extensions of the language:"), tr("Your own extensions:"), tr("Kind of keyword:"), tr("Keywords of the language:"), tr("Your own keywords:")};
}

void LanguageFields::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        showTexts();
        showLanguage(m_language);
    }
}

void LanguageFields::showTexts()
{
    const QStringList labels = names();
    m_itsExtensionsLabel->setText(labels[0]);
    m_ownExtensionsLabel->setText(labels[1]);
    m_kindLabel->setText(labels[2]);
    m_itsKeywordsLabel->setText(labels[3]);
    m_ownKeywordsLabel->setText(labels[4]);
    m_ownExtensions->setPlaceholderText(tr("Separated by spaces"));
    m_ownKeywords->setPlaceholderText(tr("Separated by spaces or lines"));
}

void LanguageFields::showExtensions()
{
    QStringList its;
    for (const languages::Extensions &language : languages::extensionsFromFile()) {
        if (language.name == m_language)
            its = language.extensions;
    }
    m_itsExtensions->setText(its.join(QLatin1Char(' ')));
    m_itsExtensions->setCursorPosition(0);
    const QString own = own_words::extensionsOf(m_extensions, m_language).join(QLatin1Char(' '));
    if (m_ownExtensions->text() != own)
        m_ownExtensions->setText(own);
    showSameExtensions();
}

void LanguageFields::showSameExtensions()
{
    QStringList lines;
    for (const QString &extension : own_words::extensionsOf(m_extensions, m_language)) {
        for (const own_words::Extension &other : m_extensions) {
            if (other.extension == extension && other.language != m_language)
                lines.append(tr("\"%1\" is also your own extension for %2. It counts for %3, where you added it last.")
                                 .arg(extension, languages::shownName(other.language), languages::shownName(own_words::languageOf(m_extensions, extension))));
        }
    }
    m_sameNote->setText(lines.join(QLatin1Char('\n')));
    m_sameNote->setVisible(!lines.isEmpty());
}

void LanguageFields::showKinds()
{
    const std::vector<Kind> kinds = kindsOf(m_language);
    const QString before = m_kind->currentText();
    {
        const QSignalBlocker quiet(m_kind);
        m_kind->clear();
        for (const Kind &kind : kinds)
            m_kind->addItem(kind.name, kind.lists);
        m_kind->setCurrentIndex(std::max(0, m_kind->findText(before)));
    }
    m_words->setVisible(!kinds.empty());
    showKeywords();
}

void LanguageFields::showKeywords()
{
    const QStringList lists = m_kind->currentData().toStringList();
    QStringList words;
    for (const QString &list : lists)
        words.append(languages::keywords(m_language, list).simplified());
    m_itsKeywords->setPlainText(words.join(QLatin1Char(' ')).trimmed());
    const QSignalBlocker quiet(m_ownKeywords);
    m_ownKeywords->setPlainText(own_words::keywordsOf(m_keywords, m_language, lists.value(0)));
}

void LanguageFields::takeExtensions()
{
    own_words::setExtensions(m_extensions, m_language, own_words::typedExtensions(m_ownExtensions->text()));
    showSameExtensions();
    emit changed();
}

void LanguageFields::takeKeywords()
{
    own_words::setKeywords(m_keywords, m_language, m_kind->currentData().toStringList().value(0), m_ownKeywords->toPlainText());
    emit changed();
}

} // namespace chrono_text
