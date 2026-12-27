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


#include "language_editor/language_tabs.h"

#include "language_switch.h"
#include "import_export/reference_program.h"
#include "user_languages/language_fields.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// language_tabs.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

// A page that scrolls when the window is lower than what stands on it.
class PageArea : public QScrollArea
{
public:
    explicit PageArea(QWidget *page)
    {
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setWidgetResizable(true);
        setWidget(page);
        // The colors of the tab show through.
        page->setAutoFillBackground(false);
        viewport()->setAutoFillBackground(false);
    }
    QSize sizeHint() const override { return {minimumSizeHint().width(), widget()->minimumSizeHint().height()}; }
    QSize minimumSizeHint() const override
    {
        return {widget()->minimumSizeHint().width() + verticalScrollBar()->sizeHint().width(), QScrollArea::minimumSizeHint().height()};
    }
};
using List = UserLanguage::List;

constexpr int columns = 2;

List after(List first, int index)
{
    return static_cast<List>(first + index);
}

} // namespace

LanguageTabs::LanguageTabs()
{
    m_parts.change = [this](const LanguageChange &change) { emit changed(change); };
    m_parts.chooseStyle = [this](int part, const QString &name) { emit styleAsked(part, name); };
    for (QWidget *page : {folderAndDefault(), keywordLists(), commentAndNumber(), operatorsAndDelimiters()})
        addTab(new PageArea(page), QString());
    showTranslated(this, [this] {
        // An ampersand would underline a letter.
        const QStringList names{tr("Folder & Default"), tr("Keywords Lists"), tr("Comment & Number"), tr("Operators & Delimiters")};
        for (int index = 0; index < count(); ++index)
            setTabText(index, QString(names[index]).replace(QLatin1Char('&'), QLatin1String("&&")));
    });
}

void LanguageTabs::show(const UserLanguage &language)
{
    for (const LanguageShower &shower : m_parts.showers)
        shower(language);
}

QCheckBox *LanguageTabs::tick(std::function<QString()> text, bool UserLanguage::*value)
{
    auto *box = new QCheckBox;
    showTranslated(box, [box, text] { box->setText(text()); });
    connect(box, &QCheckBox::toggled, this, [this, value](bool isOn) { m_parts.change([&](UserLanguage &language) { language.*value = isOn; }); });
    m_parts.showers.push_back([box, value](const UserLanguage &language) {
        const QSignalBlocker quiet(box);
        box->setChecked(language.*value);
    });
    return box;
}

template <typename Value>
QGroupBox *LanguageTabs::choice(std::function<QString()> title, const std::vector<std::pair<Value, std::function<QString()>>> &choices, Value UserLanguage::*value,
                                Qt::Orientation direction)
{
    auto *box = new QGroupBox;
    auto *column = new QBoxLayout(direction == Qt::Vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight, box);
    showTranslated(box, [box, title] { box->setTitle(title()); });
    for (const auto &[each, text] : choices) {
        auto *button = new QRadioButton;
        column->addWidget(button);
        showTranslated(button, [button, text] { button->setText(text()); });
        // Only the one that the user chooses counts, not the one that goes off with it.
        connect(button, &QRadioButton::toggled, this, [this, value, each](bool isOn) {
            if (isOn)
                m_parts.change([&](UserLanguage &language) { language.*value = each; });
        });
        m_parts.showers.push_back([button, value, each](const UserLanguage &language) {
            const QSignalBlocker quiet(button);
            if (language.*value == each)
                button->setChecked(true);
        });
    }
    column->addStretch(1);
    return box;
}

