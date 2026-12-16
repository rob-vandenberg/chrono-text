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

#include <QRegularExpression>
#include <QString>

#include <vector>

// --- Version ------------------------------------------------------------
// file_filters.h 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Initial release

namespace chrono_text {

// Which files and folders are searched: names with * and ?, separated by spaces or semicolons. "!" in front leaves files
// out, "!/build" that folder at the top and "!+/build" at any depth. Capitals don't count. Without a name that takes files,
// every other file is taken.
class FileFilters
{
public:
    explicit FileFilters(const QString &filters = {});

    bool takesFile(const QString &name) const;
    // `path` from the folder that is searched, without a slash in front.
    bool leavesOutFolder(const QString &path) const;

private:
    std::vector<QRegularExpression> m_taken;
    std::vector<QRegularExpression> m_leftOut;
    std::vector<QRegularExpression> m_foldersLeftOut;
};

} // namespace chrono_text
