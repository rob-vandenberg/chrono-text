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

#include "files_on_disk/file_associations.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <array>
#include <optional>

// --- Version ------------------------------------------------------------
// file_associations.cpp 0.2.93

// --- Version history ----------------------------------------------------
// v0.2.93: Initial release

namespace chrono_text {

namespace file_associations {

namespace {

const QString defaults = QStringLiteral("[Default Applications]");
const QString additions = QStringLiteral("[Added Associations]");
const QString removals = QStringLiteral("[Removed Associations]");
const QString plain = QStringLiteral("text/plain");

// One mimeapps.list, line by line: what isn't ours stays as it is, comments and order included.
class List
{
public:
    // False: it is there and can't be read.
    bool read(const QString &path)
    {
        QFile file(path);
        if (!file.exists())
            return true;
        if (!file.open(QIODevice::ReadOnly))
            return false;
        QString text = QString::fromUtf8(file.readAll());
        if (text.endsWith(QLatin1Char('\n')))
            text.chop(1);
        m_lines = text.isEmpty() ? QStringList() : text.split(QLatin1Char('\n'));
        return file.error() == QFileDevice::NoError;
    }

    bool write(const QString &path) const
    {
        QSaveFile file(path);
        const QByteArray bytes = (m_lines.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8();
        return QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }

    QStringList programs(const QString &section, const QString &kind) const
    {
        const std::optional<qsizetype> line = lineOf(section, kind);
        if (!line)
            return {};
        QStringList found;
        for (const QString &each : m_lines[*line].section(QLatin1Char('='), 1).split(QLatin1Char(';'), Qt::SkipEmptyParts))
            found << each.trimmed();
        return found;
    }

    // No programs: the line goes.
    void setPrograms(const QString &section, const QString &kind, const QStringList &programs)
    {
        const std::optional<qsizetype> line = lineOf(section, kind);
        if (programs.isEmpty()) {
            if (line)
                m_lines.removeAt(*line);
            return;
        }
        const QString text = kind + QLatin1Char('=') + programs.join(QLatin1Char(';')) + QLatin1Char(';');
        if (line) {
            m_lines[*line] = text;
            return;
        }
        qsizetype place = headingOf(section);
        if (place < 0) {
            if (!m_lines.isEmpty() && !m_lines.constLast().isEmpty())
                m_lines << QString();
            place = m_lines.size();
            m_lines << section;
        }
        // Behind the last line of the section.
        qsizetype end = place + 1;
        while (end < m_lines.size() && !m_lines[end].startsWith(QLatin1Char('[')))
            ++end;
        while (end > place + 1 && m_lines[end - 1].trimmed().isEmpty())
            --end;
        m_lines.insert(end, text);
    }

private:
    qsizetype headingOf(const QString &section) const
    {
        for (qsizetype line = 0; line < m_lines.size(); ++line) {
            if (m_lines[line].trimmed() == section)
                return line;
        }
        return -1;
    }

    std::optional<qsizetype> lineOf(const QString &section, const QString &kind) const
    {
        const qsizetype heading = headingOf(section);
        if (heading < 0)
            return std::nullopt;
        for (qsizetype line = heading + 1; line < m_lines.size() && !m_lines[line].startsWith(QLatin1Char('[')); ++line) {
            if (m_lines[line].section(QLatin1Char('='), 0, 0).trimmed() == kind && m_lines[line].contains(QLatin1Char('=')))
                return line;
        }
        return std::nullopt;
    }

    QStringList m_lines;
};

// Those of a folder: first the ones for this desktop only, such as kde-mimeapps.list.
QStringList listsIn(const QString &folder)
{
    QStringList lists;
    for (const QString &desktop : qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(QLatin1Char(':'), Qt::SkipEmptyParts))
        lists << folder + QLatin1Char('/') + desktop + QStringLiteral("-mimeapps.list");
    lists << folder + QStringLiteral("/mimeapps.list");
    return lists;
}

QString usersFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
}

// Every list, the one that counts most first.
QStringList allLists()
{
    QStringList lists;
    for (const QString &folder : QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation))
        lists += listsIn(folder);
    for (const QString &folder : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        lists += listsIn(folder + QStringLiteral("/applications"));
    lists.removeDuplicates();
    return lists;
}

// "kde4-kate.desktop" can be the file kde4/kate.desktop.
QString fileOf(const QString &program)
{
    QString name = program;
    for (QString found; !name.isEmpty();) {
        found = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("applications/") + name);
        if (!found.isEmpty())
            return found;
        const qsizetype dash = name.indexOf(QLatin1Char('-'));
        if (dash < 0)
            break;
        name[dash] = QLatin1Char('/');
    }
    return {};
}

} // namespace

QStringList kindsOf(const QString &extension, bool isPlain)
{
    // What these are is more than their text: who opens a picture wants to see it.
    constexpr std::array others{"image/", "video/", "audio/", "font/", "model/"};
    QStringList kinds;
    for (const QMimeType &type : QMimeDatabase().mimeTypesForFileName(QStringLiteral("a.") + extension)) {
        const QString name = type.name();
        const bool isOther = std::any_of(others.begin(), others.end(), [&name](const char *each) { return name.startsWith(QLatin1String(each)); });
        if (type.inherits(plain) && !isOther && (isPlain || name != plain))
            kinds << name;
    }
    return kinds;
}

QString programFor(const QString &kind)
{
    for (const QString &path : allLists()) {
        List list;
        if (!QFileInfo::exists(path) || !list.read(path))
            continue;
        for (const QString &program : list.programs(defaults, kind)) {
            if (isInstalled(program))
                return program;
        }
    }
    return {};
}

QString nameOf(const QString &program)
{
    QFile file(fileOf(program));
    if (!file.open(QIODevice::ReadOnly))
        return program;
    const QString locale = QLocale().name();
    QMap<QString, QString> names;
    bool isInEntry = false;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QLatin1Char('[')))
            isInEntry = line.trimmed() == QLatin1String("[Desktop Entry]");
        else if (isInEntry && line.startsWith(QLatin1String("Name")))
            names.insert(line.section(QLatin1Char('='), 0, 0).trimmed(), line.section(QLatin1Char('='), 1).trimmed());
    }
    for (const QString &key : {QStringLiteral("Name[%1]").arg(locale), QStringLiteral("Name[%1]").arg(locale.section(QLatin1Char('_'), 0, 0)), QStringLiteral("Name")}) {
        if (names.contains(key))
            return names.value(key);
    }
    return program;
}

