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

#include "compare/old_text.h"

#include "compare/committed_text.h"
#include "documents/document.h"
#include "documents/encoding_detection.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QMimeData>

#include <algorithm>

// --- Version ------------------------------------------------------------
// old_text.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

using Kind = Comparison::Kind;

QString translated(const char *text)
{
    return QCoreApplication::translate("Compare", text);
}

// Read as the file in the tab is. Its encoding can be another one by now: then UTF-8 shows by itself, and what is none can't be read as it.
old_text::Text decoded(const QByteArray &bytes, const QString &encoding)
{
    const bool isUtf8 = QByteArrayView(bytes).isValidUtf8();
    const bool isPlain = std::all_of(bytes.begin(), bytes.end(), [](char sign) { return static_cast<unsigned char>(sign) < 0x80; });
    const bool isUtf16 = encoding.startsWith(QStringLiteral("UTF-16"));
    // In UTF-16 every blank, digit and line end has a zero, and in the others no text has one.
    const bool hasZeros = bytes.contains('\0');
    if (hasZeros && !isUtf16) {
        if (const DecodedFile file = decodeFile(bytes); file.encoding.startsWith(QStringLiteral("UTF-16")))
            return {file.text, file.encoding};
    }
    const bool isOther = isUtf16 ? !hasZeros : !isPlain && isUtf8 != encoding.startsWith(QStringLiteral("UTF-8"));
    const DecodedFile file = isOther ? decodeFile(bytes) : decodeFileAs(bytes, encoding);
    return {file.text, file.encoding};
}

} // namespace

std::variant<old_text::Text, old_text::Missing> old_text::of(const Document &document, Kind kind)
{
    switch (kind) {
    case Kind::Files:
        break;
    case Kind::Clipboard: {
        const QMimeData *data = QGuiApplication::clipboard()->mimeData();
        const QString text = data != nullptr && data->hasText() ? data->text() : QString();
        if (text.isEmpty())
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "There is no text on the clipboard."))};
        return Text{text.toUtf8(), QStringLiteral("UTF-8")};
    }
    case Kind::LastSave: {
        QFile file(document.path());
        if (document.isNew() || !file.exists())
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "File is not written to disk - nothing to compare with."))};
        if (!file.open(QIODevice::ReadOnly))
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "File \"%1\" can't be read.\n\n%2")).arg(document.displayName(), file.errorString())};
        return decoded(file.readAll(), document.encoding());
    }
    case Kind::Git: {
        const std::optional<QByteArray> bytes = document.isNew() ? std::nullopt : committed_text::ofGit(document.path());
        if (!bytes)
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "No Git data found."))};
        return decoded(*bytes, document.encoding());
    }
    case Kind::Svn: {
        if (!committed_text::canReadSvn())
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "SVN data can't be read: Qt's SQLite plugin is missing."))};
        const std::optional<QByteArray> bytes = document.isNew() ? std::nullopt : committed_text::ofSvn(document.path());
        if (!bytes)
            return Missing{translated(QT_TRANSLATE_NOOP("Compare", "No SVN data found."))};
        return decoded(*bytes, document.encoding());
    }
    }
    return Missing{};
}

QString old_text::tabName(const Document &document, Kind kind)
{
    const char *what = kind == Kind::LastSave ? QT_TRANSLATE_NOOP("Compare", "Last Save") : kind == Kind::Clipboard ? QT_TRANSLATE_NOOP("Compare", "Clipboard") : kind == Kind::Git ? "Git" : "SVN";
    return QStringLiteral("%1 ** %2").arg(document.displayName(), translated(what));
}

} // namespace chrono_text
