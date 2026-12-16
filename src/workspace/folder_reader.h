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

#include "documents/file_identity.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// folder_reader.h 0.2.85

// --- Version history ----------------------------------------------------
// v0.2.85: Initial release

namespace chrono_text {

// What a folder is at this moment: which one, and when something in it came, went or got another name. None: it isn't there.
using FolderStamp = std::optional<FileIdentity>;

struct FolderContent {
    struct Entry {
        QString name;
        bool isFolder = false;
        bool isLink = false;
    };

    FolderStamp stamp;
    bool isReadable = false;
    std::vector<Entry> entries;  // folders first, then files, both by name
};

// Reads folders in the background: a disk or a network that is slow never stops the window. Nothing is ever written.
class FolderReader : public QObject
{
    Q_OBJECT

public:
    using Stamps = std::vector<std::pair<QString, FolderStamp>>;

    explicit FolderReader(QObject *parent = nullptr);
    ~FolderReader() override;

    // Answered by contentRead().
    void read(const QString &folder);
    // Only looks whether they changed; `name` comes back in looked().
    void look(const QString &name, const QStringList &folders);

signals:
    void contentRead(const QString &folder, const chrono_text::FolderContent &content);
    void looked(const QString &name, const chrono_text::FolderReader::Stamps &stamps);

private:
    struct Link;  // to this object, for as long as it lives
    std::shared_ptr<Link> m_link;
};

} // namespace chrono_text
