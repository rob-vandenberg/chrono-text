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

#include "documents/column_editor.h"

#include "documents/column_editing.h"
#include "documents/column_numbers.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QButtonGroup>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <vector>

// --- Version ------------------------------------------------------------
// column_editor.cpp 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.0.26: Initial release

namespace chrono_text {

namespace {

using column_numbers::Format;
using column_numbers::Leading;

const QString group = QStringLiteral("ColumnEditor/");

} // namespace

ColumnChoices keptColumnChoices(const QSettings *settings)
{
    if (settings == nullptr)
        return {};
    const auto value = [settings](const char *name) { return settings->value(group + QLatin1String(name)); };
    constexpr int lastLeading = 2;
    constexpr int lastFormat = 3;
    return {value("numbers").toBool(), value("initial").toString(), value("increase").toString(), value("repeat").toString(),
            std::clamp(value("leading").toInt(), 0, lastLeading), std::clamp(value("format").toInt(), 0, lastFormat), value("upperCase").toBool()};
}

void keepColumnChoices(QSettings &settings, const ColumnChoices &choices)
{
    settings.setValue(group + QStringLiteral("numbers"), choices.putsNumbers);
    settings.setValue(group + QStringLiteral("initial"), choices.initial);
    settings.setValue(group + QStringLiteral("increase"), choices.increase);
    settings.setValue(group + QStringLiteral("repeat"), choices.repeat);
    settings.setValue(group + QStringLiteral("leading"), choices.leading);
    settings.setValue(group + QStringLiteral("format"), choices.format);
    settings.setValue(group + QStringLiteral("upperCase"), choices.isUpperCase);
}

ColumnEditor::ColumnEditor(QSettings *settings, std::function<ScintillaEditBase *()> target, QWidget *parent)
    : FixedDialog(parent)
    , m_settings(settings)
    , m_target(std::move(target))
    , m_textMode(new QRadioButton(tr("&Text to Insert")))
    , m_numberMode(new QRadioButton(tr("&Number to Insert")))
    , m_text(new QLineEdit)
    , m_initial(new QLineEdit)
    , m_increase(new QLineEdit)
    , m_repeat(new QLineEdit)
    , m_leading(new QComboBox)
    , m_format(new QGroupBox(tr("Format")))
    , m_formats(new QButtonGroup(this))
    , m_letters(new QComboBox)
{
    setWindowTitle(tr("Column / Multi-Selection Editor"));
    setModal(false);
    m_textMode->setObjectName(QStringLiteral("textMode"));
    m_numberMode->setObjectName(QStringLiteral("numberMode"));
    m_text->setObjectName(QStringLiteral("text"));
    m_initial->setObjectName(QStringLiteral("initial"));
    m_increase->setObjectName(QStringLiteral("increase"));
    m_repeat->setObjectName(QStringLiteral("repeat"));
    m_leading->setObjectName(QStringLiteral("leading"));
    m_letters->setObjectName(QStringLiteral("letters"));
    m_leading->addItems({tr("None"), tr("Zeros"), tr("Spaces")});
    m_letters->addItems({QStringLiteral("a-f"), QStringLiteral("A-F")});

    auto *modes = new QButtonGroup(this);
    modes->addButton(m_textMode);
    modes->addButton(m_numberMode);

    const std::vector<std::pair<QString, Format>> formats{
        {tr("&Dec"), Format::Decimal}, {tr("&Hex"), Format::Hex}, {tr("&Oct"), Format::Octal}, {tr("&Bin"), Format::Binary}};
    auto *formatLayout = new QGridLayout(m_format);
    int column = 0;
    for (const auto &[text, format] : formats) {
        auto *button = new QRadioButton(text);
        button->setObjectName(text.mid(1).toLower());
        m_formats->addButton(button, static_cast<int>(format));
        formatLayout->addWidget(button, 0, column++);
    }
    formatLayout->addWidget(m_letters, 1, 1);

    auto *numbers = new QFormLayout;
    const auto addRow = [numbers](const QString &text, QWidget *field) {
        auto *label = new QLabel(text);
        label->setBuddy(field);
        numbers->addRow(label, field);
    };
    addRow(tr("&Initial number:"), m_initial);
    addRow(tr("Increase b&y:"), m_increase);
    addRow(tr("&Repeat:"), m_repeat);
    addRow(tr("&Leading:"), m_leading);
    numbers->addRow(m_format);

    auto *buttons = new QDialogButtonBox;
    QPushButton *ok = buttons->addButton(tr("OK"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    ok->setDefault(true);
    ok->setObjectName(QStringLiteral("ok"));
    connect(buttons, &QDialogButtonBox::accepted, this, &ColumnEditor::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ColumnEditor::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_textMode);
    layout->addWidget(m_text);
    layout->addWidget(m_numberMode);
    layout->addLayout(numbers);
    layout->addWidget(buttons);

    connect(m_textMode, &QRadioButton::toggled, this, &ColumnEditor::showChosen);
    connect(m_formats, &QButtonGroup::idToggled, this, &ColumnEditor::showChosen);
    load();
    showChosen();
}

QString ColumnEditor::balloonText() const
{
    return m_balloonText;
}

QLineEdit *ColumnEditor::balloonField() const
{
    return m_balloonField;
}

void ColumnEditor::showChosen()
{
    const bool text = m_textMode->isChecked();
    m_text->setEnabled(text);
    for (QWidget *field : std::initializer_list<QWidget *>{m_initial, m_increase, m_repeat, m_leading, m_format})
        field->setEnabled(!text);
    m_letters->setEnabled(!text && m_formats->checkedId() == static_cast<int>(Format::Hex));
}

void ColumnEditor::load()
{
    const ColumnChoices choices = keptColumnChoices(m_settings);
    (choices.putsNumbers ? m_numberMode : m_textMode)->setChecked(true);
    m_text->setText(m_settings == nullptr ? QString() : m_settings->value(group + QStringLiteral("text")).toString());
    m_initial->setText(choices.initial);
    m_increase->setText(choices.increase);
    m_repeat->setText(choices.repeat);
    m_leading->setCurrentIndex(choices.leading);
    m_formats->button(choices.format)->setChecked(true);
    m_letters->setCurrentIndex(choices.isUpperCase ? 1 : 0);
}

void ColumnEditor::save() const
{
    if (m_settings == nullptr)
        return;
    m_settings->setValue(group + QStringLiteral("text"), m_text->text());
    keepColumnChoices(*m_settings, {m_numberMode->isChecked(), m_initial->text(), m_increase->text(), m_repeat->text(), m_leading->currentIndex(),
                                    m_formats->checkedId(), m_letters->currentIndex() == 1});
}

void ColumnEditor::showBalloon(QLineEdit *field, const QString &text)
{
    m_balloonField = field;
    m_balloonText = text;
    const QString shown = QStringLiteral("<b>%1</b><br>%2").arg(column_numbers::invalidTitle().toHtmlEscaped(),
                                                                  text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>")));
    QToolTip::showText(field->mapToGlobal(QPoint(field->width() / 2, field->height())), shown, field);
    field->setFocus();
}

void ColumnEditor::accept()
{
    ScintillaEditBase *area = m_target ? m_target() : nullptr;
    if (m_textMode->isChecked()) {
        const QString text = m_text->text();
        if (area != nullptr)
            insertAtEachRow(area, [&text](int count) { return QStringList(count, text); });
    } else {
        column_numbers::Sequence sequence;
        sequence.format = static_cast<Format>(m_formats->checkedId());
        const std::vector<std::pair<QLineEdit *, unsigned long long *>> fields{
            {m_initial, &sequence.initial}, {m_increase, &sequence.increase}, {m_repeat, &sequence.repeat}};
        for (const auto &[field, into] : fields) {
            const auto number = column_numbers::read(field->text(), sequence.format);
            if (!number) {
                showBalloon(field, column_numbers::invalidText(field->text(), sequence.format));
                return;  // nothing is inserted, and the dialog stays open
            }
            *into = *number;
        }
        sequence.leading = static_cast<Leading>(m_leading->currentIndex());
        sequence.upperCase = m_letters->currentIndex() == 1;
        if (area != nullptr)
            insertAtEachRow(area, [&sequence](int count) { return column_numbers::numbers(sequence, count); });
    }
    m_balloonText.clear();
    m_balloonField = nullptr;
    save();
    FixedDialog::accept();
}

void ColumnEditor::insertAtEachRow(ScintillaEditBase *textArea, const std::function<QStringList(int count)> &textsFor)
{
    if (textArea->send(SCI_GETREADONLY) != 0)
        return;
    const auto count = static_cast<int>(textArea->send(SCI_GETSELECTIONS));
    if (count > 1 || textArea->send(SCI_SELECTIONISRECTANGLE) != 0) {
        // Numbered top to bottom, whatever order the selections were made in.
        std::vector<std::pair<Scintilla::sptr_t, int>> starts;
        for (int index = 0; index < count; ++index)
            starts.emplace_back(textArea->send(SCI_GETSELECTIONNSTART, static_cast<Scintilla::uptr_t>(index)), index);
        std::sort(starts.begin(), starts.end());
        const QStringList texts = textsFor(count);
        std::vector<QByteArray> byIndex(static_cast<std::size_t>(count));
        for (int row = 0; row < count; ++row)
            byIndex[static_cast<std::size_t>(starts[static_cast<std::size_t>(row)].second)] = texts.at(row).toUtf8();
        column_editing::replaceEachSelection(textArea, byIndex, true);
        return;
    }
    const auto main = static_cast<Scintilla::uptr_t>(textArea->send(SCI_GETMAINSELECTION));
    const auto caret = textArea->send(SCI_GETSELECTIONNCARET, main);
    const auto column = textArea->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(caret)) + textArea->send(SCI_GETSELECTIONNCARETVIRTUALSPACE, main);
    const auto firstLine = textArea->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret));
    const auto lastLine = textArea->send(SCI_GETLINECOUNT) - 1;
    const QStringList texts = textsFor(static_cast<int>(lastLine - firstLine + 1));
    textArea->send(SCI_BEGINUNDOACTION);
    for (auto line = firstLine; line <= lastLine; ++line) {
        const auto lineEnd = textArea->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(line));
        const auto endColumn = textArea->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(lineEnd));
        QByteArray inserted;
        Scintilla::sptr_t position;
        if (endColumn < column) {
            inserted = QByteArray(static_cast<qsizetype>(column - endColumn), ' ');
            position = lineEnd;
        } else {
            position = textArea->send(SCI_FINDCOLUMN, static_cast<Scintilla::uptr_t>(line), column);
        }
        inserted += texts.at(static_cast<qsizetype>(line - firstLine)).toUtf8();
        textArea->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(position), reinterpret_cast<Scintilla::sptr_t>(inserted.constData()));
    }
    textArea->send(SCI_ENDUNDOACTION);
    textArea->send(SCI_SETEMPTYSELECTION, static_cast<Scintilla::uptr_t>(textArea->send(SCI_FINDCOLUMN, static_cast<Scintilla::uptr_t>(firstLine), column)));
}

} // namespace chrono_text
