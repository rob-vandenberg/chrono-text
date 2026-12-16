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

#include "documents/file_attributes.h"

#include <QByteArray>
#include <QFile>
#include <QtEndian>

#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>

#include <optional>

// --- Version ------------------------------------------------------------
// file_attributes.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

namespace chrono_text {

namespace file_attributes {

namespace {

constexpr const char *accessRules = "system.posix_acl_access";

std::optional<QByteArray> valueOf(const QByteArray &path, const char *name)
{
    const ssize_t size = getxattr(path.constData(), name, nullptr, 0);
    if (size < 0)
        return std::nullopt;
    QByteArray value(size, '\0');
    const ssize_t read = getxattr(path.constData(), name, value.data(), static_cast<std::size_t>(value.size()));
    if (read < 0)
        return std::nullopt;
    value.truncate(read);
    return value;
}

void takeOthers(int file, const QByteArray &oldPath)
{
    const ssize_t size = listxattr(oldPath.constData(), nullptr, 0);
    if (size <= 0)
        return;
    QByteArray names(size, '\0');
    const ssize_t read = listxattr(oldPath.constData(), names.data(), static_cast<std::size_t>(names.size()));
    if (read <= 0)
        return;
    names.truncate(read);
    for (const QByteArray &name : names.split('\0')) {
        // The rights that a program was given count for the text it had: writing takes them away, as everywhere.
        if (name.isEmpty() || name == accessRules || name == "security.capability")
            continue;
        if (const std::optional<QByteArray> value = valueOf(oldPath, name.constData()))
            static_cast<void>(fsetxattr(file, name.constData(), value->constData(), static_cast<std::size_t>(value->size()), 0));
    }
}

// Access rules as the system keeps them: a version of 4 bytes, and 8 bytes for each rule: what it is for, the rights, and for whom.
class Rules
{
public:
    explicit Rules(QByteArray bytes) : m_bytes(std::move(bytes)) {}

    const QByteArray &bytes() const { return m_bytes; }
    // The rights of the file's own group. The group in the permissions is no more than the most that any rule may give.
    mode_t ofGroup() const { return rightsOf(theGroup) & (has(theMost) ? rightsOf(theMost) : all); }
    void limitGroup(mode_t rights)
    {
        if (const qsizetype place = placeOf(theGroup); place >= 0)
            qToLittleEndian(static_cast<quint16>(rightsOf(theGroup) & rights), m_bytes.data() + place + sizeof(quint16));
    }

private:
    static constexpr quint16 theGroup = 0x04;
    static constexpr quint16 theMost = 0x10;
    static constexpr mode_t all = 07;
    static constexpr qsizetype start = 4;
    static constexpr qsizetype each = 8;

    qsizetype placeOf(quint16 kind) const
    {
        for (qsizetype place = start; place + each <= m_bytes.size(); place += each) {
            if (qFromLittleEndian<quint16>(m_bytes.constData() + place) == kind)
                return place;
        }
        return -1;
    }
    bool has(quint16 kind) const { return placeOf(kind) >= 0; }
    mode_t rightsOf(quint16 kind) const
    {
        const qsizetype place = placeOf(kind);
        return place < 0 ? 0 : qFromLittleEndian<quint16>(m_bytes.constData() + place + sizeof(quint16)) & all;
    }

    QByteArray m_bytes;
};

} // namespace

bool take(QFileDevice &newFile, const QString &oldPath)
{
    const int file = newFile.handle();
    const QByteArray path = QFile::encodeName(oldPath);
    struct stat old{};
    struct stat now{};
    if (stat(path.constData(), &old) != 0 || fstat(file, &now) != 0 || (old.st_dev == now.st_dev && old.st_ino == now.st_ino))
        return true;

    // Nobody else gets in while the rules are not there yet.
    constexpr mode_t onlyOwner = S_IRUSR | S_IWUSR;
    static_cast<void>(fchmod(file, onlyOwner));
    const bool hasOwner = fchown(file, old.st_uid, old.st_gid) == 0;
    const bool hasGroup = hasOwner || fchown(file, static_cast<uid_t>(-1), old.st_gid) == 0 || now.st_gid == old.st_gid;
    takeOthers(file, path);

    constexpr int groupShift = 3;
    constexpr mode_t permissions = 07777;
    mode_t wanted = old.st_mode & permissions;
    const mode_t ofOthers = wanted & S_IRWXO;
    // Another owner or group than before: a program must not run as somebody else, and the people of that group were "others".
    if (!hasOwner && now.st_uid != old.st_uid)
        wanted &= ~static_cast<mode_t>(S_ISUID);
    if (!hasGroup)
        wanted &= ~static_cast<mode_t>(S_ISGID);

    if (const std::optional<QByteArray> bytes = valueOf(path, accessRules)) {
        Rules rules(*bytes);
        if (!hasGroup)
            rules.limitGroup(ofOthers);
        if (fsetxattr(file, accessRules, rules.bytes().constData(), static_cast<std::size_t>(rules.bytes().size()), 0) != 0)
            wanted = (wanted & ~static_cast<mode_t>(S_IRWXG)) | (rules.ofGroup() << groupShift);
    } else {
        // The folder may have given the new file rules of its own.
        static_cast<void>(fremovexattr(file, accessRules));
        if (!hasGroup)
            wanted &= ~static_cast<mode_t>(S_IRWXG) | (ofOthers << groupShift);
    }
    return fchmod(file, wanted) == 0;
}

} // namespace file_attributes

} // namespace chrono_text
