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

#include "function_list/function_search.h"

#include <QCollator>

#include <algorithm>
#include <numeric>

// --- Version ------------------------------------------------------------
// function_search.cpp 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

namespace chrono_text {

namespace {

constexpr int longestSearch = 30'000;  // milliseconds

} // namespace

FunctionSearch::FunctionSearch(QObject *parent)
    : QObject(parent)
    , m_patience(longestSearch)
    , m_finders(std::make_shared<Finders>())
{
    m_pool.setMaxThreadCount(1);
}

FunctionSearch::~FunctionSearch()
{
    stop();
    m_pool.waitForDone();  // within a millisecond or so
}

void FunctionSearch::stop()
{
    if (m_isUnwanted != nullptr)
        *m_isUnwanted = true;
    m_isUnwanted.reset();
}

void FunctionSearch::forgetDefinitions()
{
    stop();
    m_finders = std::make_shared<Finders>();
}

void FunctionSearch::start(const QByteArray &text, const QString &language)
{
    stop();
    m_isUnwanted = std::make_shared<std::atomic_bool>(false);
    m_pool.start([this, text, language, finders = m_finders, patience = m_patience, isUnwanted = m_isUnwanted] {
        if (*isUnwanted)
            return;
        FunctionsFound found = search(*finders, text, language, patience, *isUnwanted);
        if (*isUnwanted)
            return;
        QMetaObject::invokeMethod(this, [this, found = std::move(found), isUnwanted] {
            if (*isUnwanted)
                return;
            m_isUnwanted.reset();
            emit finished(found);
        }, Qt::QueuedConnection);
    });
}

FunctionsFound FunctionSearch::search(Finders &finders, const QByteArray &text, const QString &language, int patience, const std::atomic_bool &isUnwanted)
{
    FunctionsFound found;
    auto known = finders.find(language);
    if (known == finders.end()) {
        const auto definition = FunctionDefinition::ofLanguage(language);
        known = finders.emplace(language, definition.has_value() ? std::make_shared<const FunctionFinder>(*definition) : nullptr).first;
    }
    if (known->second == nullptr) {
        found.problem = FunctionsFound::Problem::NoDefinition;
        return found;
    }
    try {
        found.all = known->second->find(text, QDeadlineTimer(patience), &isUnwanted);
    } catch (const text_search::TakesTooLong &) {
        found.problem = FunctionsFound::Problem::TakesTooLong;
        return found;
    }
    QCollator order;
    order.setCaseSensitivity(Qt::CaseInsensitive);
    order.setNumericMode(true);  // 2 before 10
    std::vector<QCollatorSortKey> keys;
    keys.reserve(found.all.size());
    for (const FoundFunction &each : found.all)
        keys.push_back(order.sortKey(each.name));
    found.byName.resize(found.all.size());
    std::iota(found.byName.begin(), found.byName.end(), 0);
    std::stable_sort(found.byName.begin(), found.byName.end(), [&keys](int one, int other) {
        return keys[static_cast<std::size_t>(one)].compare(keys[static_cast<std::size_t>(other)]) < 0;
    });
    return found;
}

} // namespace chrono_text
