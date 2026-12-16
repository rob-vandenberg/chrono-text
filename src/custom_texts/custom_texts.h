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

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QString>

class QAction;
class QSettings;

// --- Version ------------------------------------------------------------
// custom_texts.h 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.52: Initial release

namespace chrono_text {

// A text of the user, which a key or the menu puts in.
struct CustomText {
    QString id;    // never shown; its key is kept under it
    QString text;  // as typed, each line ending "\n"
    bool operator==(const CustomText &) const = default;
};

// The custom texts in use, in the order in which they were made, each with its menu item. They start with three.
class CustomTexts : public QObject
{
    Q_OBJECT

public:
    explicit CustomTexts(const QSettings *settings, QObject *parent = nullptr);

    const QList<CustomText> &all() const { return m_texts; }
    void setAll(const QList<CustomText> &texts);
    // The three it starts with as they were, before every text the user made.
    QList<CustomText> withDefaults() const;
    // The texts these settings have; the three it starts with when they have none, also not an empty list.
    static QList<CustomText> kept(const QSettings *settings);
    static QList<QKeySequence> defaultKeys(const QString &id);
    static bool isDefault(const QString &id);

    QString text(const QString &id) const;
    // Changes the text with this name, or adds it.
    void set(const CustomText &text);
    void remove(const QString &id);
    static QString newId();

    // Puts the text in; it has the keys of the text.
    QAction *action(const QString &id) const { return m_actions.value(id); }
    // The start of the first line with something in it, as the rows, the menu and the list show it.
    static QString name(const QString &text);

    void save(QSettings &settings) const;

signals:
    // Other texts, or the same with another content.
    void changed();
    // The menu item of a text was used.
    void chosen(const QString &id);

private:
    void showActions();

    QList<CustomText> m_texts;
    QHash<QString, QAction *> m_actions;
};

} // namespace chrono_text
