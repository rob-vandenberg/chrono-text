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

#include "windows_words.h"

#include <QCoreApplication>
#include <QHash>
#include <QString>
#include <QTranslator>

// --- Version ------------------------------------------------------------
// windows_words.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

namespace {

class WindowsWords : public QTranslator
{
public:
    bool isEmpty() const override { return false; }

    QString translate(const char *context, const char *text, const char *, int) const override
    {
        if (context == nullptr || text == nullptr || qstrcmp(context, "Windows") == 0)
            return {};
        static const QHash<QByteArray, const char *> words{
            {"Move to &Trash", QT_TRANSLATE_NOOP("Windows", "Move &to Recycle Bin")},
            {"Move to Trash", QT_TRANSLATE_NOOP("Windows", "Move to Recycle Bin")},
            {"Move \"%1\" to the trash?", QT_TRANSLATE_NOOP("Windows", "Move \"%1\" to the Recycle Bin?")},
            {"\"%1\" can't be moved to the trash. Perhaps its drive has no trash, or you may not change its folder. The file is still there.",
             QT_TRANSLATE_NOOP("Windows", "\"%1\" can't be moved to the Recycle Bin. Perhaps its drive has none, or you may not change its folder. The file is still there.")},
            {"File Manager", QT_TRANSLATE_NOOP("Windows", "File Explorer")},
            {"&File Manager", QT_TRANSLATE_NOOP("Windows", "&File Explorer")},
            {"Open in File Manager", QT_TRANSLATE_NOOP("Windows", "Open in File Explorer")},
            {"Open Containing Folder in File Manager", QT_TRANSLATE_NOOP("Windows", "Open Containing Folder in File Explorer")},
            {"The desktop's accent color", QT_TRANSLATE_NOOP("Windows", "The accent color of Windows")},
            {"Chrono Text is the program your desktop uses for \"%1\".", QT_TRANSLATE_NOOP("Windows", "Chrono Text is the program Windows uses for \"%1\".")},
        };
        const char *word = words.value(text, nullptr);
        return word == nullptr ? QString() : QCoreApplication::translate("Windows", word);
    }
};

} // namespace

void useWindowsWords()
{
    static WindowsWords words;
    // The one that is installed last goes first.
    QCoreApplication::removeTranslator(&words);
    QCoreApplication::installTranslator(&words);
}

} // namespace chrono_text
