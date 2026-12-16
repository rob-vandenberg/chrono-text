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

#include "documents/file_window_choices.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QLineEdit>

#include <vector>
// --- Version ------------------------------------------------------------
// file_window_choices.cpp 0.2.108

// --- Version history ----------------------------------------------------
// v0.2.108: Initial release

namespace chrono_text {

namespace {

// Qt's window has the folder in the first row, the list of files in the second, and the name and the type in those under it.
constexpr int choicesRow = 2;
constexpr int fieldsColumn = 1;
const QString choicesName = QStringLiteral("choices");

// Makes an empty row above the name.
QVBoxLayout *makeRoom(QFileDialog &dialog, QGridLayout &grid)
{
    struct Place {
        QLayoutItem *item;
        int row, column, rows, columns;
    };
    std::vector<Place> below;
    for (int index = grid.count() - 1; index >= 0; --index) {
        Place place{};
        grid.getItemPosition(index, &place.row, &place.column, &place.rows, &place.columns);
        if (place.row >= choicesRow) {
            place.item = grid.takeAt(index);
            below.push_back(place);
        }
    }
    for (const Place &place : below)
        grid.addItem(place.item, place.row + 1, place.column, place.rows, place.columns, place.item->alignment());
    auto *choices = new QWidget(&dialog);
    choices->setObjectName(choicesName);
    auto *rows = new QVBoxLayout(choices);
    rows->setContentsMargins(0, 0, 0, 0);
    grid.addWidget(choices, choicesRow, fieldsColumn, 1, grid.columnCount() - fieldsColumn);
    return rows;
}

} // namespace

void addChoice(QFileDialog &dialog, QCheckBox *box)
{
    auto *choices = dialog.findChild<QWidget *>(choicesName, Qt::FindDirectChildrenOnly);
    QLayout *rows = choices != nullptr ? choices->layout() : nullptr;
    if (rows == nullptr) {
        auto *grid = qobject_cast<QGridLayout *>(dialog.layout());
        if (grid == nullptr)
            return;
        rows = makeRoom(dialog, *grid);
    }
    QWidget *before = rows->isEmpty() ? nullptr : rows->itemAt(rows->count() - 1)->widget();
    rows->addWidget(box);
    // The Tab key goes from the list to the choices, and then to the name.
    if (before != nullptr)
        QWidget::setTabOrder(before, box);
    if (auto *name = dialog.findChild<QLineEdit *>(QStringLiteral("fileNameEdit")))
        QWidget::setTabOrder(box, name);
}

} // namespace chrono_text
