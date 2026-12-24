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

#include "chrono/sections_window/c_settings_section.h"

#include <QCoreApplication>
#include <QStringList>

#include <functional>
#include <utility>
#include <vector>

class QBoxLayout;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

// --- Version ------------------------------------------------------------
// settings_page.h 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: A heading can have a context of its own
// v1.2.162: Comment: the window is called Preferences
// v1.0.149: A tick box without text in front of a field
// v1.0.133: Uses the Chrono C++ library
// v0.2.116: A tick box in the row of a field
// v0.2.98: A field for a folder or an address takes the room in its row
// v0.2.79: The fields of pairs() are given back
// v0.1.68: The guard from the mouse wheel is for pages too
// v0.1.61: A row that can never be used is not shown
// v0.1.58: Rows with a color, and a sentence of explanation
// v0.1.57: A list can stand indented
// v0.1.56: A button in a group; a button behind any control
// v0.1.55: A button behind a field
// v0.1.54: A tick box with a text of another part of the program
// v0.1.44: pairs()
// v0.1.43: Restore Defaults is grey on a page that is grey as a whole; labelled round buttons count as a field
// v0.0.42: Labelled fields of a group start at the same place
// v0.0.40: Initial release

namespace chrono_text {

class ColorChoice;
class FieldLabel;

// A page of Chrono Text's own in the Preferences window, with the rows its pages are made of: a tick box, a set of round
// buttons, a number with its unit, a list and a text field. Every text is given in US English, marked with
// QT_TRANSLATE_NOOP("Settings", ...), and follows a change of language. A page without settings that work keeps nothing.
class SettingsPage : public CSettingsSection
{
    Q_OBJECT

public:
    // `otherNames`: the names of the reference program's pages that hold these settings; the search finds the page by them.
    explicit SettingsPage(const char *title, const QStringList &otherNames = {}, QWidget *parent = nullptr);

    QString title() const override;
    bool hasChanges() const override { return false; }
    void save() override {}
    void revert() override {}
    void restoreDefaults() override {}
    bool canRestoreDefaults() const override { return m_laterGroups < groupCount(); }

protected:
    // The mouse wheel changes the control only when it has the focus; else it scrolls the page.
    static void guardFromWheel(QWidget *control);
    enum class Place { Normal, Indented };  // indented: under the setting it belongs to

    QVBoxLayout *group(const char *heading, const char *context = "Settings");
    QCheckBox *tick(QBoxLayout *group, const char *text, bool isOn = false, Place place = Place::Normal, const char *context = "Settings");
    // A tick box right of a field, in its row.
    QCheckBox *tickBeside(QWidget *field, const char *text, bool isOn);
    // A tick box without text in front of a field, as that of a color: whether the field counts.
    QCheckBox *tickBefore(QWidget *field);
    // Round buttons under each other, numbered from 0.
    QButtonGroup *choice(QBoxLayout *group, const std::vector<const char *> &texts, int chosen);
    // A few short round buttons in one row, behind a label (which counts as that of a field) or, with none, at the left.
    QButtonGroup *shortChoice(QBoxLayout *group, const char *label, const std::vector<const char *> &texts, int chosen, Place place = Place::Normal);
    QSpinBox *number(QBoxLayout *group, const char *label, const char *unit, int least, int most, int value, Place place = Place::Normal);
    QComboBox *list(QBoxLayout *group, const char *label, const std::vector<const char *> &texts, int chosen, const char *unit = nullptr,
                    Place place = Place::Normal);
    QLineEdit *field(QBoxLayout *group, const char *label, Place place = Place::Normal, int width = 200);
    // For a folder or an address: as wide as the room that is left in its row, and narrower before the page is too wide.
    QLineEdit *wideField(QBoxLayout *group, const char *label, Place place = Place::Normal);
    ColorChoice *color(QBoxLayout *group, const char *label);
    // A sentence that explains something, as long as the page is wide.
    QLabel *note(QBoxLayout *group, const char *text);
    QPushButton *button(QBoxLayout *group, const char *text);
    // A button in the row of a field or a list, behind it.
    QPushButton *buttonBehind(QWidget *control, const char *text);
    // Rows of two fields for one character each, in two columns under their headings, with the labels at the left.
    struct PairFields {
        QLineEdit *open;
        QLineEdit *close;
    };
    std::vector<PairFields> pairs(QBoxLayout *group, const char *openHeading, const char *closeHeading, const std::vector<const char *> &labels);
    // Greys the whole row of a control: its label and unit too.
    static void setUsable(QWidget *control, bool isUsable);
    static void setUsable(QButtonGroup *choice, bool isUsable);
    // Hides the whole row of a control that can never be used here: grey is only for what another setting switches off.
    static void setShown(QWidget *control, bool isShown);
    // Greys a group whose function does not exist yet: it shows its defaults and changes nothing.
    void comesLater(QBoxLayout *group);

    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QBoxLayout *row(QBoxLayout *group, Place place);
    QLabel *label(const char *text);
    QLabel *addLabel(QBoxLayout *row, const char *text);
    // The label of a field: the fields of one group start at the same place, whatever the language.
    void addFieldLabel(QBoxLayout *group, QBoxLayout *row, const char *text, Place place);
    void alignFields();
    // Shows the text now and after each change of language.
    void follow(const char *text, std::function<void(const QString &)> show, const char *context = "Settings");

    struct LabelInGroup {
        const QBoxLayout *group;
        chrono_text::FieldLabel *label;
        Place place;
    };

    const char *m_title;
    int m_laterGroups = 0;
    std::vector<LabelInGroup> m_fieldLabels;
    struct Text {
        const char *text;
        const char *context;
        std::function<void(const QString &)> show;
    };
    std::vector<Text> m_texts;
};

} // namespace chrono_text