QWidget *LanguageTabs::folderAndDefault()
{
    auto *page = new QWidget;
    auto *rows = new QVBoxLayout(page);
    auto *top = new QHBoxLayout;
    auto *help = new QGroupBox;
    auto *inHelp = new QVBoxLayout(help);
    auto *link = new QLabel;
    link->setTextFormat(Qt::RichText);
    link->setOpenExternalLinks(true);
    link->setTextInteractionFlags(Qt::TextBrowserInteraction);
    inHelp->addWidget(link);
    inHelp->addStretch(1);
    showTranslated(help, [help, link] {
        help->setTitle(tr("Documentation"));
        link->setText(QStringLiteral("<a href=\"%1\">%2</a>").arg(reference_program::addressOf(reference_program::languagesHelpPage), tr("User Defined Languages online help").toHtmlEscaped()));
    });
    auto *normal = new LanguageBox(m_parts, user_style::normal, [] { return tr("Default style"); });
    normal->setObjectName(QStringLiteral("default-style"));
    top->addWidget(help, 1);
    top->addWidget(normal, 1);
    rows->addLayout(top);
    rows->addWidget(tick([] { return tr("Fold compact (fold empty lines too)"); }, &UserLanguage::foldsEmptyLines));
    struct Folding {
        int part;
        List open;
        const char *title;
        const char *name;
    };
    static constexpr std::array foldings{
        Folding{user_style::foldingInComment, List::CommentOpen, QT_TR_NOOP("Folding in comment style"), "folding-in-comment"},
        Folding{user_style::foldingInCode1, List::Code1Open, QT_TR_NOOP("Folding in code 1 style"), "folding-in-code-1"},
        Folding{user_style::foldingInCode2, List::Code2Open, QT_TR_NOOP("Folding in code 2 style (separators needed)"), "folding-in-code-2"},
    };
    for (const Folding &folding : foldings) {
        auto *box = new LanguageBox(m_parts, folding.part, [title = folding.title] { return tr(title); });
        box->setObjectName(QLatin1String(folding.name));
        box->lines([] { return tr("Open:"); }, folding.open)->setObjectName(QStringLiteral("open"));
        box->nextColumn();
        box->lines([] { return tr("Middle:"); }, after(folding.open, 1))->setObjectName(QStringLiteral("middle"));
        box->nextColumn();
        box->lines([] { return tr("Close:"); }, after(folding.open, 2))->setObjectName(QStringLiteral("close"));
        rows->addWidget(box, 1);
    }
    return page;
}

QWidget *LanguageTabs::keywordLists()
{
    auto *page = new QWidget;
    auto *grid = new QGridLayout(page);
    static constexpr std::array titles{QT_TR_NOOP("1st group"), QT_TR_NOOP("2nd group"), QT_TR_NOOP("3rd group"), QT_TR_NOOP("4th group"),
                                       QT_TR_NOOP("5th group"), QT_TR_NOOP("6th group"), QT_TR_NOOP("7th group"), QT_TR_NOOP("8th group")};
    for (int group = 0; group < UserLanguage::groups; ++group) {
        const auto place = static_cast<std::size_t>(group);
        auto *box = new LanguageBox(m_parts, user_style::firstKeywords + group, [place] { return tr(titles[place]); });
        box->setObjectName(QStringLiteral("group-%1").arg(group + 1));
        auto *prefix = new QCheckBox;
        prefix->setObjectName(QStringLiteral("prefix"));
        showTranslated(prefix, [prefix] { prefix->setText(tr("Prefix mode")); });
        connect(prefix, &QCheckBox::toggled, this, [this, place](bool isOn) { m_parts.change([&](UserLanguage &language) { language.hasPrefixMode[place] = isOn; }); });
        m_parts.showers.push_back([prefix, place](const UserLanguage &language) {
            const QSignalBlocker quiet(prefix);
            prefix->setChecked(language.hasPrefixMode[place]);
        });
        box->addToHead(prefix);
        QPlainTextEdit *words = box->lines([] { return QString(); }, after(List::FirstKeywords, group));
        words->setObjectName(QStringLiteral("words"));
        showTranslated(words, [words, place] { words->setAccessibleName(tr(titles[place])); });
        // From the top to the bottom, then the second column.
        constexpr int inColumn = UserLanguage::groups / columns;
        grid->addWidget(box, group % inColumn, group / inColumn);
    }
    return page;
}

