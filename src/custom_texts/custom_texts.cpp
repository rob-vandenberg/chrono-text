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

#include "custom_texts/custom_texts.h"

#include <QAction>
#include <QSettings>
#include <QUuid>

#include <algorithm>

// --- Version ------------------------------------------------------------
// custom_texts.cpp 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.52: Initial release

namespace chrono_text {

namespace {

const QString group = QStringLiteral("custom-texts");
const QString idKey = QStringLiteral("id");
const QString textKey = QStringLiteral("text");

struct First {
    QString id;
    QString text;
    const char *key;
};

const QList<First> &firstTexts()
{
    static const QList<First> all{{QStringLiteral("warning"), QStringLiteral("\u26a0"), "Ctrl+Alt+W"},
                                  {QStringLiteral("dash"), QStringLiteral("\u2014"), "Ctrl+Alt+M"},
                                  {QStringLiteral("date"), QStringLiteral("%date%"), "Ctrl+Alt+D"}};
    return all;
}

} // namespace

CustomTexts::CustomTexts(const QSettings *settings, QObject *parent)
    : QObject(parent)
{
    setAll(kept(settings));
}

QList<CustomText> CustomTexts::kept(const QSettings *settings)
{
    // Without any kept, also after a start that kept none, the three first ones; a user can have deleted them all.
    const QString size = group + QStringLiteral("/size");
    if (settings == nullptr || !settings->contains(size)) {
        QList<CustomText> first;
        for (const First &each : firstTexts())
            first.append({each.id, each.text});
        return first;
    }
    QList<CustomText> kept;
    // No more than there can be, whatever the number in the file says.
    const int count = std::min(settings->value(size).toInt(), static_cast<int>(settings->allKeys().size()));
    for (int index = 1; index <= count; ++index) {
        const QString place = QStringLiteral("%1/%2/").arg(group).arg(index);
        CustomText text{settings->value(place + idKey).toString(), settings->value(place + textKey).toString()};
        const bool isKnown = std::any_of(kept.cbegin(), kept.cend(), [&text](const CustomText &each) { return each.id == text.id; });
        if (!text.id.isEmpty() && !text.text.isEmpty() && !isKnown)
            kept.append(text);
    }
    return kept;
}

void CustomTexts::setAll(const QList<CustomText> &texts)
{
    if (texts == m_texts)
        return;
    m_texts = texts;
    showActions();
    emit changed();
}

QList<CustomText> CustomTexts::withDefaults() const
{
    QList<CustomText> all;
    for (const First &first : firstTexts())
        all.append({first.id, first.text});
    for (const CustomText &text : m_texts) {
        if (!isDefault(text.id))
            all.append(text);
    }
    return all;
}

QList<QKeySequence> CustomTexts::defaultKeys(const QString &id)
{
    for (const First &first : firstTexts()) {
        if (first.id == id)
            return {QKeySequence(QLatin1String(first.key), QKeySequence::PortableText)};
    }
    return {};
}

bool CustomTexts::isDefault(const QString &id)
{
    return !defaultKeys(id).isEmpty();
}

QString CustomTexts::text(const QString &id) const
{
    for (const CustomText &text : m_texts) {
        if (text.id == id)
            return text.text;
    }
    return {};
}

void CustomTexts::set(const CustomText &text)
{
    QList<CustomText> texts = m_texts;
    const auto found = std::find_if(texts.begin(), texts.end(), [&text](const CustomText &each) { return each.id == text.id; });
    if (found == texts.end())
        texts.append(text);
    else
        *found = text;
    setAll(texts);
}

void CustomTexts::remove(const QString &id)
{
    QList<CustomText> texts = m_texts;
    texts.removeIf([&id](const CustomText &text) { return text.id == id; });
    setAll(texts);
}

QString CustomTexts::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString CustomTexts::name(const QString &text)
{
    constexpr qsizetype longest = 40;
    const QStringList lines = text.split(QLatin1Char('\n'));
    const auto line = std::find_if(lines.cbegin(), lines.cend(), [](const QString &each) { return !each.trimmed().isEmpty(); });
    const QString more = QStringLiteral("...");
    if (line == lines.cend())
        return more;
    QString start = *line;
    for (QChar &each : start) {
        if (each.isSpace())
            each = QLatin1Char(' ');
    }
    start = start.trimmed();
    const bool isCut = start.size() > longest;
    if (isCut) {
        start.truncate(start[longest - 1].isHighSurrogate() ? longest - 1 : longest);
        start = start.trimmed();
    }
    const bool isMore = isCut || std::any_of(lines.cbegin(), lines.cend(), [&line](const QString &each) { return &each != &*line && !each.trimmed().isEmpty(); });
    return isMore ? start + more : start;
}

void CustomTexts::save(QSettings &settings) const
{
    settings.remove(group);
    settings.beginWriteArray(group, static_cast<int>(m_texts.size()));
    for (int index = 0; index < m_texts.size(); ++index) {
        settings.setArrayIndex(index);
        settings.setValue(idKey, m_texts[index].id);
        settings.setValue(textKey, m_texts[index].text);
    }
    settings.endArray();
}

void CustomTexts::showActions()
{
    QHash<QString, QAction *> before;
    std::swap(before, m_actions);
    for (const CustomText &text : m_texts) {
        QAction *action = before.take(text.id);
        if (action == nullptr) {
            action = new QAction(this);
            connect(action, &QAction::triggered, this, [this, id = text.id] { emit chosen(id); });
        }
        action->setText(name(text.text).replace(QLatin1Char('&'), QStringLiteral("&&")));
        m_actions.insert(text.id, action);
    }
    qDeleteAll(before);
}

} // namespace chrono_text
