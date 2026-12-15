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

#include "settings_pages/new_files_page.h"

#include "documents/languages.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// new_files_page.cpp 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

NewFilesPage::NewFilesPage(FileCommands &files, QSettings &settings)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "New files"), {QStringLiteral("New Document")}, files, settings)
{
    QVBoxLayout *start = group(QT_TRANSLATE_NOOP("Settings", "A new file starts with"));
    m_lineEnding = shortChoice(start, QT_TRANSLATE_NOOP("Settings", "Line ending:"),
                               {QT_TRANSLATE_NOOP("Settings", "Windows (CR LF)"), QT_TRANSLATE_NOOP("Settings", "Unix (LF)"), QT_TRANSLATE_NOOP("Settings", "Macintosh (CR)")}, 1);
    m_encoding = list(start, QT_TRANSLATE_NOOP("Settings", "Encoding:"), {}, -1);
    m_encoding->addItems(newFileEncodings());
    m_language = list(start, QT_TRANSLATE_NOOP("Settings", "Language:"), {}, -1);
    for (const LanguageInfo &language : languages::all())
        m_language->addItem(QString(), language.name);
    nameLanguages();
    QVBoxLayout *name = group(QT_TRANSLATE_NOOP("Settings", "Name"));
    m_firstLine = tick(name, QT_TRANSLATE_NOOP("Settings", "The first line becomes the tab's name"));
    QVBoxLayout *ansi = group(QT_TRANSLATE_NOOP("Settings", "Files without special characters"));
    m_ascii = tick(ansi, QT_TRANSLATE_NOOP("Settings", "Open ANSI files as UTF-8"));

    showInUse();
    connect(m_lineEnding, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    for (QComboBox *list : {m_encoding, m_language})
        connect(list, &QComboBox::currentIndexChanged, this, &NewFilesPage::take);
    for (QCheckBox *box : {m_ascii, m_firstLine})
        connect(box, &QCheckBox::toggled, this, &NewFilesPage::take);
}

void NewFilesPage::show(const FileSettings &files)
{
    m_lineEnding->button(static_cast<int>(files.lineEnding))->setChecked(true);
    m_encoding->setCurrentText(files.encoding);
    m_ascii->setChecked(files.opensAsciiAsUtf8);
    m_language->setCurrentIndex(m_language->findData(files.language));
    m_firstLine->setChecked(files.firstLineNamesTab);
}

void NewFilesPage::read(FileSettings &files) const
{
    files.lineEnding = static_cast<FileSettings::LineEnding>(m_lineEnding->checkedId());
    files.encoding = m_encoding->currentText();
    files.opensAsciiAsUtf8 = m_ascii->isChecked();
    files.language = m_language->currentData().toString();
    files.firstLineNamesTab = m_firstLine->isChecked();
}

void NewFilesPage::changeEvent(QEvent *event)
{
    FilesPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        nameLanguages();
}

void NewFilesPage::nameLanguages()
{
    for (int index = 0; index < m_language->count(); ++index)
        m_language->setItemText(index, QCoreApplication::translate("Menu", languages::find(m_language->itemData(index).toString())->menuText));
}

} // namespace chrono_text
