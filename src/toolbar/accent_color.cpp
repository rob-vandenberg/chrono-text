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

#include "toolbar/accent_color.h"

#ifndef Q_OS_WIN
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

#include <utility>

// --- Version ------------------------------------------------------------
// accent_color.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: No DBus on Windows
// v0.2.87: Initial release

namespace chrono_text {

#ifdef Q_OS_WIN

// Not asked on Windows yet (step 38, part B): the color stays an invalid one.
AccentColor::AccentColor(QObject *parent)
    : QObject(parent)
{
}

#else

namespace {

const QString service = QStringLiteral("org.freedesktop.portal.Desktop");
const QString path = QStringLiteral("/org/freedesktop/portal/desktop");
const QString interface = QStringLiteral("org.freedesktop.portal.Settings");
const QString groupName = QStringLiteral("org.freedesktop.appearance");
const QString settingName = QStringLiteral("accent-color");

} // namespace

AccentColor::AccentColor(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(service, path, interface, QStringLiteral("SettingChanged"), this, SLOT(settingChanged(QString,QString,QDBusVariant)));
    QDBusMessage question = QDBusMessage::createMethodCall(service, path, interface, QStringLiteral("Read"));
    question << groupName << settingName;
    auto *answer = new QDBusPendingCallWatcher(bus.asyncCall(question), this);
    connect(answer, &QDBusPendingCallWatcher::finished, this, [this, answer] {
        const QDBusPendingReply<QDBusVariant> reply = *answer;
        if (reply.isValid())
            take(reply.value().variant());
        answer->deleteLater();
    });
}

void AccentColor::settingChanged(const QString &group, const QString &name, const QDBusVariant &value)
{
    if (group == groupName && name == settingName)
        take(value.variant());
}

void AccentColor::take(const QVariant &value)
{
    // Read() puts its answer in one box more than the signal does.
    const QVariant inside = value.metaType() == QMetaType::fromType<QDBusVariant>() ? value.value<QDBusVariant>().variant() : value;
    if (inside.metaType() != QMetaType::fromType<QDBusArgument>())
        return;
    const auto argument = inside.value<QDBusArgument>();
    if (argument.currentSignature() != QLatin1String("(ddd)"))
        return;
    double red = -1;
    double green = -1;
    double blue = -1;
    argument.beginStructure();
    argument >> red >> green >> blue;
    argument.endStructure();
    const auto isPart = [](double part) { return part >= 0 && part <= 1; };  // outside it means: there is none
    const QColor color = isPart(red) && isPart(green) && isPart(blue) ? QColor::fromRgbF(static_cast<float>(red), static_cast<float>(green), static_cast<float>(blue)) : QColor();
    if (std::exchange(m_color, color) != color)
        emit changed();
}

#endif

} // namespace chrono_text
