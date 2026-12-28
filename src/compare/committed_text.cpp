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

#include "compare/committed_text.h"

#include "compare/git_objects.h"
#include "compare/local_place.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// committed_text.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

const QString driver = QStringLiteral("QSQLITE");

// The first bytes of a small file; empty when it can't be read.
QByteArray start(const QString &path)
{
    constexpr qint64 most = 65536;
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(most) : QByteArray();
}

struct GitPlace {
    QString own;     // the folder with HEAD
    QString common;  // that with the objects and the branches: another one in a linked worktree
};

// `path`: a folder or a file named ".git".
std::optional<GitPlace> gitPlaceAt(const QString &path)
{
    QString own = path;
    if (QFileInfo(path).isFile()) {
        const QByteArray text = start(path).trimmed();
        const QByteArray label = "gitdir:";
        const QString folder = QFileInfo(path).path();
        const QString other = QString::fromUtf8(text.mid(label.size()).trimmed());
        if (!text.startsWith(label) || other.isEmpty() || !local_place::mayFollow(folder, other))
            return std::nullopt;
        own = QDir::cleanPath(QDir(folder).absoluteFilePath(other));
    }
    if (!QFileInfo(QDir(own).filePath(QStringLiteral("HEAD"))).isFile())
        return std::nullopt;
    GitPlace place{own, own};
    if (const QString other = QString::fromUtf8(start(QDir(own).filePath(QStringLiteral("commondir"))).trimmed()); !other.isEmpty()) {
        if (!local_place::mayFollow(own, other))
            return std::nullopt;
        place.common = QDir::cleanPath(QDir(own).absoluteFilePath(other));
    }
    return place;
}

bool isHash(const QByteArray &text)
{
    static const QRegularExpression hash(QStringLiteral("^(?:[0-9a-f]{40}|[0-9a-f]{64})$"));
    return hash.match(QString::fromLatin1(text)).hasMatch();
}

// The raw bytes of the hash that a branch or HEAD stands for.
std::optional<QByteArray> commitOf(const GitPlace &place)
{
    QByteArray value = start(QDir(place.own).filePath(QStringLiteral("HEAD"))).trimmed();
    constexpr int longest = 5;  // one name can stand for another
    for (int step = 0; step < longest; ++step) {
        if (isHash(value))
            return QByteArray::fromHex(value);
        const QByteArray label = "ref:";
        const QByteArray name = value.mid(label.size()).trimmed();
        if (!value.startsWith(label) || !name.startsWith("refs/") || name.contains("..") || name.contains('\\') || name.contains(':'))
            return std::nullopt;
        value.clear();
        for (const QString &folder : {place.own, place.common}) {
            if (value.isEmpty())
                value = start(QDir(folder).filePath(QString::fromUtf8(name))).trimmed();
        }
        if (!value.isEmpty())
            continue;
        QFile packed(QDir(place.common).filePath(QStringLiteral("packed-refs")));
        if (!packed.open(QIODevice::ReadOnly))
            return std::nullopt;
        while (value.isEmpty() && !packed.atEnd()) {
            constexpr qint64 longestLine = 8192;
            const QByteArray line = packed.readLine(longestLine).trimmed();
            const qsizetype space = line.indexOf(' ');
            if (space > 0 && line.mid(space + 1) == name)
                value = line.first(space);
        }
    }
    return std::nullopt;
}

struct Entry {
    QByteArray mode;
    QByteArray hash;
};

std::optional<Entry> entryOf(const QByteArray &tree, const QByteArray &name, qsizetype hashSize)
{
    std::optional<Entry> alike;  // on Windows a path can be typed in other letters
    for (qsizetype at = 0; at < tree.size();) {
        const qsizetype space = tree.indexOf(' ', at);
        const qsizetype end = tree.indexOf('\0', space);
        if (space < 0 || end < 0 || end + hashSize > tree.size())
            break;
        const QByteArray here = tree.mid(space + 1, end - space - 1);
        const Entry entry{tree.mid(at, space - at), tree.mid(end + 1, hashSize)};
        if (here == name)
            return entry;
#ifdef Q_OS_WIN
        if (QString::fromUtf8(here).compare(QString::fromUtf8(name), Qt::CaseInsensitive) == 0)
            alike = entry;
#endif
        at = end + 1 + hashSize;
    }
    return alike;
}

} // namespace

std::optional<QByteArray> committed_text::ofGit(const QString &file)
{
    const QFileInfo info(file);
    QDir folder(info.absolutePath());
    QStringList way{info.fileName()};  // from the top of the repository
    std::optional<GitPlace> place;
    while (!(place = gitPlaceAt(folder.filePath(QStringLiteral(".git"))))) {
        way.prepend(folder.dirName());
        if (!folder.cdUp())
            return std::nullopt;
    }
    const std::optional<QByteArray> commit = commitOf(*place);
    if (!commit)
        return std::nullopt;
    const GitObjects objects(QDir(place->common).filePath(QStringLiteral("objects")));
    const std::optional<GitObjects::Object> top = objects.read(*commit);
    const QByteArray label = "tree ";
    if (!top || top->kind != GitObjects::Kind::Commit || !top->bytes.startsWith(label))
        return std::nullopt;
    QByteArray next = QByteArray::fromHex(top->bytes.mid(label.size(), 2 * commit->size()));
    for (qsizetype step = 0; step < way.size(); ++step) {
        const std::optional<GitObjects::Object> tree = objects.read(next);
        if (!tree || tree->kind != GitObjects::Kind::Tree)
            return std::nullopt;
        const std::optional<Entry> entry = entryOf(tree->bytes, way[step].toUtf8(), commit->size());
        // A file has a mode that starts with 100: a link, for one, has the name of another file in place of a text.
        if (!entry || (step + 1 == way.size() && !entry->mode.startsWith("100")))
            return std::nullopt;
        next = entry->hash;
    }
    std::optional<GitObjects::Object> text = objects.read(next);
    return text && text->kind == GitObjects::Kind::Blob ? std::optional(text->bytes) : std::nullopt;
}

