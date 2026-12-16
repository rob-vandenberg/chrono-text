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


#include "documents/encodings.h"

#include <QRegularExpression>
#include <QStringDecoder>
#include <QStringEncoder>

#include <iconv.h>

#include <array>
#include <cerrno>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// encodings.cpp 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: The last letter of a Windows-1258 text is read
// v0.1.52: The short name of an encoding
// v0.1.49: Whether an encoding can hold a text
// v0.0.14: Initial release

namespace chrono_text::encodings {

namespace {

// Each character set of the Encoding menu, with the system's (iconv's) name for it. OEM 720 is not in iconv: it has
// its own table below.
const std::vector<std::pair<QString, QByteArray>> &characterSetTable()
{
    static const std::vector<std::pair<QString, QByteArray>> table{
        {QStringLiteral("ISO 8859-6"), "ISO-8859-6"}, {QStringLiteral("OEM 720"), "CP720"},
        {QStringLiteral("Windows-1256"), "WINDOWS-1256"}, {QStringLiteral("ISO 8859-4"), "ISO-8859-4"},
        {QStringLiteral("ISO 8859-13"), "ISO-8859-13"}, {QStringLiteral("OEM 775"), "CP775"},
        {QStringLiteral("Windows-1257"), "WINDOWS-1257"}, {QStringLiteral("ISO 8859-14"), "ISO-8859-14"},
        {QStringLiteral("ISO 8859-5"), "ISO-8859-5"}, {QStringLiteral("KOI8-R"), "KOI8-R"},
        {QStringLiteral("KOI8-U"), "KOI8-U"}, {QStringLiteral("Macintosh"), "MACCYRILLIC"},
        {QStringLiteral("OEM 855"), "CP855"}, {QStringLiteral("OEM 866"), "CP866"},
        {QStringLiteral("Windows-1251"), "WINDOWS-1251"}, {QStringLiteral("OEM 852"), "CP852"},
        {QStringLiteral("Windows-1250"), "WINDOWS-1250"}, {QStringLiteral("Big5 (Traditional)"), "BIG5"},
        {QStringLiteral("GB2312 (Simplified)"), "GBK"}, {QStringLiteral("ISO 8859-2"), "ISO-8859-2"},
        {QStringLiteral("ISO 8859-7"), "ISO-8859-7"}, {QStringLiteral("OEM 737"), "CP737"},
        {QStringLiteral("OEM 869"), "CP869"}, {QStringLiteral("Windows-1253"), "WINDOWS-1253"},
        {QStringLiteral("ISO 8859-8"), "ISO-8859-8"}, {QStringLiteral("OEM 862"), "CP862"},
        {QStringLiteral("Windows-1255"), "WINDOWS-1255"}, {QStringLiteral("Shift-JIS"), "CP932"},
        {QStringLiteral("Windows 949"), "CP949"}, {QStringLiteral("EUC-KR"), "EUC-KR"},
        {QStringLiteral("OEM 861 : Icelandic"), "CP861"}, {QStringLiteral("OEM 865 : Nordic"), "CP865"},
        {QStringLiteral("TIS-620"), "TIS-620"}, {QStringLiteral("ISO 8859-3"), "ISO-8859-3"},
        {QStringLiteral("ISO 8859-9"), "ISO-8859-9"}, {QStringLiteral("OEM 857"), "CP857"},
        {QStringLiteral("Windows-1254"), "WINDOWS-1254"}, {QStringLiteral("ISO 8859-1"), "ISO-8859-1"},
        {QStringLiteral("ISO 8859-15"), "ISO-8859-15"}, {QStringLiteral("OEM 850"), "CP850"},
        {QStringLiteral("OEM 858"), "CP858"}, {QStringLiteral("OEM 860 : Portuguese"), "CP860"},
        {QStringLiteral("OEM 863 : French"), "CP863"}, {QStringLiteral("OEM-US : CP437"), "CP437"},
        {QStringLiteral("Windows-1252"), "WINDOWS-1252"}, {QStringLiteral("Windows-1258"), "WINDOWS-1258"},
    };
    return table;
}

// OEM 720 (DOS Arabic), bytes 0x80 to 0xFF.
constexpr std::array<char16_t, 128> oem720{
    0x0080, 0x0081, 0x00E9, 0x00E2, 0x0084, 0x00E0, 0x0086, 0x00E7,
    0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x008D, 0x008E, 0x008F,
    0x0090, 0x0651, 0x0652, 0x00F4, 0x00A4, 0x0640, 0x00FB, 0x00F9,
    0x0621, 0x0622, 0x0623, 0x0624, 0x00A3, 0x0625, 0x0626, 0x0627,
    0x0628, 0x0629, 0x062A, 0x062B, 0x062C, 0x062D, 0x062E, 0x062F,
    0x0630, 0x0631, 0x0632, 0x0633, 0x0634, 0x0635, 0x00AB, 0x00BB,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
    0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
    0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
    0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
    0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
    0x0636, 0x0637, 0x0638, 0x0639, 0x063A, 0x0641, 0x00B5, 0x0642,
    0x0643, 0x0644, 0x0645, 0x0646, 0x0647, 0x0648, 0x0649, 0x064A,
    0x2261, 0x064B, 0x064C, 0x064D, 0x064E, 0x064F, 0x0650, 0x2248,
    0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0
};

QByteArray iconvName(const QString &encoding)
{
    if (encoding == ansi)
        return "WINDOWS-1252";
    for (const auto &[menuText, name] : characterSetTable()) {
        if (menuText == encoding)
            return name;
    }
    return {};
}

// A byte the character set does not define is held as a private character U+F700 + byte while the file is open,
// and written back as that same byte: opening and saving never changes a byte the user did not edit.
constexpr char32_t keptByteBase = 0xF700;

QByteArray keptByte(unsigned char byte)
{
    return QString(QChar(static_cast<char16_t>(keptByteBase + byte))).toUtf8();
}

// Converts with the system's iconv. Reading a character set, a byte it does not define is kept (above); writing one,
// a kept byte goes back as itself, and any other character the set cannot hold becomes "?".
QByteArray convert(const QByteArray &input, const char *from, const char *to)
{
    iconv_t converter = iconv_open(to, from);
    if (converter == reinterpret_cast<iconv_t>(-1))
        return input;
    const bool fromUtf8Text = qstrcmp(from, "UTF-8") == 0;
    QByteArray output;
    output.reserve(input.size() * 2);
    char *in = const_cast<char *>(input.constData());
    std::size_t inLeft = static_cast<std::size_t>(input.size());
    std::array<char, 4096> buffer{};
    // Some sets (Windows-1258) hold a letter back until they know that no accent follows.
    const auto takeHeldBack = [&] {
        char *out = buffer.data();
        std::size_t outLeft = buffer.size();
        iconv(converter, nullptr, nullptr, &out, &outLeft);
        output.append(buffer.data(), static_cast<qsizetype>(buffer.size() - outLeft));
    };
    while (inLeft > 0) {
        char *out = buffer.data();
        std::size_t outLeft = buffer.size();
        const std::size_t result = iconv(converter, &in, &inLeft, &out, &outLeft);
        output.append(buffer.data(), static_cast<qsizetype>(buffer.size() - outLeft));
        if (result != static_cast<std::size_t>(-1) || errno == E2BIG)
            continue;
        // EILSEQ or EINVAL: a sequence that cannot be converted.
        takeHeldBack();
        if (!fromUtf8Text) {
            output.append(keptByte(static_cast<unsigned char>(*in)));
            ++in;
            --inLeft;
            continue;
        }
        const auto lead = static_cast<unsigned char>(*in);
        std::size_t length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
        length = qMin(length, inLeft);
        const QString character = QString::fromUtf8(in, static_cast<qsizetype>(length));
        const char32_t code = character.isEmpty() ? 0 : character.at(0).unicode();
        if (character.size() == 1 && code >= keptByteBase && code <= keptByteBase + 0xFF)
            output.append(static_cast<char>(code - keptByteBase));
        else
            output.append('?');  // all the sets here are ASCII-based
        in += length;
        inLeft -= length;
    }
    takeHeldBack();
    iconv_close(converter);
    return output;
}

QByteArray oem720ToUtf8(const QByteArray &bytes)
{
    QString text;
    text.reserve(bytes.size());
    for (const char byte : bytes) {
        const auto value = static_cast<unsigned char>(byte);
        text.append(value < 0x80 ? QChar(value) : QChar(oem720[value - 0x80]));
    }
    return text.toUtf8();
}

QByteArray utf8ToOem720(const QByteArray &utf8Text)
{
    QByteArray bytes;
    for (const QChar character : QString::fromUtf8(utf8Text)) {
        if (character.unicode() < 0x80) {
            bytes.append(static_cast<char>(character.unicode()));
            continue;
        }
        char found = '?';
        for (std::size_t index = 0; index < oem720.size(); ++index) {
            if (oem720[index] == character.unicode()) {
                found = static_cast<char>(0x80 + index);
                break;
            }
        }
        bytes.append(found);
    }
    return bytes;
}

QString normalised(QString name)
{
    name = name.toUpper();
    name.remove(QLatin1Char('-'));
    name.remove(QLatin1Char('_'));
    name.remove(QLatin1Char(' '));
    if (name.startsWith(QLatin1String("IBM")))
        name.replace(0, 3, QStringLiteral("CP"));
    return name;
}

} // namespace

QStringList characterSets()
{
    QStringList sets;
    for (const auto &entry : characterSetTable())
        sets.append(entry.first);
    return sets;
}

bool isCharacterSet(const QString &encoding)
{
    return characterSets().contains(encoding);
}

bool isUnicode(const QString &encoding)
{
    return encoding == utf8 || encoding == utf8Bom || encoding == utf16BeBom || encoding == utf16LeBom
           || encoding == utf16Be || encoding == utf16Le;
}

QByteArray byteOrderMark(const QString &encoding)
{
    if (encoding == utf8Bom)
        return QByteArray("\xEF\xBB\xBF", 3);
    if (encoding == utf16BeBom)
        return QByteArray("\xFE\xFF", 2);
    if (encoding == utf16LeBom)
        return QByteArray("\xFF\xFE", 2);
    return {};
}

QByteArray toUtf8(const QByteArray &bytes, const QString &encoding)
{
    if (encoding == utf8 || encoding == utf8Bom)
        return bytes;
    if (encoding == utf16BeBom || encoding == utf16Be)
        return QStringDecoder(QStringConverter::Utf16BE).decode(bytes).operator QString().toUtf8();
    if (encoding == utf16LeBom || encoding == utf16Le)
        return QStringDecoder(QStringConverter::Utf16LE).decode(bytes).operator QString().toUtf8();
    if (encoding == QLatin1String("OEM 720"))
        return oem720ToUtf8(bytes);
    const QByteArray name = iconvName(encoding);
    return name.isEmpty() ? bytes : convert(bytes, name.constData(), "UTF-8");
}

QByteArray fromUtf8(const QByteArray &text, const QString &encoding)
{
    const QByteArray mark = byteOrderMark(encoding);
    if (encoding == utf8 || encoding == utf8Bom)
        return mark + text;
    if (encoding == utf16BeBom || encoding == utf16Be)
        return mark + QByteArray(QStringEncoder(QStringConverter::Utf16BE).encode(QString::fromUtf8(text)));
    if (encoding == utf16LeBom || encoding == utf16Le)
        return mark + QByteArray(QStringEncoder(QStringConverter::Utf16LE).encode(QString::fromUtf8(text)));
    if (encoding == QLatin1String("OEM 720"))
        return utf8ToOem720(text);
    const QByteArray name = iconvName(encoding);
    return name.isEmpty() ? text : convert(text, "UTF-8", name.constData());
}

QString shortName(const QString &encoding)
{
    static const QRegularExpression explanation(QStringLiteral(" (:|\\().*$"));
    return QString(encoding).remove(explanation);
}

bool canHold(const QByteArray &text, const QString &encoding)
{
    return isUnicode(encoding) || toUtf8(fromUtf8(text, encoding), encoding) == text;
}

QString fromName(const QString &name)
{
    const QString wanted = normalised(name);
    if (wanted == QLatin1String("UTF8") || wanted == QLatin1String("ASCII") || wanted == QLatin1String("USASCII"))
        return utf8;
    if (wanted == QLatin1String("WINDOWS1252") || wanted == QLatin1String("CP1252"))
        return ansi;
    for (const auto &[menuText, iconv] : characterSetTable()) {
        if (normalised(QString::fromLatin1(iconv)) == wanted || normalised(menuText) == wanted)
            return menuText;
    }
    // Other names for the same sets.
    static const std::vector<std::pair<QString, QString>> aliases{
        {QStringLiteral("SHIFTJIS"), QStringLiteral("Shift-JIS")}, {QStringLiteral("SJIS"), QStringLiteral("Shift-JIS")},
        {QStringLiteral("GB2312"), QStringLiteral("GB2312 (Simplified)")}, {QStringLiteral("GB18030"), QStringLiteral("GB2312 (Simplified)")},
        {QStringLiteral("UHC"), QStringLiteral("Windows 949")}, {QStringLiteral("MACCYRILLIC"), QStringLiteral("Macintosh")},
        {QStringLiteral("XMACCYRILLIC"), QStringLiteral("Macintosh")}, {QStringLiteral("LATIN1"), QStringLiteral("ISO 8859-1")},
        {QStringLiteral("BIG5HKSCS"), QStringLiteral("Big5 (Traditional)")},
    };
    for (const auto &[alias, menuText] : aliases) {
        if (alias == wanted)
            return menuText;
    }
    return {};
}

} // namespace chrono_text::encodings
