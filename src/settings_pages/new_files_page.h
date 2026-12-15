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

#include "settings_pages/files_page.h"

class QButtonGroup;
class QCheckBox;
class QComboBox;

// --- Version ------------------------------------------------------------
// new_files_page.h 0.1.55

// --- Version history ----------------------------------------------------
// v0.1.55: Initial release

namespace chrono_text {

// Files › New files: how a new file starts.
class NewFilesPage : public FilesPage
{
    Q_OBJECT

public:
    NewFilesPage(FileCommands &files, QSettings &settings);

    QButtonGroup *lineEndingChoice() const { return m_lineEnding; }
    QComboBox *encodingList() const { return m_encoding; }
    QCheckBox *asciiBox() const { return m_ascii; }
    QComboBox *languageList() const { return m_language; }
    QCheckBox *firstLineBox() const { return m_firstLine; }

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void changeEvent(QEvent *event) override;

private:
    void nameLanguages();

    QButtonGroup *m_lineEnding;
    QComboBox *m_encoding;
    QCheckBox *m_ascii;
    QComboBox *m_language;
    QCheckBox *m_firstLine;
};

} // namespace chrono_text