bool committed_text::canReadSvn()
{
    return QSqlDatabase::isDriverAvailable(driver);
}

namespace {

// One of the properties that SVN keeps with a file, written as "(name value name value)". A word is written as it is, or behind the number of its bytes.
QByteArray svnProperty(const QByteArray &properties, QByteArrayView wanted)
{
    QByteArrayList words;
    for (qsizetype at = 1; at < properties.size() && properties[at] != ')';) {
        if (properties[at] == ' ' || properties[at] == '\n') {
            ++at;
            continue;
        }
        qsizetype end = at;
        while (end < properties.size() && properties[end] != ' ' && properties[end] != ')' && properties[end] != '\n')
            ++end;
        bool isNumber = false;
        const int length = properties.sliced(at, end - at).toInt(&isNumber);
        if (isNumber) {
            at = end + 1;
            if (length < 0 || length > properties.size() - at)
                return {};
            end = at + length;
        }
        words += properties.sliced(at, end - at);
        at = end;
    }
    for (qsizetype word = 0; word + 1 < words.size(); word += 2) {
        if (words[word] == wanted)
            return words[word + 1];
    }
    return {};
}

// SVN keeps a text with "$Id$" and writes "$Id: a.txt 12 2026-12-28 ... $" in the file of the user. That is no change, so the old text gets what the file has.
QByteArray withKeywords(const QByteArray &text, const QByteArray &keywords, const QString &file)
{
    static const std::array<QStringList, 4> others{QStringList{QStringLiteral("Date"), QStringLiteral("LastChangedDate")},
                                                   QStringList{QStringLiteral("Revision"), QStringLiteral("LastChangedRevision"), QStringLiteral("Rev")},
                                                   QStringList{QStringLiteral("Author"), QStringLiteral("LastChangedBy")}, QStringList{QStringLiteral("HeadURL"), QStringLiteral("URL")}};
    QStringList names;
    static const QRegularExpression blank(QStringLiteral("\\s+"));
    for (const QString &each : QString::fromUtf8(keywords).split(blank, Qt::SkipEmptyParts)) {
        const QString name = each.section(u'=', 0, 0);
        const auto same = std::find_if(others.begin(), others.end(), [&name](const QStringList &group) { return group.contains(name); });
        for (const QString &one : same == others.end() ? QStringList{name} : *same)
            names += QRegularExpression::escape(one);
    }
    QFile now(file);
    if (names.isEmpty() || !now.open(QIODevice::ReadOnly))
        return text;
    // Byte for byte, whatever the encoding is.
    const QRegularExpression keyword(QStringLiteral("\\$(%1)(?:::?[^$\\r\\n]*)?\\$").arg(names.join(u'|')));
    QHash<QString, QString> written;
    const QString inFile = QString::fromLatin1(now.readAll());
    for (auto found = keyword.globalMatch(inFile); found.hasNext();) {
        const QRegularExpressionMatch match = found.next();
        if (!written.contains(match.captured(1)))
            written.insert(match.captured(1), match.captured());
    }
    const QString old = QString::fromLatin1(text);
    QString result;
    qsizetype from = 0;
    for (auto found = keyword.globalMatch(old); found.hasNext();) {
        const QRegularExpressionMatch match = found.next();
        result += QStringView(old).sliced(from, match.capturedStart() - from);
        result += written.value(match.captured(1), match.captured());
        from = match.capturedEnd();
    }
    return (result + QStringView(old).sliced(from)).toLatin1();
}

} // namespace

std::optional<QByteArray> committed_text::ofSvn(const QString &file)
{
    const QFileInfo info(file);
    QDir folder(info.absolutePath());
    QStringList way{info.fileName()};
    while (!QFileInfo(folder.filePath(QStringLiteral(".svn/wc.db"))).isFile()) {
        way.prepend(folder.dirName());
        if (!folder.cdUp())
            return std::nullopt;
    }
    const QString connection = QUuid::createUuid().toString();
    QString checksum;
    QByteArray properties;
    {
        QSqlDatabase list = QSqlDatabase::addDatabase(driver, connection);
        list.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        list.setDatabaseName(folder.filePath(QStringLiteral(".svn/wc.db")));
        if (list.open()) {
            QSqlQuery query(list);
            query.exec(QStringLiteral("PRAGMA trusted_schema = OFF"));
            // The highest layer: a file that was moved or copied here has the text it came with.
            query.prepare(QStringLiteral("SELECT checksum, properties FROM nodes WHERE local_relpath = ? AND checksum IS NOT NULL ORDER BY op_depth DESC LIMIT 1"));
            query.addBindValue(way.join(u'/'));
            if (query.exec() && query.next())
                checksum = query.value(0).toString(), properties = query.value(1).toByteArray();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    static const QRegularExpression sha1(QStringLiteral("^\\$sha1\\$([0-9a-f]{40})$"));
    const QString hash = sha1.match(checksum).captured(1);
    if (hash.isEmpty())
        return std::nullopt;
    QFile text(folder.filePath(QStringLiteral(".svn/pristine/%1/%2.svn-base").arg(hash.left(2), hash)));
    if (!text.open(QIODevice::ReadOnly))
        return std::nullopt;
    return withKeywords(text.readAll(), svnProperty(properties, "svn:keywords"), file);
}

} // namespace chrono_text
