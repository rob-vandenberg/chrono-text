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
#include "files_on_disk/file_types_windows.h"

#include <QDir>
#include <QFileInfo>

#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>

#include <array>
#include <optional>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// file_types_windows.cpp 1.3.182

// --- Version history ----------------------------------------------------
// v1.3.182: Initial release: an extension is taken over and given back

namespace chrono_text {

namespace {

const QString classes = QStringLiteral("Software\\Classes\\");

const wchar_t *wide(const QString &text)
{
    return reinterpret_cast<const wchar_t *>(text.utf16());
}

bool isSame(const QString &one, const QString &other)
{
    return one.compare(other, Qt::CaseInsensitive) == 0;
}

// A text in the registry; none when it isn't there. An empty name is the default value of the key.
std::optional<QString> textAt(HKEY root, const QString &key, const QString &name = {})
{
    DWORD bytes = 0;
    if (RegGetValueW(root, wide(key), wide(name), RRF_RT_REG_SZ, nullptr, nullptr, &bytes) != ERROR_SUCCESS)
        return std::nullopt;
    std::vector<wchar_t> text(bytes / sizeof(wchar_t) + 1);
    if (RegGetValueW(root, wide(key), wide(name), RRF_RT_REG_SZ, nullptr, text.data(), &bytes) != ERROR_SUCCESS)
        return std::nullopt;
    return QString::fromWCharArray(text.data());
}

bool write(const QString &key, const QString &name, const QString &text)
{
    const auto bytes = static_cast<DWORD>((text.size() + 1) * qsizetype(sizeof(wchar_t)));
    return RegSetKeyValueW(HKEY_CURRENT_USER, wide(key), wide(name), REG_SZ, wide(text), bytes) == ERROR_SUCCESS;
}

void removeWhenEmpty(const QString &key)
{
    HKEY opened = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, wide(key), 0, KEY_READ, &opened) != ERROR_SUCCESS)
        return;
    DWORD keys = 1;
    DWORD values = 1;
    RegQueryInfoKeyW(opened, nullptr, nullptr, nullptr, &keys, nullptr, nullptr, &values, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(opened);
    if (keys == 0 && values == 0)
        RegDeleteKeyW(HKEY_CURRENT_USER, wide(key));
}

// The value goes, and its key too when nothing else is in it.
bool remove(const QString &key, const QString &name)
{
    const LSTATUS result = RegDeleteKeyValueW(HKEY_CURRENT_USER, wide(key), wide(name));
    removeWhenEmpty(key);
    return result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND;
}

// What Windows says of the entry of a program, a key in HKEY_CLASSES_ROOT; empty when it knows nothing. It is never asked about an extension: it
// can make a key for that in the registry, and only looking must change nothing.
QString ask(ASSOCSTR what, const QString &entry)
{
    HKEY opened = nullptr;
    if (entry.isEmpty() || RegOpenKeyExW(HKEY_CLASSES_ROOT, wide(entry), 0, KEY_READ, &opened) != ERROR_SUCCESS)
        return {};
    std::array<wchar_t, 2048> text{};
    auto size = static_cast<DWORD>(text.size());
    const HRESULT result = AssocQueryStringByKeyW(ASSOCF_INIT_IGNOREUNKNOWN, what, opened, nullptr, text.data(), &size);
    RegCloseKey(opened);
    return FAILED(result) ? QString() : QString::fromWCharArray(text.data());
}

// The name of a program by its entry: its description, else the name of its file, else that of the entry.
QString nameOf(const QString &entry)
{
    QString name = ask(ASSOCSTR_FRIENDLYAPPNAME, entry);
    if (name.isEmpty()) {
        const QString file = ask(ASSOCSTR_EXECUTABLE, entry);
        name = file.startsWith(QLatin1Char('%')) ? QStringLiteral("Windows") : QFileInfo(file).completeBaseName();  // a script: Windows runs it itself
    }
    return name.isEmpty() ? entry : name;
}

bool isEntry(const QString &entry)
{
    HKEY opened = nullptr;
    if (entry.isEmpty() || RegOpenKeyExW(HKEY_CLASSES_ROOT, wide(entry), 0, KEY_READ, &opened) != ERROR_SUCCESS)
        return false;
    RegCloseKey(opened);
    return true;
}

// The entry of a program can outlive the program.
bool isThere(const QString &entry)
{
    const QString file = ask(ASSOCSTR_EXECUTABLE, entry);
    if (!file.isEmpty())
        return !QDir::isAbsolutePath(file) || QFileInfo::exists(file);
    return !ask(ASSOCSTR_DELEGATEEXECUTE, entry).isEmpty();  // an app of the Microsoft Store has no file
}

// What the user chose in Windows. It counts only with its Hash, which Windows alone can make. A newer Windows 11 keeps the choice under
// UserChoiceLatest, its program one key deeper, and leaves the old one as it was: that doesn't count any more.
QString choiceFor(const QString &choices, const QString &dotted)
{
    const QString key = choices + QLatin1Char('\\') + dotted;
    const QString latest = key + QStringLiteral("\\UserChoiceLatest");
    const QString old = key + QStringLiteral("\\UserChoice");
    for (const auto &[hash, program] : {std::pair(latest, latest + QStringLiteral("\\ProgId")), std::pair(old, old)}) {
        const QString entry = textAt(HKEY_CURRENT_USER, program, QStringLiteral("ProgId")).value_or(QString());
        if (!entry.isEmpty() && !textAt(HKEY_CURRENT_USER, hash, QStringLiteral("Hash")).value_or(QString()).isEmpty())
            return entry;
    }
    return {};
}

// The programs that offer themselves for an extension, in the order of Windows.
QStringList offersFor(const QString &dotted)
{
    QStringList offers;
    HKEY opened = nullptr;
    if (RegOpenKeyExW(HKEY_CLASSES_ROOT, wide(dotted + QStringLiteral("\\OpenWithProgids")), 0, KEY_READ, &opened) != ERROR_SUCCESS)
        return offers;
    std::array<wchar_t, 1024> name{};
    auto size = static_cast<DWORD>(name.size());
    for (DWORD index = 0; RegEnumValueW(opened, index, name.data(), &size, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; ++index) {
        if (size > 0)
            offers << QString::fromWCharArray(name.data());
        size = static_cast<DWORD>(name.size());
    }
    RegCloseKey(opened);
    return offers;
}

// The entry of the program that opens an extension when the user chose none, as Windows finds it: the ordinary default, or without one the first
// program that offers itself; else that of the kind of file, such as text. Empty when there is none.
QString entryFor(const QString &dotted)
{
    const QString usual = textAt(HKEY_CLASSES_ROOT, dotted).value_or(QString());
    QStringList possible = isEntry(usual) ? QStringList{usual} : offersFor(dotted);
    const QString kinds = QStringLiteral("SystemFileAssociations\\");
    possible << kinds + dotted;
    if (const QString kind = textAt(HKEY_CLASSES_ROOT, dotted, QStringLiteral("PerceivedType")).value_or(QString()); !kind.isEmpty())
        possible << kinds + kind;
    for (const QString &each : std::as_const(possible)) {
        if (isThere(each))
            return each;
    }
    return {};
}

} // namespace

bool FileTypesOfWindows::isInstalled() const
{
    return isThere(m_names.document);
}

FileTypesOfWindows::State FileTypesOfWindows::stateOf(const QString &extension) const
{
    const QString dotted = QLatin1Char('.') + extension;
    const QString choice = choiceFor(m_names.choices, dotted);
    State state;
    // A choice whose program is gone isn't followed: Windows goes back to the ordinary default.
    state.isChosen = isThere(choice);
    const QString inUse = state.isChosen ? choice : entryFor(dotted);
    state.isOurs = state.isChosen ? isSame(choice, m_names.document) || isSame(choice, m_names.application)
                                  : isSame(textAt(HKEY_CURRENT_USER, classes + dotted).value_or(QString()), m_names.document);
    // Where nobody set a program, Windows opens the file with the first one that offers itself. When that is Chrono Text, no program has it yet.
    if (!inUse.isEmpty() && (state.isOurs || !isSame(inUse, m_names.document)))
        state.program = nameOf(inUse);
    return state;
}

bool FileTypesOfWindows::take(const QString &extension) const
{
    const QString dotted = QLatin1Char('.') + extension;
    const std::optional<QString> former = textAt(HKEY_CURRENT_USER, classes + dotted);
    if (former.has_value() && isSame(*former, m_names.document))
        return true;
    // First the former program is kept, then the extension is taken: stopped halfway, nothing is lost. One of all users isn't written down: it
    // counts again by itself once ours is gone.
    const bool isKept = former.value_or(QString()).isEmpty() ? remove(m_names.formerPrograms, dotted) : write(m_names.formerPrograms, dotted, *former);
    return isKept && write(classes + dotted, {}, m_names.document);
}

bool FileTypesOfWindows::giveBack(const QString &extension) const
{
    const QString dotted = QLatin1Char('.') + extension;
    const QString key = classes + dotted;
    if (isSame(textAt(HKEY_CURRENT_USER, key).value_or(QString()), m_names.document)) {
        const QString former = textAt(HKEY_CURRENT_USER, m_names.formerPrograms, dotted).value_or(QString());
        if (!(isThere(former) ? write(key, {}, former) : remove(key, {})))
            return false;
    }
    return remove(m_names.formerPrograms, dotted);
}

bool FileTypesOfWindows::change(const QStringList &taken, const QStringList &givenBack)
{
    bool isDone = true;
    for (const QString &extension : taken)
        isDone = take(extension) && isDone;
    for (const QString &extension : givenBack)
        isDone = giveBack(extension) && isDone;
    removeWhenEmpty(m_names.formerPrograms.section(QLatin1Char('\\'), 0, -2));
    if (!taken.isEmpty() || !givenBack.isEmpty())
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return isDone;
}

bool FileTypesOfWindows::giveAllBack()
{
    QStringList taken;
    HKEY opened = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Classes", 0, KEY_READ, &opened) != ERROR_SUCCESS)
        return false;
    std::array<wchar_t, 256> name{};  // the longest name of a key
    auto size = static_cast<DWORD>(name.size());
    for (DWORD index = 0; RegEnumKeyExW(opened, index, name.data(), &size, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS; ++index) {
        const QString key = QString::fromWCharArray(name.data());
        if (key.startsWith(QLatin1Char('.')) && isSame(textAt(HKEY_CURRENT_USER, classes + key).value_or(QString()), m_names.document))
            taken << key.mid(1);
        size = static_cast<DWORD>(name.size());
    }
    RegCloseKey(opened);
    const bool isDone = change({}, taken);
    // What is left is of extensions that another program took since: they stay with it.
    RegDeleteKeyW(HKEY_CURRENT_USER, wide(m_names.formerPrograms));
    removeWhenEmpty(m_names.formerPrograms.section(QLatin1Char('\\'), 0, -2));
    return isDone;
}

} // namespace chrono_text
