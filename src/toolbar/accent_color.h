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

#include <QColor>
#include <QObject>
#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#else
#include <QDBusMessage>
#include <QDBusVariant>
#endif

// --- Version ------------------------------------------------------------
// accent_color.h 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The accent color of Windows
// v1.2.172: No DBus on Windows
// v0.2.87: Initial release

namespace chrono_text {

// The accent color of the desktop, asked from it in the background and followed. A desktop that has none gives an invalid one.
#ifdef Q_OS_WIN
class AccentColor : public QObject, private QAbstractNativeEventFilter
#else
class AccentColor : public QObject
#endif
{
    Q_OBJECT

public:
    explicit AccentColor(QObject *parent = nullptr);

    const QColor &color() const { return m_color; }

signals:
    void changed();

#ifdef Q_OS_WIN
private:
    bool nativeEventFilter(const QByteArray &kind, void *message, qintptr *result) override;
#else
private slots:
    void settingChanged(const QString &group, const QString &name, const QDBusVariant &value);

private:
    void take(const QVariant &value);
#endif

private:
    QColor m_color;
};

} // namespace chrono_text
