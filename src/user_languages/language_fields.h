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

#include <QString>
#include <QStringList>

#include <vector>

// --- Version ------------------------------------------------------------
// language_fields.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

// The lists "Comments" and "Delimiters" hold several fields in one text: each entry has the number of its field in two digits before it.
namespace chrono_text::language_fields {

// The fields of the list of comments; those of a delimiter start at three times its index.
constexpr int lineCommentOpen = 0;
constexpr int lineCommentContinue = 1;
constexpr int lineCommentClose = 2;
constexpr int commentOpen = 3;
constexpr int commentClose = 4;
constexpr int commentFields = 5;
constexpr int delimiterFields = 24;

// The entries of a text; "((a b))" is one entry.
QStringList entriesIn(const QString &text);
// Of each field its entries, without the numbers.
std::vector<QStringList> fieldsIn(const QString &list, int count);
// What the user typed in each field, as one list.
QString listOf(const QStringList &fields);
// The texts of an entry: those of "((a b))", else the entry itself.
QStringList alternativesOf(const QString &entry);

} // namespace chrono_text::language_fields
