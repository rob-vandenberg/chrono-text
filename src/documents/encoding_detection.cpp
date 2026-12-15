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


#include "documents/encoding_detection.h"

#include "documents/encodings.h"

#include <QRegularExpression>
#include <QStringDecoder>

#include <uchardet/uchardet.h>

// --- Version ------------------------------------------------------------
// encoding_detection.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: The settings of Files
// v0.0.14: Initial release

namespace chrono_text {

namespace {

constexpr qsizetype declarationReach = 1024;  // the declaration is looked for this far into the file

QString encodingOfBom(const QByteArray &bytes)
{
    if (bytes.startsWith(QByteArray("\xEF\xBB\xBF", 3)))
        return encodings::utf8Bom;
    if (bytes.startsWith(QByteArray("\xFE\xFF", 2)))
        return encodings::utf16BeBom;
    if (bytes.startsWith(QByteArray("\xFF\xFE", 2)))
        return encodings::utf16LeBom;
    return {};
}

// <?xml ... encoding="..."?> or a <meta ... charset=...> in an HTML file.
QString declaredEncoding(const QByteArray &bytes)
{
    const QString start = QString::fromLatin1(bytes.left(declarationReach));
    static const QRegularExpression xml(QStringLiteral("^\\s*<\\?xml[^>]*encoding\\s*=\\s*[\"']([^\"']+)[\"']"),
                                        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression meta(QStringLiteral("<meta[^>]*charset\\s*=\\s*[\"']?([A-Za-z0-9_:.-]+)"),
                                         QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch match = xml.match(start);
    if (!match.hasMatch())
        match = meta.match(start);
    return match.hasMatch() ? encodings::fromName(match.captured(1)) : QString();
}

QString guessedCharacterSet(const QByteArray &bytes)
{
    uchardet_t detector = uchardet_new();
    QString found;
    if (uchardet_handle_data(detector, bytes.constData(), static_cast<size_t>(bytes.size())) == 0) {
        uchardet_data_end(detector);
        const QString name = QString::fromLatin1(uchardet_get_charset(detector));
        // TIS-620 is mostly a wrong guess.
        if (!name.contains(QLatin1String("TIS"), Qt::CaseInsensitive))
            found = encodings::fromName(name);
    }
    uchardet_delete(detector);
    return found;
}

bool isValidUtf8(const QByteArray &bytes)
{
    QStringDecoder decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString text = decoder.decode(bytes);
    return !decoder.hasError();
}

bool isAscii(const QByteArray &bytes)
{
    for (const char byte : bytes) {
        if (static_cast<unsigned char>(byte) >= 0x80)
            return false;
    }
    return true;
}

bool looksLikeUtf16Le(const QByteArray &bytes)
{
    return bytes.size() >= 2 && bytes.size() % 2 == 0 && bytes[1] == '\0';
}

} // namespace

QString detectEncoding(const QByteArray &bytes, const DecodeRules &rules)
{
    if (const QString bom = encodingOfBom(bytes); !bom.isEmpty())
        return bom;
    if (const QString declared = declaredEncoding(bytes); !declared.isEmpty())
        return declared;
    const bool hasZeroBytes = bytes.contains('\0');
    if (isAscii(bytes) && !hasZeroBytes)
        return rules.asciiIsUtf8 || bytes.isEmpty() ? encodings::utf8 : encodings::ansi;
    // Valid UTF-8 with other characters than ASCII is UTF-8: bytes of another character set almost never form valid
    // UTF-8, while uchardet misreads short UTF-8 text (two bytes of it were taken for OEM 855).
    if (!hasZeroBytes && isValidUtf8(bytes))
        return encodings::utf8;
    // A guess of UTF-8 for text with zero bytes is UTF-16 without a BOM taken for ASCII: the next rule decides it.
    if (const QString guessed = rules.detectsCharacterSet ? guessedCharacterSet(bytes) : QString(); !guessed.isEmpty() && !(hasZeroBytes && guessed == encodings::utf8))
        return guessed;
    if (rules.detectsCharacterSet && looksLikeUtf16Le(bytes))
        return encodings::utf16Le;
    if (isValidUtf8(bytes))
        return encodings::utf8;
    return encodings::ansi;
}

DecodedFile decodeFile(const QByteArray &bytes, const DecodeRules &rules)
{
    DecodedFile file;
    file.encoding = detectEncoding(bytes, rules);
    const qsizetype markLength = encodings::byteOrderMark(file.encoding).size();
    file.text = encodings::toUtf8(bytes.mid(markLength), file.encoding);
    return file;
}

DecodedFile decodeFileAs(const QByteArray &bytes, const QString &encoding)
{
    if (!encodingOfBom(bytes).isEmpty() || encoding.isEmpty())
        return decodeFile(bytes);
    DecodedFile file;
    file.encoding = encoding;
    file.text = encodings::toUtf8(bytes, encoding);
    return file;
}

} // namespace chrono_text
