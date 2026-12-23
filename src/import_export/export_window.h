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

#include "chrono/dialog/c_dialog_window.h"
#include "chrono_library.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <functional>
#include <utility>
#include <vector>

class QLabel;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// export_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: Initial release

namespace chrono_text {

class PartTick;

struct ExportedFile {
    QString name;
    QByteArray text;
};

// What the user can tick in the window Export, and the files it becomes; without files it can't be ticked.
struct ExportPart {
    QString name;
    QString note;
    std::vector<ExportedFile> files;
};

// The window Export: what goes into files, and the folder for them. It writes them itself, and is accepted when all are written.
class ExportWindow : public CDialogWindow
{
    Q_OBJECT

public:
    struct Texts {
        QString title;
        QString sentence;
    };
    ExportWindow(const Texts &texts, std::vector<ExportPart> parts, const QString &folder, QWidget *parent = nullptr);

    QString folder() const;
    const std::vector<PartTick *> &ticks() const { return m_ticks; }
    QLineEdit *folderField() const { return m_folder; }
    QPushButton *browseButton() const { return m_browse; }
    QPushButton *exportButton() const { return m_export; }
    QPushButton *cancelButton() const { return m_cancel; }
    // The names of the files that will be written.
    QStringList fileNames() const;
    QLabel *fileList() const { return m_files; }
    // Asks for a folder; empty when cancelled. The tests put their own in its place.
    using FolderChooser = std::function<QString(QWidget *parent, const QString &folder)>;
    void setFolderChooser(FolderChooser chooser) { m_chooseFolder = std::move(chooser); }

private:
    void accept() override;
    std::vector<const ExportedFile *> chosen() const;
    void showFiles();
    bool mayReplace(const std::vector<const ExportedFile *> &files);

    std::vector<ExportPart> m_parts;
    std::vector<PartTick *> m_ticks;
    FolderChooser m_chooseFolder;
    QLineEdit *m_folder;
    QPushButton *m_browse;
    QLabel *m_files;
    QPushButton *m_export;
    QPushButton *m_cancel;
};

} // namespace chrono_text
