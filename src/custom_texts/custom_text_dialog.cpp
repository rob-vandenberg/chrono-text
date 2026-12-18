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

#include "custom_texts/custom_text_dialog.h"

#include "custom_texts/custom_texts.h"
#include "custom_texts/text_words.h"
#include "chrono/look/fixed_dialog.h"
#include "chrono_library.h"
#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"

#include <QCursor>
#include <QDialogButtonBox>
#include <QFocusEvent>
#include <QGridLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QTextDocument>
#include <QToolTip>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// custom_text_dialog.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.106: The rows with the keys are a part of their own
// v0.1.52: Initial release

namespace chrono_text {

namespace {

constexpr int edge = 12;
constexpr int betweenRows = 8;
constexpr int buttonSide = 24;
constexpr QSize fieldSize(440, 130);

// The words as links; the typed word is the address of its link.
QString links(const QList<text_words::Word> &all)
{
    QStringList made;
    for (const text_words::Word word : all) {
        const QString typed = text_words::typed(word).toHtmlEscaped();
        made.append(QStringLiteral("<a href=\"%1\">%1</a>").arg(typed));
    }
    return made.join(QStringLiteral("&nbsp; "));
}

} // namespace

QString TextField::text() const
{
    QString text = document()->toRawText();
    // Between two lines, and what Shift+Enter makes.
    return text.replace(QChar::ParagraphSeparator, QLatin1Char('\n')).replace(QChar::LineSeparator, QLatin1Char('\n'));
}

void TextField::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Backtab) {
        QPlainTextEdit::keyPressEvent(event);
        return;
    }
    setTabChangesFocus(true);
    focusNextPrevChild(false);
    setTabChangesFocus(false);
}

void WordLinks::focusInEvent(QFocusEvent *event)
{
    QLabel::focusInEvent(event);
    // Qt marks a word only at the next Tab; until then nothing would show where the keyboard is.
    if (event->reason() == Qt::TabFocusReason || event->reason() == Qt::ShortcutFocusReason)
        focusNextPrevChild(true);
    else if (event->reason() == Qt::BacktabFocusReason)
        focusNextPrevChild(false);
}

CustomTextDialog::CustomTextDialog(CShortcutProgram &program, const QString &id, const QString &text, const CRegionalFormats &regionalFormats, QWidget *parent)
    : QDialog(parent)
    , m_regionalFormats(regionalFormats)
    , m_field(new TextField)
    , m_keyRows(new KeyRows(program, id, [this] { return m_field->document()->isEmpty() ? windowTitle() : CustomTexts::name(this->text()); }))
{
    m_field->setObjectName(QStringLiteral("text"));
    QFont font;
    font.setFamilies({QStringLiteral("Noto Sans Mono")});
    font.setResolveMask(QFont::FamiliesResolved);  // its size follows the program's font and scaling
    m_field->setFont(font);
    m_field->setPlainText(text);
    m_field->moveCursor(QTextCursor::End);
    setScaledMinimumWidth(m_field, fieldSize.width());
    setScaledMinimumHeight(m_field, fieldSize.height());

    auto *grid = new QGridLayout;
    auto *variablesName = new QLabel;
    auto *positionsName = new QLabel;
    auto *keysName = new QLabel;
    m_variables = words(QStringLiteral("variables"), links(text_words::variables()));
    m_positions = words(QStringLiteral("positions"), links(text_words::positions()));
    variablesName->setBuddy(m_variables);
    positionsName->setBuddy(m_positions);
    keysName->setBuddy(m_keyRows->addButton());
    setScaledMinimumHeight(keysName, buttonSide);  // level with the first key
    grid->addWidget(variablesName, 0, 0, Qt::AlignTop);
    grid->addWidget(m_variables, 0, 1);
    grid->addWidget(positionsName, 1, 0, Qt::AlignTop);
    grid->addWidget(m_positions, 1, 1);
    grid->addWidget(keysName, 2, 0, Qt::AlignTop);
    grid->addWidget(m_keyRows, 2, 1, Qt::AlignLeft);
    grid->setColumnStretch(1, 1);
    connect(m_keyRows, &KeyRows::shown, this, &CustomTextDialog::orderForTab);

    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(QString(), QDialogButtonBox::AcceptRole);
    m_cancel = buttons->addButton(QString(), QDialogButtonBox::RejectRole);
    m_ok->setDefault(true);
    m_ok->setObjectName(QStringLiteral("ok"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_field, &QPlainTextEdit::textChanged, this, [this] { m_ok->setEnabled(!m_field->document()->isEmpty()); });
    m_ok->setEnabled(!m_field->document()->isEmpty());

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_field, 1);
    layout->addLayout(grid);
    layout->addWidget(buttons);
    setScaledMargins(layout, QMargins(edge, edge, edge, edge));
    setScaledSpacing(layout, betweenRows);
    setScaledSpacing(grid, betweenRows);
    showTranslated(this, [this, variablesName, positionsName, keysName] {
        setWindowTitle(tr("Custom text"));
        variablesName->setText(tr("&Variables:"));
        positionsName->setText(tr("&Positions:"));
        keysName->setText(tr("&Keys:"));
        m_ok->setText(tr("&OK"));
        m_cancel->setText(tr("&Cancel"));
        m_keyRows->showKeys();
    });
}

WordLinks *CustomTextDialog::words(const QString &name, const QString &list)
{
    auto *label = new WordLinks(list);
    label->setObjectName(name);
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    label->setFocusPolicy(Qt::TabFocus);  // a click leaves the focus in the field
    connect(label, &QLabel::linkActivated, this, &CustomTextDialog::insertWord);
    connect(label, &QLabel::linkHovered, this, &CustomTextDialog::showHelp);
    return label;
}

void CustomTextDialog::insertWord(const QString &typed)
{
    m_field->insertPlainText(typed);
    m_field->ensureCursorVisible();
    m_field->setFocus();
}

void CustomTextDialog::showHelp(const QString &typed)
{
    for (const QList<text_words::Word> &all : {text_words::variables(), text_words::positions()}) {
        for (const text_words::Word word : all) {
            if (text_words::typed(word) == typed) {
                QToolTip::showText(QCursor::pos(), text_words::help(word, m_regionalFormats), this);
                return;
            }
        }
    }
    QToolTip::hideText();
}

// Tab follows the window from top to bottom.
void CustomTextDialog::orderForTab()
{
    setTabOrder(m_field, m_variables);
    setTabOrder(m_variables, m_positions);
    setTabOrder(m_keyRows->orderAfter(m_positions), m_ok);
    setTabOrder(m_ok, m_cancel);
}

void CustomTextDialog::showEvent(QShowEvent *event)
{
    if (!event->spontaneous()) {
        // As high as the words need at this width; adjustSize() would stay below it on a small screen.
        const int width = sizeHint().width();
        resize(width, layout()->totalHeightForWidth(width));
        centreOnMainWindow(this);
        m_field->setFocus();
    }
    QDialog::showEvent(event);
}

} // namespace chrono_text
