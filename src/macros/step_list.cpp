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

#include "step_list.h"

#include "replace_texts_window.h"

#include <QGridLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <limits>
#include <utility>
// --- Version ------------------------------------------------------------
// step_list.cpp 0.2.110

// --- Version history ----------------------------------------------------
// v0.2.110: Its buttons share their column with one above them
// v0.2.109: The texts of searches and replacements
// v0.2.108: Initial release

namespace chrono_text {

namespace {

constexpr int textRole = Qt::UserRole;

bool replaces(const MacroStep &step)
{
    return step.search && step.search->replaces();
}

// Of a typed text and of a search; none of a step without one.
QString textOf(const MacroStep &step)
{
    if (!step.search)
        return step.text;
    return step.search->isOfMarks() ? QString() : step.search->options.text;
}

// Shows the sentence of a step, and edits only the text in it.
class StepText : public QStyledItemDelegate
{
public:
    StepText(std::function<void(int row, const QString &text)> change, QObject *parent)
        : QStyledItemDelegate(parent)
        , m_change(std::move(change))
    {
    }

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        auto *field = new QLineEdit(parent);
        field->setMaxLength(std::numeric_limits<int>::max());
        return field;
    }
    // A line of the list is lower than a field.
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const override
    {
        const int height = std::max(editor->sizeHint().height(), option.rect.height());
        const QRect space = editor->parentWidget()->rect();
        const int top = std::clamp(option.rect.center().y() - height / 2, 0, std::max(0, space.height() - height));
        editor->setGeometry(0, top, space.width(), height);
    }
    void setEditorData(QWidget *editor, const QModelIndex &index) const override { static_cast<QLineEdit *>(editor)->setText(index.data(textRole).toString()); }
    void setModelData(QWidget *editor, QAbstractItemModel *, const QModelIndex &index) const override { m_change(index.row(), static_cast<QLineEdit *>(editor)->text()); }

private:
    std::function<void(int row, const QString &text)> m_change;
};

enum Row { FieldRow, HeadingRow, StepsRow };

} // namespace

StepList::StepList(const KeyboardCommands &commands, QWidget *parent)
    : QWidget(parent)
    , m_names(commands)
    , m_list(new QListWidget)
    , m_grid(new QGridLayout(this))
{
    m_list->setObjectName(QStringLiteral("steps"));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);  // a long step ends in dots, and its hint has it whole
    m_list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_list->setItemDelegate(new StepText([this](int row, const QString &text) { changeText(row, text); }, m_list));
    auto *buttons = new QVBoxLayout;
    const auto add = [buttons](const QString &text, const char *name) {
        auto *button = new QPushButton(text);
        button->setObjectName(QLatin1String(name));
        button->setAutoDefault(false);
        buttons->addWidget(button);
        return button;
    };
    m_change = add(tr("Change &Text"), "changeStep");
    m_up = add(tr("Move &Up"), "stepUp");
    m_down = add(tr("Move &Down"), "stepDown");
    m_delete = add(tr("D&elete Step"), "deleteStep");
    buttons->addStretch(1);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setColumnStretch(0, 1);
    m_grid->setRowStretch(StepsRow, 1);
    m_grid->addWidget(m_list, StepsRow, 0);
    m_grid->addLayout(buttons, StepsRow, 1);
    connect(m_change, &QPushButton::clicked, this, &StepList::changeStep);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &StepList::changeStep);
    connect(new QShortcut(Qt::Key_F2, m_list, nullptr, nullptr, Qt::WidgetShortcut), &QShortcut::activated, this, &StepList::changeStep);
    connect(m_up, &QPushButton::clicked, this, [this] { move(-1); });
    connect(m_down, &QPushButton::clicked, this, [this] { move(1); });
    connect(m_delete, &QPushButton::clicked, this, &StepList::removeStep);
    connect(new QShortcut(QKeySequence::Delete, m_list, nullptr, nullptr, Qt::WidgetShortcut), &QShortcut::activated, this, &StepList::removeStep);
    connect(m_list, &QListWidget::currentRowChanged, this, &StepList::showUsable);
    setFocusProxy(m_list);
    showUsable();
}

void StepList::addAbove(QLayout *field, QPushButton *button, QWidget *heading)
{
    m_grid->addLayout(field, FieldRow, 0);
    m_grid->addWidget(button, FieldRow, 1);
    m_grid->addWidget(heading, HeadingRow, 0);
}

void StepList::setSteps(const MacroSteps &steps)
{
    m_steps = steps;
    {
        const QSignalBlocker quiet(m_list);
        m_list->clear();
        for (int row = 0; row < steps.size(); ++row) {
            auto *item = new QListWidgetItem(m_list);
            item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsEditable);
            showStep(row);
        }
    }
    m_list->setCurrentRow(steps.isEmpty() ? -1 : 0);
    showUsable();
}

void StepList::showStep(int row)
{
    const QString name = m_names.of(m_steps[row]);
    QListWidgetItem *item = m_list->item(row);
    item->setText(name);
    item->setToolTip(name.toHtmlEscaped());
    item->setData(textRole, textOf(m_steps[row]));
}

void StepList::changeStep()
{
    const int row = m_list->currentRow();
    if (row < 0 || textOf(m_steps[row]).isEmpty())
        return;
    if (!replaces(m_steps[row])) {
        m_list->setFocus();
        m_list->editItem(m_list->currentItem());
        return;
    }
    ReplaceTextsWindow window(*m_steps[row].search, this);
    if (window.exec() == QDialog::Accepted)
        replaceStep(row, MacroStep::ofSearch(window.step()));
}

void StepList::changeText(int row, const QString &text)
{
    // A step without a text does nothing: Delete Step is there for that.
    if (row >= m_steps.size() || text.isEmpty())
        return;
    MacroStep step = m_steps[row];
    (step.search ? step.search->options.text : step.text) = text;
    replaceStep(row, step);
}

void StepList::replaceStep(int row, const MacroStep &step)
{
    if (step == m_steps[row])
        return;
    m_steps[row] = step;
    showStep(row);
    emit changed(m_steps);
}

void StepList::move(int by)
{
    const int from = m_list->currentRow();
    const int to = from + by;
    if (from < 0 || to < 0 || to >= m_steps.size())
        return;
    m_steps.move(from, to);
    m_list->insertItem(to, m_list->takeItem(from));
    m_list->setCurrentRow(to);
    showUsable();
    emit changed(m_steps);
}

void StepList::removeStep()
{
    const int row = m_list->currentRow();
    if (row < 0 || m_steps.size() < 2)
        return;
    m_steps.removeAt(row);
    {
        const QSignalBlocker quiet(m_list);  // it chooses another row before this one is gone
        delete m_list->takeItem(row);
    }
    showUsable();
    emit changed(m_steps);
}

void StepList::showUsable()
{
    const int row = m_list->currentRow();
    m_change->setEnabled(row >= 0 && !textOf(m_steps[row]).isEmpty());
    m_up->setEnabled(row > 0);
    m_down->setEnabled(row >= 0 && row + 1 < m_steps.size());
    m_delete->setEnabled(row >= 0 && m_steps.size() > 1);  // a macro has a step: the whole macro has its own button
}

} // namespace chrono_text
