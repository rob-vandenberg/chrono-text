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

#include "function_list/function_model.h"

#include <QCollator>
#include <QHash>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// function_model.cpp 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

namespace {

// What the internal number of a row says: the file, something right under it, or a function in the class with the rest of the number.
constexpr quintptr fileLevel = 0;
constexpr quintptr topLevel = 1;
constexpr quintptr firstGroup = 2;

std::size_t at(int place)
{
    return static_cast<std::size_t>(place);
}

} // namespace

void FunctionModel::setFileName(const QString &name)
{
    if (std::exchange(m_fileName, name) != name)
        emit dataChanged(index(0, 0), index(0, 0));
}

void FunctionModel::setIcons(const QIcon &file, const QIcon &group, const QIcon &function)
{
    m_fileIcon = file;
    m_groupIcon = group;
    m_functionIcon = function;
}

void FunctionModel::setFunctions(FunctionsFound found)
{
    beginResetModel();
    m_found = std::move(found);
    m_movedFrom = 0;
    m_movedBy = 0;
    m_groups.clear();
    m_free.clear();
    m_spots.assign(m_found.all.size(), {});
    endResetModel();
}

void FunctionModel::arrange(const QString &wanted, bool isSorted)
{
    beginResetModel();
    m_groups.clear();
    m_free.clear();
    m_spots.assign(m_found.all.size(), {});
    QHash<QString, int> groups;
    for (int number = 0; at(number) < m_found.all.size(); ++number) {
        const int function = isSorted ? m_found.byName[at(number)] : number;
        const FoundFunction &each = m_found.all[at(function)];
        if (!wanted.isEmpty() && !each.name.contains(wanted, Qt::CaseInsensitive))
            continue;
        if (each.className.isEmpty()) {
            m_free.push_back(function);
            continue;
        }
        auto group = groups.constFind(each.className);
        if (group == groups.constEnd()) {
            group = groups.insert(each.className, static_cast<int>(m_groups.size()));
            m_groups.push_back({each.className, {}});
        }
        m_groups[at(*group)].functions.push_back(function);
    }
    if (isSorted) {
        QCollator order;
        order.setCaseSensitivity(Qt::CaseInsensitive);
        order.setNumericMode(true);
        std::stable_sort(m_groups.begin(), m_groups.end(), [&order](const Group &one, const Group &other) { return order.compare(one.name, other.name) < 0; });
    }
    for (int group = 0; at(group) < m_groups.size(); ++group) {
        for (int row = 0; at(row) < m_groups[at(group)].functions.size(); ++row)
            m_spots[at(m_groups[at(group)].functions[at(row)])] = {group, row};
    }
    for (int row = 0; at(row) < m_free.size(); ++row)
        m_spots[at(m_free[at(row)])] = {-1, static_cast<int>(m_groups.size()) + row};
    endResetModel();
}

void FunctionModel::moveBehind(text_search::Position place, text_search::Position length)
{
    std::vector<FoundFunction> &all = m_found.all;
    const std::size_t first = firstAt(place);
    // The step moves along to the first one behind the change.
    for (; m_movedFrom < first; ++m_movedFrom)
        all[m_movedFrom].place += m_movedBy;
    for (; m_movedFrom > first; --m_movedFrom)
        all[m_movedFrom - 1].place -= m_movedBy;
    m_movedBy += length;
    // What was in a piece that went now stands where that piece was.
    for (std::size_t each = first; each < all.size() && placeOf(each) < place; ++each)
        all[each].place = place - m_movedBy;
}

text_search::Position FunctionModel::placeOf(std::size_t function) const
{
    return m_found.all[function].place + (function < m_movedFrom ? 0 : m_movedBy);
}

std::size_t FunctionModel::firstAt(text_search::Position place) const
{
    std::size_t from = 0;
    for (std::size_t count = m_found.all.size(); count > 0;) {
        const std::size_t half = count / 2;
        if (placeOf(from + half) < place) {
            from += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return from;
}

int FunctionModel::functionOf(const QModelIndex &row) const
{
    if (!row.isValid() || row.internalId() == fileLevel)
        return -1;
    if (row.internalId() == topLevel)
        return at(row.row()) < m_groups.size() ? -1 : m_free[at(row.row()) - m_groups.size()];
    return m_groups[row.internalId() - firstGroup].functions[at(row.row())];
}

text_search::Position FunctionModel::placeOf(const QModelIndex &row) const
{
    const int function = functionOf(row);
    return function < 0 ? -1 : placeOf(at(function));
}

QString FunctionModel::classOf(const QModelIndex &row) const
{
    return row.isValid() && row.internalId() == topLevel && at(row.row()) < m_groups.size() ? m_groups[at(row.row())].name : QString();
}

QModelIndex FunctionModel::rowAt(text_search::Position place) const
{
    const std::size_t behind = firstAt(place + 1);
    if (behind == 0)
        return {};
    const Spot &spot = m_spots[behind - 1];
    if (spot.row < 0)
        return {};
    return createIndex(spot.row, 0, spot.group < 0 ? topLevel : firstGroup + static_cast<quintptr>(spot.group));
}

QModelIndex FunctionModel::index(int row, int column, const QModelIndex &parent) const
{
    if (column != 0 || row < 0 || row >= rowCount(parent))
        return {};
    if (!parent.isValid())
        return createIndex(row, 0, fileLevel);
    return createIndex(row, 0, parent.internalId() == fileLevel ? topLevel : firstGroup + static_cast<quintptr>(parent.row()));
}

QModelIndex FunctionModel::parent(const QModelIndex &child) const
{
    if (!child.isValid() || child.internalId() == fileLevel)
        return {};
    if (child.internalId() == topLevel)
        return createIndex(0, 0, fileLevel);
    return createIndex(static_cast<int>(child.internalId() - firstGroup), 0, topLevel);
}

int FunctionModel::rowCount(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return 1;
    if (parent.internalId() == fileLevel)
        return static_cast<int>(m_groups.size() + m_free.size());
    return parent.internalId() == topLevel && at(parent.row()) < m_groups.size() ? static_cast<int>(m_groups[at(parent.row())].functions.size()) : 0;
}

QVariant FunctionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || (role != Qt::DisplayRole && role != Qt::DecorationRole))
        return {};
    const int function = functionOf(index);
    if (role == Qt::DecorationRole)
        return index.internalId() == fileLevel ? m_fileIcon : function < 0 ? m_groupIcon : m_functionIcon;
    return index.internalId() == fileLevel ? m_fileName : function < 0 ? classOf(index) : m_found.all[at(function)].name;
}

} // namespace chrono_text
