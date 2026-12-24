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

#include "settings_pages/settings_page.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/look/program_scale.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/field_label.h"
#include "settings_pages/wrapping_choice.h"
#include "chrono/sections_window/c_page_search.h"

#include <QBoxLayout>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>

#include <algorithm>

// --- Version ------------------------------------------------------------
// settings_page.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: A heading can have a context of its own
// v1.2.162: A color takes the rest of its row, for its note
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

namespace {

constexpr int indentation = 22;     // at 100%: where the words of the tick box above start
constexpr int betweenParts = 6;     // a label, its control and the unit
constexpr int betweenChoices = 14;  // round buttons in one row
constexpr int betweenColumns = 12;
constexpr int narrowestWide = 120;  // a field, unless it is small
constexpr int signWidth = 40;       // a field for one character

QString shown(const char *text, const char *context = "Settings")
{
    return QCoreApplication::translate(context, text);
}

// Scrolling the page with the mouse wheel never changes a setting that happens to come under the pointer.
class WheelGuard : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Wheel && !static_cast<QWidget *>(watched)->hasFocus()) {
            event->ignore();  // the page scrolls
            return true;
        }
        return QObject::eventFilter(watched, event);
    }
};

} // namespace

void SettingsPage::guardFromWheel(QWidget *control)
{
    control->setFocusPolicy(Qt::StrongFocus);
    control->installEventFilter(new WheelGuard(control));
}

SettingsPage::SettingsPage(const char *title, const QStringList &otherNames, QWidget *parent)
    : CSettingsSection(parent)
    , m_title(title)
{
    CPageSearch::alsoFindBy(this, otherNames);
}

QString SettingsPage::title() const
{
    return shown(m_title);
}

QVBoxLayout *SettingsPage::group(const char *heading, const char *context)
{
    QVBoxLayout *inside = addGroup(QString());
    const int index = groupCount() - 1;
    follow(heading, [label = groupHeading(index)](const QString &text) { label->setText(text); }, context);
    return inside;
}

QBoxLayout *SettingsPage::row(QBoxLayout *group, Place place)
{
    auto *widget = new QWidget;
    auto *inside = new QHBoxLayout(widget);
    whenScaled(widget, [inside, place] {
        inside->setContentsMargins(place == Place::Indented ? scaledSize(indentation) : 0, 0, 0, 0);
        inside->setSpacing(scaledSize(betweenParts));
    });
    group->addWidget(widget);
    return inside;
}

QLabel *SettingsPage::label(const char *text)
{
    auto *label = new QLabel;
    follow(text, [label](const QString &words) { label->setText(words); });
    return label;
}

QLabel *SettingsPage::addLabel(QBoxLayout *row, const char *text)
{
    QLabel *added = label(text);
    row->addWidget(added);
    return added;
}

void SettingsPage::addFieldLabel(QBoxLayout *group, QBoxLayout *row, const char *text, Place place)
{
    if (text == nullptr)  // the choice above it says what it is
        return;
    auto *label = new FieldLabel;
    follow(text, [label](const QString &words) { label->setText(words); });
    row->addWidget(label);
    label->installEventFilter(this);
    m_fieldLabels.push_back({group, label, place});
    alignFields();
}

void SettingsPage::alignFields()
{
    const auto indentOf = [](const LabelInGroup &field) { return field.place == Place::Indented ? scaledSize(indentation) : 0; };
    for (const LabelInGroup &field : m_fieldLabels) {
        int widest = 0;
        int labels = 0;
        for (const LabelInGroup &other : m_fieldLabels) {
            if (other.group != field.group)
                continue;
            ++labels;
            widest = std::max(widest, indentOf(other) + other.label->wordsWidth());
        }
        if (labels > 1)
            field.label->setColumnWidth(widest - indentOf(field));
    }
}

bool SettingsPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::FontChange)  // the UI scaling too
        alignFields();
    return CSettingsSection::eventFilter(watched, event);
}

QCheckBox *SettingsPage::tick(QBoxLayout *group, const char *text, bool isOn, Place place, const char *context)
{
    QBoxLayout *inside = row(group, place);
    auto *box = new WrappingChoice<QCheckBox>;
    box->setChecked(isOn);
    follow(text, [box](const QString &words) { box->setText(words); }, context);
    inside->addWidget(box, 0, Qt::AlignLeft);
    inside->addStretch(1);
    return box;
}

