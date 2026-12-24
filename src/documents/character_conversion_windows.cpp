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


#include "documents/character_conversion.h"
#include "documents/character_tables_windows.h"

#include <QMutex>
#include <QString>

#include <windows.h>

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// character_conversion_windows.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Initial release: Windows, which has no iconv

namespace chrono_text::encodings {

namespace {

constexpr int firstUpper = 0x80;
constexpr int byteCount = 0x100;
constexpr int byteBits = 8;

// The sets with characters of two bytes are Windows's own code pages. EUC-KR is the part of 949 where both bytes are 0xA1 or more.
struct CodePage {
    const char *name;
    UINT number;
    int firstByte;
};

constexpr std::array codePages{CodePage{"BIG5", 950, 0x40}, CodePage{"GBK", 936, 0x40}, CodePage{"CP932", 932, 0x40}, CodePage{"CP949", 949, 0x40},
                               CodePage{"EUC-KR", 949, 0xA1}};

bool isKeptByte(char16_t character)
{
    return character >= keptByteBase && character < keptByteBase + byteCount;
}

class CharacterSet
{
public:
    explicit CharacterSet(const CharacterTable &table)
        : m_combines(qstrcmp(table.name, "WINDOWS-1258") == 0)
    {
        for (int byte = firstUpper; byte < byteCount; ++byte)
            setSingle(byte, table.upper[static_cast<std::size_t>(byte - firstUpper)]);
    }

    explicit CharacterSet(const CodePage &page)
        : m_pairs(byteCount * byteCount, none)
    {
        for (int byte = firstUpper; byte < byteCount; ++byte) {
            const char one = static_cast<char>(byte);
            if (IsDBCSLeadByteEx(page.number, static_cast<BYTE>(byte)) == 0) {
                // For a byte without a meaning Windows makes one up: a control character or a private one.
                const char16_t character = page.firstByte > firstUpper ? none : meaning(page.number, &one, 1);
                setSingle(byte, character < 0xA0 || QChar::category(character) == QChar::Other_PrivateUse ? none : character);
                continue;
            }
            for (int second = page.firstByte; second < byteCount && byte >= page.firstByte; ++second) {
                const std::array<char, 2> both{one, static_cast<char>(second)};
                const char16_t character = meaning(page.number, both.data(), 2);
                if (character == none || isKeptByte(character))
                    continue;
                const int code = (byte << byteBits) | second;
                m_pairs[static_cast<std::size_t>(code)] = character;
                // Some characters are there twice; the system knows which of them is written.
                if (quint16 &written = m_codes[character]; written == 0 || preferred(page.number, character) == code)
                    written = static_cast<quint16>(code);
            }
        }
    }

    QByteArray toUtf8(const QByteArray &bytes) const
    {
        QString text;
        text.reserve(bytes.size());
        for (qsizetype at = 0; at < bytes.size(); ++at) {
            const auto byte = static_cast<unsigned char>(bytes[at]);
            if (byte < firstUpper) {
                text.append(QChar(byte));
                continue;
            }
            if (!m_pairs.empty() && at + 1 < bytes.size()) {
                const char16_t character = m_pairs[static_cast<std::size_t>((byte << byteBits) | static_cast<unsigned char>(bytes[at + 1]))];
                if (character != none) {
                    text.append(QChar(character));
                    ++at;
                    continue;
                }
            }
            const char16_t character = m_single[byte];
            if (character == none)
                text.append(QChar(static_cast<char16_t>(keptByteBase + byte)));
            else if (!m_combines || !addAccent(text, character))
                text.append(QChar(character));
        }
        return text.toUtf8();
    }

