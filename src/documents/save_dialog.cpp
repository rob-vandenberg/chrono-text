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

#include "documents/save_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGridLayout>
#include <QLineEdit>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// save_dialog.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

SaveDialog::SaveDialog(QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy, const SaveTypes &types)
    : QFileDialog(parent, title)
    , m_types(types.all)
    , m_lastLanguage(types.ofLanguage)
{
    setOption(QFileDialog::DontUseNativeDialog);
    setAcceptMode(QFileDialog::AcceptSave);
    setFileMode(QFileDialog::AnyFile);
    m_list = findChild<QComboBox *>(QStringLiteral("fileTypeCombo"));
    m_name = findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
    setFileTypes(*this, m_types);
    if (!suggestedPath.isEmpty())
        selectFile(suggestedPath);
    m_append = addCheckBox(QCoreApplication::translate("Documents", "Append extension"));
    m_append->setChecked(types.appendsExtension);
    if (isCopy)
        m_openCopy = addCheckBox(QCoreApplication::translate("Documents", "Open the copy after saving"));
    if (types.appendsExtension && !types.startsWithAll)
        showType(m_lastLanguage);
    m_list->installEventFilter(this);
    connect(m_list, &QComboBox::activated, this, &SaveDialog::takeType);  // after Qt's own answer
    connect(m_append, &QCheckBox::toggled, this, &SaveDialog::takeAppend);
}

QCheckBox *SaveDialog::addCheckBox(const QString &text)
{
    auto *checkBox = new QCheckBox(text, this);
    if (auto *grid = qobject_cast<QGridLayout *>(layout()))
        grid->addWidget(checkBox, grid->rowCount(), 0, 1, grid->columnCount());
    return checkBox;
}

SaveChoice SaveDialog::choice() const
{
    SaveChoice choice;
    if (result() == QDialog::Accepted && !selectedFiles().isEmpty())
        choice.path = selectedFiles().constFirst();
    choice.openCopy = m_openCopy != nullptr && m_openCopy->isChecked();
    if (m_isAppendChanged)
        choice.appendsExtension = m_append->isChecked();
    return choice;
}

void SaveDialog::accept()
{
    // Qt adds it to a name without one, and then asks about the file with that name when it exists. The name of a folder
    // goes into that folder.
    const bool isFolder = QFileInfo(directory().absoluteFilePath(m_name->text())).isDir();
    const QStringList &extensions = m_types[static_cast<std::size_t>(m_type)].extensions;
    setDefaultSuffix(m_append->isChecked() && !isFolder && !extensions.isEmpty() ? extensions.constFirst() : QString());
    QFileDialog::accept();
}

bool SaveDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_list && (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::KeyPress || event->type() == QEvent::Wheel))
        m_nameBefore = m_name->text();
    return QFileDialog::eventFilter(watched, event);
}

void SaveDialog::takeType(int index)
{
    // Qt has changed the extension already, but also that of the same type chosen again, and the whole of a name like ".bashrc".
    const QFileInfo before(m_nameBefore);
    const bool isSame = index == m_type;
    if (isSame || before.completeBaseName().isEmpty())
        m_name->setText(m_nameBefore);
    m_type = index;
    if (index == 0 || isSame)
        return;
    m_lastLanguage = index;
    if (!m_append->isChecked()) {
        const QSignalBlocker quiet(m_append);
        m_append->setChecked(true);
        m_isAppendChanged = true;
    }
}

void SaveDialog::takeAppend(bool isOn)
{
    m_isAppendChanged = true;
    showType(isOn ? m_lastLanguage : 0);
}

void SaveDialog::showType(int index)
{
    const QString name = m_name->text();
    selectNameFilter(m_types[static_cast<std::size_t>(index)].text);
    m_name->setText(name);
    m_type = index;
}

} // namespace chrono_text
