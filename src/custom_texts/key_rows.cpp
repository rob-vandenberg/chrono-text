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

#include "custom_texts/key_rows.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/pages/c_key_question.h"

#include <QGridLayout>
#include <QLabel>
#include <QPushButton>

#include <utility>

// --- Version ------------------------------------------------------------
// key_rows.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.119: Can start with a key that was offered
// v0.2.110: An action with one key
// v0.2.108: Can show the keys of another action
// v0.2.106: Initial release

namespace chrono_text {

namespace {

constexpr int betweenColumns = 6;
constexpr int buttonSide = 24;

} // namespace

KeyRows::KeyRows(CShortcutProgram &program, const QString &id, std::function<QString()> name, QWidget *parent)
    : QWidget(parent)
    , m_program(program)
    , m_id(id)
    , m_name(std::move(name))
    , m_keys({{id, program.keys(id)}})
    , m_rows(new QGridLayout(this))
    , m_addKey(new QPushButton(QStringLiteral("+")))
{
    m_rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(m_rows, betweenColumns);
    m_addKey->setObjectName(QStringLiteral("addKey"));
    m_addKey->setAutoDefault(false);
    connect(m_addKey, &QPushButton::clicked, this, &KeyRows::askKey);
}

void KeyRows::askKey()
{
    CKeyboardShortcutsSection::askKey(m_program, {m_id, {}, m_name()}, m_keys, window());
    showKeys();
    m_addKey->setFocus();
}

void KeyRows::showKeys()
{
    for (QWidget *each : std::as_const(m_shownKeys)) {
        // Later: a button may be handling its own click.
        m_rows->removeWidget(each);
        each->hide();
        each->deleteLater();
    }
    m_shownKeys.clear();
    const QList<QKeySequence> keys = m_keys.value(m_id);
    for (int row = 0; row < keys.size(); ++row) {
        auto *key = new QLabel(CKeyQuestion::text(keys[row]));
        auto *remove = new QPushButton(QStringLiteral("\u00d7"));
        remove->setAutoDefault(false);
        setScaledFixedSize(remove, QSize(buttonSide, buttonSide));
        m_rows->addWidget(key, row, 0);
        m_rows->addWidget(remove, row, 1);
        connect(remove, &QPushButton::clicked, this, [this, row] {
            m_keys[m_id].removeAt(row);
            showKeys();
            m_addKey->setFocus();
        });
        m_shownKeys += {key, remove};
    }
    if (keys.isEmpty()) {
        auto *none = new QLabel(tr("no key"));
        none->setForegroundRole(QPalette::PlaceholderText);
        m_rows->addWidget(none, 0, 0);
        m_shownKeys += none;
        if (m_program.hasOneKey(m_id)) {
            // The button of the one key stays, gray.
            auto *remove = new QPushButton(QStringLiteral("\u00d7"));
            remove->setAutoDefault(false);
            remove->setEnabled(false);
            setScaledFixedSize(remove, QSize(buttonSide, buttonSide));
            m_rows->addWidget(remove, 0, 1);
            m_shownKeys += remove;
        }
    }
    setScaledFixedSize(m_addKey, QSize(buttonSide, buttonSide));
    m_rows->addWidget(m_addKey, 0, 2);
    emit shown();
}

void KeyRows::offer(const QKeySequence &key)
{
    m_keys[m_id] = {key};
    showKeys();
}

QWidget *KeyRows::orderAfter(QWidget *first) const
{
    QWidget *last = first;
    for (QWidget *each : m_shownKeys) {
        if (qobject_cast<QPushButton *>(each) == nullptr)
            continue;
        setTabOrder(last, each);
        last = each;
    }
    setTabOrder(last, m_addKey);
    return m_addKey;
}

} // namespace chrono_text