QCheckBox *SettingsPage::tickBeside(QWidget *field, const char *text, bool isOn)
{
    auto *box = new WrappingChoice<QCheckBox>;  // in a narrow window its text goes to a second line
    box->setChecked(isOn);
    follow(text, [box](const QString &words) { box->setText(words); });
    for (QBoxLayout *inside : findChildren<QBoxLayout *>()) {
        if (const int place = inside->indexOf(field); place >= 0) {
            // After the field and what stands behind it, before the room that is left.
            int after = place + 1;
            while (after < inside->count() && inside->itemAt(after)->widget() != nullptr)
                ++after;
            inside->insertSpacing(after, field->fontMetrics().averageCharWidth() * 2);
            inside->insertWidget(after + 1, box);
            break;
        }
    }
    return box;
}

QCheckBox *SettingsPage::tickBefore(QWidget *field)
{
    auto *box = new QCheckBox;
    for (QBoxLayout *inside : findChildren<QBoxLayout *>()) {
        if (const int place = inside->indexOf(field); place >= 0) {
            inside->insertWidget(place, box);
            break;
        }
    }
    return box;
}

QButtonGroup *SettingsPage::choice(QBoxLayout *group, const std::vector<const char *> &texts, int chosen)
{
    auto *buttons = new QButtonGroup(this);
    for (const char *text : texts) {
        auto *button = new WrappingChoice<QRadioButton>;
        follow(text, [button](const QString &words) { button->setText(words); });
        group->addWidget(button, 0, Qt::AlignLeft);
        buttons->addButton(button, static_cast<int>(buttons->buttons().size()));
    }
    buttons->button(chosen)->setChecked(true);
    return buttons;
}

QButtonGroup *SettingsPage::shortChoice(QBoxLayout *group, const char *label, const std::vector<const char *> &texts, int chosen, Place place)
{
    QBoxLayout *inside = row(group, place);
    if (label != nullptr)
        addFieldLabel(group, inside, label, place);
    auto *buttons = new QButtonGroup(this);
    for (const char *text : texts) {
        auto *button = new WrappingChoice<QRadioButton>;
        follow(text, [button](const QString &words) { button->setText(words); });
        if (buttons->buttons().size() > 0) {
            auto *space = new QWidget;
            setScaledFixedWidth(space, betweenChoices - 2 * betweenParts);
            inside->addWidget(space);
        }
        inside->addWidget(button, 0, Qt::AlignLeft);
        buttons->addButton(button, static_cast<int>(buttons->buttons().size()));
    }
    inside->addStretch(1);
    buttons->button(chosen)->setChecked(true);
    return buttons;
}

QSpinBox *SettingsPage::number(QBoxLayout *group, const char *label, const char *unit, int least, int most, int value, Place place)
{
    QBoxLayout *inside = row(group, place);
    addFieldLabel(group, inside, label, place);
    auto *box = new QSpinBox;
    box->setRange(least, most);
    box->setValue(value);
    guardFromWheel(box);
    inside->addWidget(box);
    if (unit != nullptr)
        addLabel(inside, unit);
    inside->addStretch(1);
    return box;
}

QComboBox *SettingsPage::list(QBoxLayout *group, const char *label, const std::vector<const char *> &texts, int chosen, const char *unit, Place place)
{
    QBoxLayout *inside = row(group, place);
    addFieldLabel(group, inside, label, place);
    auto *box = new QComboBox;
    box->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const char *text : texts) {
        const int index = box->count();
        box->addItem(QString());
        follow(text, [box, index](const QString &words) { box->setItemText(index, words); });
    }
    box->setCurrentIndex(chosen);
    guardFromWheel(box);
    inside->addWidget(box);
    if (unit != nullptr)
        addLabel(inside, unit);
    inside->addStretch(1);
    return box;
}