bool isInstalled(const QString &program)
{
    return !fileOf(program).isEmpty();
}

bool change(const QString &program, const QSet<QString> &added, const QSet<QString> &removed)
{
    const QStringList users = listsIn(usersFolder());
    for (const QString &path : users) {
        const bool isMain = path == users.constLast();
        if (!isMain && !QFileInfo::exists(path))
            continue;
        List list;
        if (!list.read(path))
            return false;
        bool isChanged = false;
        const auto set = [&](const QString &section, const QString &kind, const QStringList &programs) {
            if (programs == list.programs(section, kind))
                return;
            list.setPrograms(section, kind, programs);
            isChanged = true;
        };
        const auto without = [&](const QString &section, const QString &kind) {
            QStringList programs = list.programs(section, kind);
            programs.removeAll(program);
            return programs;
        };
        for (const QString &kind : QStringList(added.begin(), added.end())) {
            // In the list for one desktop only where that says something about the kind: it goes before the other one.
            if (isMain || !list.programs(defaults, kind).isEmpty())
                set(defaults, kind, QStringList(program) + without(defaults, kind));
            if (isMain)
                set(additions, kind, QStringList(program) + without(additions, kind));
            set(removals, kind, without(removals, kind));
        }
        for (const QString &kind : QStringList(removed.begin(), removed.end())) {
            set(defaults, kind, without(defaults, kind));
            set(additions, kind, without(additions, kind));
        }
        if (isChanged && !list.write(path))
            return false;
    }
    return true;
}

void tellDesktop()
{
    if (!qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains(QLatin1String("KDE"), Qt::CaseInsensitive))
        return;  // the others look at the file themselves
    for (const QString &name : {QStringLiteral("kbuildsycoca6"), QStringLiteral("kbuildsycoca5")}) {
        if (const QString tool = QStandardPaths::findExecutable(name); !tool.isEmpty()) {
            QProcess process;
            process.setProgram(tool);
            process.setStandardOutputFile(QProcess::nullDevice());
            process.setStandardErrorFile(QProcess::nullDevice());
            process.startDetached();
            return;
        }
    }
}

} // namespace file_associations

} // namespace chrono_text
