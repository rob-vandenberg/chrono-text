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

#include "settings_pages/large_files_page.h"

#include <QCheckBox>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// large_files_page.cpp 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: The settings work
// v0.1.55: Initial release

namespace chrono_text {

LargeFilesPage::LargeFilesPage(FileCommands &files, QSettings &settings)
    : FilesPage(QT_TRANSLATE_NOOP("Settings", "Large files"), {QStringLiteral("Performance")}, files, settings)
{
    QVBoxLayout *limits = group(QT_TRANSLATE_NOOP("Settings", "Limits"));
    m_limits = tick(limits, QT_TRANSLATE_NOOP("Settings", "Limit what large files do"), true);
    m_from = number(limits, QT_TRANSLATE_NOOP("Settings", "From:"), QT_TRANSLATE_NOOP("Settings", "MB"), 1, FileSettings::mostLargeFrom, 1, Place::Indented);
    m_noWrap = tick(limits, QT_TRANSLATE_NOOP("Settings", "Turn word wrap off"), true, Place::Indented);
    QVBoxLayout *on = group(QT_TRANSLATE_NOOP("Settings", "Leave on in large files"));
    m_matching = tick(on, QT_TRANSLATE_NOOP("Settings", "Matching brackets"));
    m_completion = tick(on, QT_TRANSLATE_NOOP("Settings", "Completion"));
    m_sameWord = tick(on, QT_TRANSLATE_NOOP("Settings", "Highlighting the same word"));
    m_links = tick(on, QT_TRANSLATE_NOOP("Settings", "Links"));
    note(on, QT_TRANSLATE_NOOP("Settings", "The limits count when a file is opened."));
    QVBoxLayout *huge = group(QT_TRANSLATE_NOOP("Settings", "Files of 2 GB and more"));
    m_huge = tick(huge, QT_TRANSLATE_NOOP("Settings", "Open them without a warning"));
    showInUse();
    for (QCheckBox *box : {m_limits, m_noWrap, m_matching, m_completion, m_sameWord, m_links, m_huge})
        connect(box, &QCheckBox::toggled, this, &LargeFilesPage::take);
    connect(m_from, &QSpinBox::valueChanged, this, &LargeFilesPage::take);
}

void LargeFilesPage::show(const FileSettings &files)
{
    m_limits->setChecked(files.limitsLargeFiles);
    m_from->setValue(files.largeFrom);
    m_noWrap->setChecked(files.largeHasNoWrap);
    m_matching->setChecked(files.largeHasMatching);
    m_completion->setChecked(files.largeHasCompletion);
    m_sameWord->setChecked(files.largeHasSameWord);
    m_links->setChecked(files.largeHasLinks);
    m_huge->setChecked(files.opensHugeWithoutAsking);
}

void LargeFilesPage::read(FileSettings &files) const
{
    files.limitsLargeFiles = m_limits->isChecked();
    files.largeFrom = m_from->value();
    files.largeHasNoWrap = m_noWrap->isChecked();
    files.largeHasMatching = m_matching->isChecked();
    files.largeHasCompletion = m_completion->isChecked();
    files.largeHasSameWord = m_sameWord->isChecked();
    files.largeHasLinks = m_links->isChecked();
    files.opensHugeWithoutAsking = m_huge->isChecked();
}

void LargeFilesPage::showUsable()
{
    setUsable(m_from, m_limits->isChecked());
    for (QCheckBox *box : {m_noWrap, m_matching, m_completion, m_sameWord, m_links})
        setUsable(box, m_limits->isChecked());
}

} // namespace chrono_text