    QByteArray fromUtf8(const QByteArray &utf8Text) const
    {
        const QString text = QString::fromUtf8(utf8Text);
        QByteArray bytes;
        bytes.reserve(text.size());
        for (qsizetype at = 0; at < text.size(); ++at) {
            const QChar character = text[at];
            if (character.unicode() < firstUpper) {
                bytes.append(static_cast<char>(character.unicode()));
            } else if (isKeptByte(character.unicode())) {
                bytes.append(static_cast<char>(character.unicode() - keptByteBase));
            } else if (!addCode(bytes, character)) {
                // A letter with two accents is written as the letter with one, and the other after it.
                const QString parts = m_combines ? character.decomposition() : QString();
                if (parts.size() == 2 && hasCode(parts[0]) && hasCode(parts[1])) {
                    addCode(bytes, parts[0]);
                    addCode(bytes, parts[1]);
                } else {
                    bytes.append('?');  // all the sets here are ASCII-based
                }
                if (character.isHighSurrogate() && at + 1 < text.size() && text[at + 1].isLowSurrogate())
                    ++at;  // one character, one "?"
            }
        }
        return bytes;
    }

private:
    static char16_t meaning(UINT page, const char *bytes, int size)
    {
        std::array<wchar_t, 2> found{};
        return MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, bytes, size, found.data(), 2) == 1 ? static_cast<char16_t>(found[0]) : none;
    }

    static int preferred(UINT page, char16_t character)
    {
        const auto wide = static_cast<wchar_t>(character);
        std::array<char, 2> bytes{};
        if (WideCharToMultiByte(page, 0, &wide, 1, bytes.data(), 2, nullptr, nullptr) != 2)
            return 0;
        return (static_cast<unsigned char>(bytes[0]) << byteBits) | static_cast<unsigned char>(bytes[1]);
    }

    void setSingle(int byte, char16_t character)
    {
        m_single[static_cast<std::size_t>(byte)] = character;
        if (character != none)
            m_codes[character] = static_cast<quint16>(byte);
    }

    bool hasCode(QChar character) const { return character.unicode() < firstUpper || m_codes[character.unicode()] != 0; }

    bool addCode(QByteArray &bytes, QChar character) const
    {
        if (!hasCode(character))
            return false;
        const quint16 code = character.unicode() < firstUpper ? character.unicode() : m_codes[character.unicode()];
        if (code >= byteCount)
            bytes.append(static_cast<char>(code >> byteBits));
        bytes.append(static_cast<char>(code & 0xFF));
        return true;
    }

    // An accent after its letter becomes one character with it. Where the set has that character itself they stay two: else the file would change.
    bool addAccent(QString &text, char16_t accent) const
    {
        if (text.isEmpty() || QChar::category(accent) != QChar::Mark_NonSpacing)
            return false;
        const QString one = QString(text.back()).append(QChar(accent)).normalized(QString::NormalizationForm_C);
        if (one.size() != 1 || hasCode(one[0]))
            return false;
        text.back() = one[0];
        return true;
    }

    std::array<char16_t, byteCount> m_single{};
    std::vector<char16_t> m_pairs;                                  // by both bytes; empty: a set of one byte
    std::vector<quint16> m_codes = std::vector<quint16>(0x10000);  // of each character; 0: the set doesn't have it
    bool m_combines = false;                                       // accents come after their letter
};

// Made once, when it is needed first; files are read in several threads.
const CharacterSet *characterSet(const char *name)
{
    static QMutex mutex;
    static std::map<QByteArray, std::unique_ptr<const CharacterSet>> made;
    const QMutexLocker locker(&mutex);
    std::unique_ptr<const CharacterSet> &set = made[QByteArray(name)];
    if (set == nullptr) {
        const auto isWanted = [name](const auto &each) { return qstrcmp(each.name, name) == 0; };
        if (const auto table = std::find_if(characterTables.begin(), characterTables.end(), isWanted); table != characterTables.end())
            set = std::make_unique<const CharacterSet>(*table);
        else if (const auto page = std::find_if(codePages.begin(), codePages.end(), isWanted); page != codePages.end())
            set = std::make_unique<const CharacterSet>(*page);
    }
    return set.get();
}

} // namespace

QByteArray convert(const QByteArray &input, const char *from, const char *to)
{
    const bool isWritten = qstrcmp(from, "UTF-8") == 0;
    const CharacterSet *set = characterSet(isWritten ? to : from);
    if (set == nullptr)
        return input;
    return isWritten ? set->fromUtf8(input) : set->toUtf8(input);
}

} // namespace chrono_text::encodings
