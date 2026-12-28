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

#include "settings_pages/compare_page.h"

#include "compare/compare_commands.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// compare_page.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

ComparePage::ComparePage(CompareCommands &compare, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Compare"), {QStringLiteral("Diff"), QStringLiteral("Difference")})
    , m_compare(compare)
    , m_settings(settings)
    , m_saved(compare.settings())
{
    QVBoxLayout *files = group(QT_TRANSLATE_NOOP("Settings", "Files"));
    m_first = shortChoice(files, QT_TRANSLATE_NOOP("Settings", "First is:"), {QT_TRANSLATE_NOOP("Settings", "Old file"), QT_TRANSLATE_NOOP("Settings", "New file")}, 0);
    m_place = shortChoice(files, QT_TRANSLATE_NOOP("Settings", "Old file position:"), {QT_TRANSLATE_NOOP("Settings", "Left or top"), QT_TRANSLATE_NOOP("Settings", "Right or bottom")}, 0);
    m_tab = shortChoice(files, QT_TRANSLATE_NOOP("Settings", "Without a first file, compare with:"),
                        {QT_TRANSLATE_NOOP("Settings", "Previous tab"), QT_TRANSLATE_NOOP("Settings", "Next tab")}, 0);
    m_encodings = tick(files, QT_TRANSLATE_NOOP("Settings", "Warn when the encodings differ"));
    QVBoxLayout *differences = group(QT_TRANSLATE_NOOP("Settings", "Differences"));
    m_wrap = tick(differences, QT_TRANSLATE_NOOP("Settings", "Wrap around differences"));
    m_again = tick(differences, QT_TRANSLATE_NOOP("Settings", "Go to the first difference after comparing again"));
    m_compact = tick(differences, QT_TRANSLATE_NOOP("Settings", "Compact navigation bar"));

    use(m_saved);
    for (const QButtonGroup *choice : {m_first, m_place, m_tab})
        connect(choice, &QButtonGroup::idToggled, this, &ComparePage::take);
    for (const QCheckBox *box : {m_encodings, m_wrap, m_again, m_compact})
        connect(box, &QCheckBox::toggled, this, &ComparePage::take);
}

bool ComparePage::hasChanges() const
{
    return !(m_compare.settings() == m_saved);
}

void ComparePage::save()
{
    m_saved = m_compare.settings();
    keepCompareSettings(m_settings, m_saved);
}

void ComparePage::revert()
{
    use(m_saved);
}

void ComparePage::restoreDefaults()
{
    use({});
}

void ComparePage::write(QSettings &settings) const
{
    keepCompareSettings(settings, m_compare.settings());
}

void ComparePage::load(const QSettings &settings)
{
    use(keptCompareSettings(&settings));
}

void ComparePage::use(const CompareSettings &compare)
{
    m_isShowing = true;
    m_first->button(compare.firstIsNew ? 1 : 0)->setChecked(true);
    m_place->button(compare.showsOldLast ? 1 : 0)->setChecked(true);
    m_tab->button(compare.takesNextTab ? 1 : 0)->setChecked(true);
    m_encodings->setChecked(compare.warnsAboutEncodings);
    m_wrap->setChecked(compare.wrapsAround);
    m_again->setChecked(compare.goesToFirstAgain);
    m_compact->setChecked(compare.hasCompactBar);
    m_isShowing = false;
    take();
}

void ComparePage::take()
{
    if (m_isShowing)
        return;
    m_compare.setSettings({.firstIsNew = m_first->checkedId() == 1,
                           .showsOldLast = m_place->checkedId() == 1,
                           .takesNextTab = m_tab->checkedId() == 1,
                           .warnsAboutEncodings = m_encodings->isChecked(),
                           .wrapsAround = m_wrap->isChecked(),
                           .goesToFirstAgain = m_again->isChecked(),
                           .hasCompactBar = m_compact->isChecked()});
    emit changed();
}

} // namespace chrono_text