QLineEdit *SettingsPage::field(QBoxLayout *group, const char *label, Place place, int width)
{
    QBoxLayout *inside = row(group, place);
    addFieldLabel(group, inside, label, place);
    auto *edit = new QLineEdit;
    setScaledMinimumWidth(edit, std::min(width, narrowestWide));
    setScaledMaximumWidth(edit, width);
    constexpr int beforeTheRoom = 1000;  // it gets its whole width before any room is left over
    inside->addWidget(edit, beforeTheRoom);
    inside->addStretch(1);
    return edit;
}

QLineEdit *SettingsPage::wideField(QBoxLayout *group, const char *label, Place place)
{
    QBoxLayout *inside = row(group, place);
    addFieldLabel(group, inside, label, place);
    auto *edit = new QLineEdit;
    setScaledMinimumWidth(edit, narrowestWide);
    inside->addWidget(edit, 1);
    return edit;
}

ColorChoice *SettingsPage::color(QBoxLayout *group, const char *label)
{
    QBoxLayout *inside = row(group, Place::Normal);
    addFieldLabel(group, inside, label, Place::Normal);
    auto *choice = new ColorChoice;
    follow(label, [choice](const QString &words) { choice->setName(QString(words).remove(QLatin1Char(':'))); });
    inside->addWidget(choice, 1);  // its note takes the rest of the row
    return choice;
}

QLabel *SettingsPage::note(QBoxLayout *group, const char *text)
{
    QLabel *made = label(text);
    made->setWordWrap(true);
    group->addWidget(made);
    return made;
}

QPushButton *SettingsPage::button(QBoxLayout *group, const char *text)
{
    auto *made = new QPushButton;
    follow(text, [made](const QString &words) { made->setText(words); });
    group->addWidget(made);
    return made;
}

QPushButton *SettingsPage::buttonBehind(QWidget *control, const char *text)
{
    auto *inside = static_cast<QBoxLayout *>(control->parentWidget()->layout());
    QPushButton *behind = button(inside, text);
    inside->removeWidget(behind);
    inside->insertWidget(inside->indexOf(control) + 1, behind);
    return behind;
}

std::vector<SettingsPage::PairFields> SettingsPage::pairs(QBoxLayout *group, const char *openHeading, const char *closeHeading, const std::vector<const char *> &labels)
{
    constexpr int openColumn = 1;
    constexpr int closeColumn = 2;
    auto *widget = new QWidget;
    auto *grid = new QGridLayout(widget);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setColumnStretch(closeColumn + 1, 1);
    whenScaled(widget, [grid] {
        grid->setHorizontalSpacing(scaledSize(betweenColumns));
        grid->setVerticalSpacing(scaledSize(betweenParts));
    });
    grid->addWidget(label(openHeading), 0, openColumn);
    grid->addWidget(label(closeHeading), 0, closeColumn);
    std::vector<PairFields> fields;
    int row = 0;
    for (const char *text : labels) {
        ++row;
        grid->addWidget(label(text), row, 0);
        fields.push_back({new QLineEdit, new QLineEdit});
        for (const auto &[edit, column] : {std::pair(fields.back().open, openColumn), std::pair(fields.back().close, closeColumn)}) {
            edit->setMaxLength(1);
            setScaledFixedWidth(edit, signWidth);
            grid->addWidget(edit, row, column, Qt::AlignLeft);
        }
    }
    group->addWidget(widget);
    return fields;
}

void SettingsPage::setUsable(QWidget *control, bool isUsable)
{
    control->parentWidget()->setEnabled(isUsable);
}

void SettingsPage::setUsable(QButtonGroup *choice, bool isUsable)
{
    setUsable(choice->buttons().first(), isUsable);
}

void SettingsPage::setShown(QWidget *control, bool isShown)
{
    control->parentWidget()->setVisible(isShown);
}

void SettingsPage::comesLater(QBoxLayout *group)
{
    group->parentWidget()->setEnabled(false);
    ++m_laterGroups;
}

void SettingsPage::changeEvent(QEvent *event)
{
    CSettingsSection::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        for (const Text &each : m_texts)
            each.show(shown(each.text, each.context));
        alignFields();
    }
}

void SettingsPage::follow(const char *text, std::function<void(const QString &)> show, const char *context)
{
    show(shown(text, context));
    m_texts.push_back({text, context, std::move(show)});
}

} // namespace chrono_text
