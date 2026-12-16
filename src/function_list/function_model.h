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

#pragma once

#include "function_list/function_search.h"

#include <QAbstractItemModel>
#include <QIcon>

#include <vector>

// --- Version ------------------------------------------------------------
// function_model.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

// The tree of Function List: the file, under it the classes with their functions, then the functions without a class. A model of its own,
// because a text can have hundreds of thousands of functions.
class FunctionModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    using QAbstractItemModel::QAbstractItemModel;

    void setFileName(const QString &name);
    void setFunctions(FunctionsFound found);
    // Which functions show and how: those that contain `wanted`, capitals not counting; A to Z, or as in the text.
    void arrange(const QString &wanted, bool isSorted);
    void setIcons(const QIcon &file, const QIcon &group, const QIcon &function);

    // The text changed: the places behind it move along.
    void moveBehind(text_search::Position place, text_search::Position length);

    // Where the function of a row is; -1 for another row.
    text_search::Position placeOf(const QModelIndex &row) const;
    // The last function that begins at `place` or before it; none when there is none, or when it doesn't show.
    QModelIndex rowAt(text_search::Position place) const;
    // The name of a class; empty for another row.
    QString classOf(const QModelIndex &row) const;
    bool isEmpty() const { return m_found.all.empty(); }

    QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &) const override { return 1; }
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

private:
    struct Group {
        QString name;
        std::vector<int> functions;  // places in m_found.all
    };
    struct Spot {
        int group = -1;  // -1: without a class
        int row = -1;    // -1: doesn't show
    };

    int functionOf(const QModelIndex &row) const;  // -1: the row is none
    text_search::Position placeOf(std::size_t function) const;
    // The first function that begins at `place` or behind it.
    std::size_t firstAt(text_search::Position place) const;

    QString m_fileName;
    FunctionsFound m_found;
    // From this function on every place is this much further than it says: so typing moves one number, not a hundred thousand.
    std::size_t m_movedFrom = 0;
    text_search::Position m_movedBy = 0;
    std::vector<Group> m_groups;
    std::vector<int> m_free;
    std::vector<Spot> m_spots;  // of every function
    QIcon m_fileIcon;
    QIcon m_groupIcon;
    QIcon m_functionIcon;
};

} // namespace chrono_text
