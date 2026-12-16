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

#include "import_export/import_choices.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QGridLayout>

// --- Version ------------------------------------------------------------
// import_choices.cpp 0.2.105

// --- Version history ----------------------------------------------------
// v0.2.105: Initial release

namespace chrono_text {

void addImportChoices(QFileDialog &dialog, ImportChoices &choices)
{
    choices = {};
    const auto add = [&dialog](const char *name, const char *text, const char *tip) {
        auto *box = new QCheckBox(QCoreApplication::translate("Import", text), &dialog);
        box->setObjectName(QLatin1String(name));
        box->setToolTip(QCoreApplication::translate("Import", tip));
        if (auto *grid = qobject_cast<QGridLayout *>(dialog.layout()))
            grid->addWidget(box, grid->rowCount(), 0, 1, grid->columnCount());
        return box;
    };
    QCheckBox *overwrite = add("overwriteKeys", QT_TRANSLATE_NOOP("Import", "Overwrite existing keys"),
                               QT_TRANSLATE_NOOP("Import", "On: the file wins; another command that has the same key loses it. Off: your keys stay; a key from the file only comes in "
                                                           "when it is free."));
    QCheckBox *clear = add("clearShortcuts", QT_TRANSLATE_NOOP("Import", "Clear existing shortcuts before import"),
                           QT_TRANSLATE_NOOP("Import", "All shortcuts go back to how they were when Chrono Text was installed. Then the file is imported."));
    overwrite->setChecked(choices.overwrites);
    clear->setChecked(choices.clears);
    QObject::connect(overwrite, &QCheckBox::toggled, &dialog, [&choices](bool isOn) { choices.overwrites = isOn; });
    QObject::connect(clear, &QCheckBox::toggled, &dialog, [&choices, overwrite, before = choices.overwrites](bool isOn) mutable {
        choices.clears = isOn;
        if (isOn)
            before = overwrite->isChecked();
        overwrite->setChecked(isOn || before);
        overwrite->setEnabled(!isOn);
    });
}

} // namespace chrono_text