QWidget *LanguageTabs::commentAndNumber()
{
    using Place = UserLanguage::LinePlace;
    using Separator = UserLanguage::DecimalSeparator;
    const auto comment = [](LanguageBox *box, std::function<QString()> label, int field, const char *name) {
        box->line(std::move(label), List::Comments, field, language_fields::commentFields)->setObjectName(QLatin1String(name));
    };
    auto *page = new QWidget;
    auto *grid = new QGridLayout(page);
    QGroupBox *place = choice<Place>([] { return tr("Line comment position"); },
                                     {{Place::Anywhere, [] { return tr("Allow anywhere"); }},
                                      {Place::AtLineStart, [] { return tr("Force at beginning of line"); }},
                                      {Place::AfterWhiteSpace, [] { return tr("Allow preceding whitespace"); }}},
                                     &UserLanguage::linePlace, Qt::Vertical);
    place->setObjectName(QStringLiteral("line-comment-position"));
    grid->addWidget(place, 0, 0);
    grid->addWidget(tick([] { return tr("Allow folding of comments"); }, &UserLanguage::foldsComments), 0, 1, Qt::AlignTop);

    auto *line = new LanguageBox(m_parts, user_style::lineComment, [] { return tr("Comment line style"); });
    line->setObjectName(QStringLiteral("comment-line-style"));
    comment(line, [] { return tr("Open:"); }, language_fields::lineCommentOpen, "open");
    comment(line, [] { return tr("Continue character:"); }, language_fields::lineCommentContinue, "continue");
    comment(line, [] { return tr("Close:"); }, language_fields::lineCommentClose, "close");
    grid->addWidget(line, 1, 0);

    auto *block = new LanguageBox(m_parts, user_style::comment, [] { return tr("Comment style"); });
    block->setObjectName(QStringLiteral("comment-style"));
    comment(block, [] { return tr("Open:"); }, language_fields::commentOpen, "open");
    comment(block, [] { return tr("Close:"); }, language_fields::commentClose, "close");
    grid->addWidget(block, 1, 1, Qt::AlignTop);

    auto *number = new LanguageBox(m_parts, user_style::number, [] { return tr("Number style"); });
    number->setObjectName(QStringLiteral("number-style"));
    number->line([] { return tr("Prefix 1:"); }, List::Prefixes1)->setObjectName(QStringLiteral("prefix-1"));
    number->line([] { return tr("Extras 1:"); }, List::Extras1)->setObjectName(QStringLiteral("extras-1"));
    number->line([] { return tr("Suffix 1:"); }, List::Suffixes1)->setObjectName(QStringLiteral("suffix-1"));
    number->line([] { return tr("Range:"); }, List::Range)->setObjectName(QStringLiteral("range"));
    number->nextColumn();
    number->line([] { return tr("Prefix 2:"); }, List::Prefixes2)->setObjectName(QStringLiteral("prefix-2"));
    number->line([] { return tr("Extras 2:"); }, List::Extras2)->setObjectName(QStringLiteral("extras-2"));
    number->line([] { return tr("Suffix 2:"); }, List::Suffixes2)->setObjectName(QStringLiteral("suffix-2"));
    QGroupBox *separator = choice<Separator>([] { return tr("Decimal separator"); },
                                             {{Separator::Dot, [] { return tr("Dot"); }},
                                              {Separator::Comma, [] { return tr("Comma"); }},
                                              {Separator::Both, [] { return tr("Both"); }}},
                                             &UserLanguage::decimalSeparator, Qt::Horizontal);
    separator->setObjectName(QStringLiteral("decimal-separator"));
    number->addWide(separator);
    grid->addWidget(number, 2, 0, 1, columns);
    grid->setRowStretch(3, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    return page;
}

QWidget *LanguageTabs::operatorsAndDelimiters()
{
    auto *page = new QWidget;
    auto *grid = new QGridLayout(page);
    auto *operators = new LanguageBox(m_parts, user_style::operators, [] { return tr("Operators style"); });
    operators->setObjectName(QStringLiteral("operators-style"));
    operators->lines([] { return tr("Operators 1"); }, List::Operators1)->setObjectName(QStringLiteral("operators-1"));
    operators->lines([] { return tr("Operators 2 (separators required)"); }, List::Operators2)->setObjectName(QStringLiteral("operators-2"));
    grid->addWidget(operators, 0, 0, 1, columns);
    constexpr int fields = 3;  // of each delimiter
    for (int index = 0; index < UserLanguage::delimiters; ++index) {
        auto *box = new LanguageBox(m_parts, user_style::firstDelimiter + index, [index] { return tr("Delimiter %1 style").arg(index + 1); });
        box->setObjectName(QStringLiteral("delimiter-%1").arg(index + 1));
        const auto field = [box, index](std::function<QString()> label, int place, const char *name) {
            box->line(std::move(label), List::Delimiters, fields * index + place, language_fields::delimiterFields)->setObjectName(QLatin1String(name));
        };
        field([] { return tr("Open:"); }, 0, "open");
        field([] { return tr("Escape:"); }, 1, "escape");
        field([] { return tr("Close:"); }, 2, "close");
        constexpr int inColumn = UserLanguage::delimiters / columns;
        grid->addWidget(box, 1 + index % inColumn, index / inColumn);
    }
    grid->setRowStretch(1 + UserLanguage::delimiters / columns, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    return page;
}

} // namespace chrono_text
