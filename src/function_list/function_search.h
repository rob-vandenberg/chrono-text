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

#include "function_list/function_finder.h"

#include <QObject>
#include <QThreadPool>

#include <atomic>
#include <map>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// function_search.h 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

// What was found in a text, ready to be shown.
struct FunctionsFound {
    enum class Problem { None, NoDefinition, TakesTooLong };

    Problem problem = Problem::None;
    std::vector<FoundFunction> all;  // in the order of the text
    std::vector<int> byName;         // their places in `all`, A to Z
};

// Finds functions in the background, one text at a time: a new one takes the place of the one before it.
class FunctionSearch : public QObject
{
    Q_OBJECT

public:
    explicit FunctionSearch(QObject *parent = nullptr);
    ~FunctionSearch() override;

    void start(const QByteArray &text, const QString &language);
    void stop();
    bool isRunning() const { return m_isUnwanted != nullptr; }
    // Reads the definition files again: the user can have changed one.
    void forgetDefinitions();
    // After this many milliseconds it stops.
    void setPatience(int milliseconds) { m_patience = milliseconds; }

signals:
    void finished(const chrono_text::FunctionsFound &found);

private:
    using Finders = std::map<QString, std::shared_ptr<const FunctionFinder>>;  // null: there is no definition

    static FunctionsFound search(Finders &finders, const QByteArray &text, const QString &language, int patience, const std::atomic_bool &isUnwanted);

    int m_patience;
    std::shared_ptr<std::atomic_bool> m_isUnwanted;  // of the search that runs or waits
    std::shared_ptr<Finders> m_finders;              // only used in the background, by one search at a time
    QThreadPool m_pool;
};

} // namespace chrono_text
