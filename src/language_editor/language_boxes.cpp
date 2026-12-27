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


#include "language_editor/language_boxes.h"

#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "user_languages/language_fields.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// language_boxes.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

constexpr int betweenRows = 6;
constexpr int leastField = 90;       // wide, at 100%
constexpr int leastLinesHeight = 46;  // two lines

QString textOf(const UserLanguage &language, UserLanguage::List list, int field, int count)
{
    if (field < 0)
        return language.lists[list];
    return language_fields::fieldsIn(language.lists[list], count)[static_cast<std::size_t>(field)].join(QLatin1Char(' '));
}

} // namespace

LanguageBox::LanguageBox(LanguageBoxParts &parts, int part, std::function<QString()> title)
    : m_parts(parts)
    , m_styler(new QPushButton)
    , m_head(new QHBoxLayout)
    , m_grid(new QGridLayout)
{
    // Styler stands beside the fields; with something in the head, it stands there.
    m_columns = new QHBoxLayout(this);
    auto *rows = new QVBoxLayout;
    setScaledSpacing(rows, betweenRows);
    m_grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(m_grid, betweenRows);
    rows->addLayout(m_head);
    rows->addLayout(m_grid, 1);
    m_columns->addLayout(rows, 1);
    m_columns->addWidget(m_styler, 0, Qt::AlignTop | Qt::AlignRight);
    m_styler->setAutoDefault(false);
    connect(m_styler, &QPushButton::clicked, this, [this, part] { m_parts.chooseStyle(part, this->title()); });
    showTranslated(this, [this, title] {
        setTitle(title());
        m_styler->setText(tr("Styler"));
        m_styler->setAccessibleName(QStringLiteral("%1: %2").arg(title(), tr("Styler")));
    });
}

void LanguageBox::place(QWidget *field, std::function<QString()> label, bool isHigh)
{
    auto *name = new QLabel;
    name->setBuddy(field);
    m_grid->addWidget(name, m_row, 2 * m_column, isHigh ? Qt::AlignTop : Qt::AlignVCenter);
    m_grid->addWidget(field, m_row, 2 * m_column + 1);
    m_grid->setColumnStretch(2 * m_column + 1, 1);
    if (isHigh)
        m_grid->setRowStretch(m_row, 1);
    ++m_row;
    showTranslated(name, [name, field, label] {
        name->setText(label());
        name->setVisible(!label().isEmpty());
        QString spoken = label();
        field->setAccessibleName(spoken.remove(QLatin1Char(':')));
    });
}

QLineEdit *LanguageBox::line(std::function<QString()> label, UserLanguage::List list, int field, int count)
{
    auto *edit = new QLineEdit;
    setScaledMinimumWidth(edit, leastField);
    place(edit, std::move(label), false);
    connect(edit, &QLineEdit::textEdited, this, [this, list, field](const QString &text) {
        QString whole = text;
        if (field >= 0) {
            m_parts.texts[list][field] = text;
            whole = language_fields::listOf(m_parts.texts[list]);
        }
        m_parts.change([&](UserLanguage &language) { language.lists[list] = whole; });
    });
    m_parts.showers.push_back([this, edit, list, field, count](const UserLanguage &language) {
        edit->setText(textOf(language, list, field, count));
        if (field < 0)
            return;
        QStringList &texts = m_parts.texts[list];
        texts.resize(count);
        texts[field] = edit->text();
    });
    return edit;
}

QPlainTextEdit *LanguageBox::lines(std::function<QString()> label, UserLanguage::List list)
{
    auto *edit = new QPlainTextEdit;
    edit->setTabChangesFocus(true);
    setScaledMinimumWidth(edit, leastField);
    setScaledMinimumHeight(edit, leastLinesHeight);
    place(edit, std::move(label), true);
    connect(edit, &QPlainTextEdit::textChanged, this, [this, edit, list] {
        m_parts.change([&](UserLanguage &language) { language.lists[list] = edit->toPlainText(); });
    });
    m_parts.showers.push_back([edit, list](const UserLanguage &language) {
        const QSignalBlocker quiet(edit);
        edit->setPlainText(language.lists[list]);
    });
    return edit;
}

void LanguageBox::nextColumn()
{
    ++m_column;
    m_row = 0;
}

void LanguageBox::addWide(QWidget *widget)
{
    m_grid->addWidget(widget, m_grid->rowCount(), 0, 1, -1);
}

void LanguageBox::addToHead(QWidget *widget)
{
    m_columns->removeWidget(m_styler);
    m_head->addWidget(widget);
    m_head->addStretch(1);
    m_head->addWidget(m_styler);
}

} // namespace chrono_text
