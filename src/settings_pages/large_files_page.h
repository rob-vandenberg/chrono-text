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

class QCheckBox;
class QSpinBox;

// --- Version ------------------------------------------------------------
// large_files_page.h 0.2.92

// --- Version history ----------------------------------------------------
// v0.2.92: The settings work
// v0.1.55: Initial release

namespace chrono_text {

// Files › Large files: what they do without.
class LargeFilesPage : public FilesPage
{
    Q_OBJECT

public:
    LargeFilesPage(FileCommands &files, QSettings &settings);

    QCheckBox *limitBox() const { return m_limits; }
    QSpinBox *fromBox() const { return m_from; }
    QCheckBox *noWrapBox() const { return m_noWrap; }
    QCheckBox *matchingBox() const { return m_matching; }
    QCheckBox *completionBox() const { return m_completion; }
    QCheckBox *sameWordBox() const { return m_sameWord; }
    QCheckBox *linksBox() const { return m_links; }
    QCheckBox *hugeBox() const { return m_huge; }

protected:
    void show(const FileSettings &files) override;
    void read(FileSettings &files) const override;
    void showUsable() override;

private:
    QCheckBox *m_limits;
    QSpinBox *m_from;
    QCheckBox *m_noWrap;
    QCheckBox *m_matching;
    QCheckBox *m_completion;
    QCheckBox *m_sameWord;
    QCheckBox *m_links;
    QCheckBox *m_huge;
};

} // namespace chrono_text
