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

#include "macros.h"

#include <QAction>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QUuid>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// macros.cpp 0.2.109

// --- Version history ----------------------------------------------------
// v0.2.109: The name of the last recording
// v0.2.106: Initial release

namespace chrono_text {

namespace {

const QString group = QStringLiteral("macros");
const QString idKey = QStringLiteral("id");
const QString nameKey = QStringLiteral("name");
const QString submenuKey = QStringLiteral("submenu");
const QString stepsKey = QStringLiteral("steps");
const QString recordingKey = QStringLiteral("macro-recording/steps");
const QString recordingSavedKey = QStringLiteral("macro-recording/saved");

QString written(const MacroSteps &steps)
{
    QJsonArray all;
    for (const MacroStep &step : steps)
        all.append(step.toJson());
    return QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact));
}

// A step that can't be read is left out.
MacroSteps readSteps(const QString &text)
{
    MacroSteps steps;
    for (const QJsonValue &each : QJsonDocument::fromJson(text.toUtf8()).array()) {
        if (const std::optional<MacroStep> step = MacroStep::fromJson(each.toObject()))
            steps.append(*step);
    }
    return steps;
}

} // namespace

Macros::Macros(QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    if (settings != nullptr) {
        m_recording = readSteps(settings->value(recordingKey).toString());
        m_isRecordingSaved = settings->value(recordingSavedKey).toBool();
    }
    setAll(kept(settings));
}

QList<Macro> Macros::kept(const QSettings *settings)
{
    QList<Macro> kept;
    if (settings == nullptr)
        return kept;
    // No more than there can be, whatever the number in the file says.
    const int count = std::min(settings->value(group + QStringLiteral("/size")).toInt(), static_cast<int>(settings->allKeys().size()));
    for (int index = 1; index <= count; ++index) {
        const QString place = QStringLiteral("%1/%2/").arg(group).arg(index);
        Macro macro{settings->value(place + idKey).toString(), settings->value(place + nameKey).toString(), settings->value(place + submenuKey).toString(),
                    readSteps(settings->value(place + stepsKey).toString())};
        const bool isKnown = std::any_of(kept.cbegin(), kept.cend(), [&macro](const Macro &each) { return each.id == macro.id || each.name == macro.name; });
        if (!macro.id.isEmpty() && !macro.name.isEmpty() && !macro.steps.isEmpty() && !isKnown)
            kept.append(macro);
    }
    return kept;
}

void Macros::setAll(const QList<Macro> &macros)
{
    if (macros == m_macros)
        return;
    m_macros = macros;
    showActions();
    emit changed();
}

const Macro *Macros::find(const QString &id) const
{
    const auto found = std::find_if(m_macros.cbegin(), m_macros.cend(), [&id](const Macro &each) { return each.id == id; });
    return found == m_macros.cend() ? nullptr : &*found;
}

const Macro *Macros::named(const QString &name) const
{
    const auto found = std::find_if(m_macros.cbegin(), m_macros.cend(), [&name](const Macro &each) { return each.name == name; });
    return found == m_macros.cend() ? nullptr : &*found;
}

QString Macros::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString Macros::recordingName()
{
    return tr("Current recorded macro");
}

QString Macros::freeName(const QString &name, const QList<Macro> &macros)
{
    const auto isTaken = [&macros](const QString &one) {
        return one == recordingName() || std::any_of(macros.cbegin(), macros.cend(), [&one](const Macro &each) { return each.name == one; });
    };
    QString free = name;
    for (int number = 2; isTaken(free); ++number)
        free = QStringLiteral("%1 (%2)").arg(name).arg(number);
    return free;
}

void Macros::write(QSettings &settings, const QList<Macro> &macros)
{
    settings.remove(group);
    settings.beginWriteArray(group, static_cast<int>(macros.size()));
    for (int index = 0; index < macros.size(); ++index) {
        settings.setArrayIndex(index);
        settings.setValue(idKey, macros[index].id);
        settings.setValue(nameKey, macros[index].name);
        if (!macros[index].submenu.isEmpty())
            settings.setValue(submenuKey, macros[index].submenu);
        settings.setValue(stepsKey, written(macros[index].steps));
    }
    settings.endArray();
}

void Macros::setRecording(const MacroSteps &steps, bool isSaved)
{
    m_recording = steps;
    m_isRecordingSaved = isSaved;
    if (m_settings != nullptr) {
        m_settings->setValue(recordingKey, written(steps));
        m_settings->setValue(recordingSavedKey, isSaved);
    }
    emit recordingChanged();
}

void Macros::showActions()
{
    QHash<QString, QAction *> before;
    std::swap(before, m_actions);
    for (const Macro &macro : std::as_const(m_macros)) {
        QAction *action = before.take(macro.id);
        if (action == nullptr) {
            action = new QAction(this);
            connect(action, &QAction::triggered, this, [this, id = macro.id] { emit chosen(id); });
        }
        action->setText(QString(macro.name).replace(QLatin1Char('&'), QStringLiteral("&&")));
        m_actions.insert(macro.id, action);
    }
    qDeleteAll(before);
}

} // namespace chrono_text
