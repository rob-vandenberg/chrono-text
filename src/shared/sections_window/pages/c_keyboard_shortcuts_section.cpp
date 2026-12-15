// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyboardShortcutsSection, the Keyboard shortcuts section of the Settings window of every Chrono program.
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

#include "shared/sections_window/pages/c_keyboard_shortcuts_section.h"

#include "shared/sections_window/c_page_search.h"
#include "shared/sections_window/c_settings_window.h"
#include "shared/sections_window/c_window_look.h"
#include "shared/sections_window/pages/c_key_question.h"

#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_keyboard_shortcuts_section.cpp 0.0.36

// --- Version history ----------------------------------------------------
// v0.0.36: Sub-sections; Restore Defaults asks for a key of another sub-section
// v0.0.34: A search finds the commands by their names and their keys
// v0.0.31: Initial release

namespace {

constexpr int nameToKey = 18;
constexpr int keyToButtons = 24;
constexpr int betweenButtons = 6;
constexpr int betweenRows = 6;
constexpr int buttonSide = 24;

enum Column { NameColumn, KeyColumn, RemoveColumn, AddColumn };

} // namespace

// One action: its name, and under one another its keys with their buttons.
class CKeyboardShortcutsSection::Row : public QWidget
{
public:
    Row(CKeyboardShortcutsSection &section, QString id)
        : m_section(section)
        , m_id(std::move(id))
        , m_grid(new QGridLayout(this))
        , m_name(new QLabel)
        , m_noKey(new QLabel)
        , m_noRemove(new QWidget)
        , m_add(button(QStringLiteral("+")))
    {
        m_grid->setContentsMargins(0, 0, 0, 0);
        m_grid->setColumnStretch(NameColumn, 1);
        m_name->setWordWrap(true);
        m_name->setTextFormat(Qt::PlainText);
        m_noKey->setForegroundRole(QPalette::PlaceholderText);
        CPageSearch::leaveOut(m_noKey);
        m_grid->addWidget(m_noKey, 0, KeyColumn, Qt::AlignTop);
        // The place of the missing button, so that "no key" stands under the keys.
        m_grid->addWidget(m_noRemove, 0, RemoveColumn, Qt::AlignTop);
        m_grid->addWidget(m_add, 0, AddColumn, Qt::AlignTop);
        connect(m_add, &QPushButton::clicked, &m_section, [this] { m_section.askKey(m_id); });
    }

    const QString &id() const { return m_id; }
    QString name() const { return m_name->text(); }
    QPushButton *addButton() const { return m_add; }
    QPushButton *removeButton(int index) const
    {
        return index >= 0 && index < static_cast<int>(m_keys.size()) ? m_keys[static_cast<std::size_t>(index)].remove : nullptr;
    }

    void setTexts(const QString &name, const QString &noKey)
    {
        m_name->setText(name);
        m_noKey->setText(noKey);
    }

    QStringList shownKeys() const
    {
        QStringList texts;
        for (const KeyLine &line : m_keys)
            texts.append(line.key->text());
        return texts;
    }

    void showKeys(const QList<QKeySequence> &keys)
    {
        const auto count = static_cast<std::size_t>(keys.size());
        while (m_keys.size() > count) {
            // Later: a button may be handling its own click.
            m_keys.back().key->deleteLater();
            m_keys.back().remove->deleteLater();
            m_keys.back().key->hide();
            m_keys.back().remove->hide();
            m_grid->removeWidget(m_keys.back().key);
            m_grid->removeWidget(m_keys.back().remove);
            m_keys.pop_back();
        }
        while (m_keys.size() < count) {
            const int line = static_cast<int>(m_keys.size());
            auto *key = new QLabel;
            key->setTextFormat(Qt::PlainText);
            QPushButton *remove = button(QStringLiteral("\u00d7"));
            m_grid->addWidget(key, line, KeyColumn, Qt::AlignTop);
            m_grid->addWidget(remove, line, RemoveColumn, Qt::AlignTop);
            connect(remove, &QPushButton::clicked, &m_section, [this, line] { m_section.remove(m_id, line); });
            m_keys.push_back({key, remove});
        }
        for (std::size_t line = 0; line < count; ++line)
            m_keys[line].key->setText(CKeyQuestion::text(keys[static_cast<qsizetype>(line)]));
        m_noKey->setVisible(keys.isEmpty());
        m_noRemove->setVisible(keys.isEmpty());
        // A long name wraps beside all the keys of its action, its first line level with the first key. Where it is
        // higher than the keys, the room goes below the last key.
        const int lines = std::max(1, static_cast<int>(count));
        m_grid->removeWidget(m_name);
        m_grid->addWidget(m_name, 0, NameColumn, lines, 1, Qt::AlignTop);
        for (int line = 0; line < m_grid->rowCount(); ++line)
            m_grid->setRowStretch(line, line == lines - 1 ? 1 : 0);
        fit();
    }

    int keyWidth() const
    {
        int width = m_keys.empty() ? m_noKey->sizeHint().width() : 0;
        for (const KeyLine &line : m_keys)
            width = std::max(width, line.key->sizeHint().width());
        return width;
    }

    // The columns stand under one another in the whole list.
    void fitColumns(int keyWidth)
    {
        const int side = CWindowLook::scaledSize(buttonSide);
        m_grid->setColumnMinimumWidth(KeyColumn, keyWidth + CWindowLook::scaledSize(keyToButtons) - CWindowLook::scaledSize(betweenButtons));
        m_grid->setColumnMinimumWidth(RemoveColumn, side);
        m_grid->setColumnMinimumWidth(AddColumn, side);
        m_grid->setHorizontalSpacing(CWindowLook::scaledSize(betweenButtons));
        m_grid->setVerticalSpacing(CWindowLook::scaledSize(betweenRows));
        m_name->setContentsMargins(0, 0, CWindowLook::scaledSize(nameToKey) - CWindowLook::scaledSize(betweenButtons), 0);
        fit();
    }

private:
    struct KeyLine {
        QLabel *key;
        QPushButton *remove;
    };

    static QPushButton *button(const QString &text)
    {
        auto *made = new QPushButton(text);
        made->setAutoDefault(false);
        CPageSearch::leaveOut(made);
        return made;
    }

    void fit()
    {
        const int side = CWindowLook::scaledSize(buttonSide);
        m_add->setFixedSize(side, side);
        m_noKey->setFixedHeight(side);
        m_noRemove->setFixedSize(side, side);
        for (const KeyLine &line : m_keys) {
            line.key->setFixedHeight(side);
            line.remove->setFixedSize(side, side);
        }
        // The name's first line level with the first key, which stands in the middle of its buttons' height.
        const int above = std::max(0, (side - m_name->fontMetrics().height()) / 2);
        QMargins margins = m_name->contentsMargins();
        margins.setTop(above);
        m_name->setContentsMargins(margins);
        m_grid->setRowMinimumHeight(0, side);
    }

    CKeyboardShortcutsSection &m_section;
    QString m_id;
    QGridLayout *m_grid;
    QLabel *m_name;
    QLabel *m_noKey;
    QWidget *m_noRemove;
    QPushButton *m_add;
    std::vector<KeyLine> m_keys;
};

void CKeyboardShortcutsSection::addTo(CSettingsWindow &window, CShortcutProgram &program)
{
    struct SubSection {
        QString name;
        QStringList ids;
    };
    std::vector<SubSection> division;
    for (const CShortcutProgram::Action &action : program.actions()) {
        if (division.empty() || division.back().name != action.subSection)
            division.push_back({action.subSection, {}});
        division.back().ids.append(action.id);
    }
    if (division.empty() || (division.size() == 1 && division.front().name.isEmpty())) {
        window.addSection(new CKeyboardShortcutsSection(program));
        return;
    }
    const int parentSection = window.addSection(new CKeyboardShortcutsSection(program, QStringList()));
    std::vector<CKeyboardShortcutsSection *> all;
    for (const SubSection &each : division) {
        all.push_back(new CKeyboardShortcutsSection(program, each.ids));
        window.addSection(all.back(), parentSection);
    }
    // One sub-section can take a key from another, which then shows that it lost it.
    for (CKeyboardShortcutsSection *changing : all) {
        for (CKeyboardShortcutsSection *other : all) {
            if (other != changing)
                connect(changing, &CKeyboardShortcutsSection::keysChanged, other, &CKeyboardShortcutsSection::showKeys);
        }
    }
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, QWidget *parent)
    : CKeyboardShortcutsSection(program, {}, true, parent)
{
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, QWidget *parent)
    : CKeyboardShortcutsSection(program, ids, false, parent)
{
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, bool isWhole, QWidget *parent)
    : CSettingsSection(parent)
    , m_program(program)
    , m_ids(ids)
    , m_isWhole(isWhole)
    , m_actions(ownActions())
    , m_saved(inUse())
{
    QVBoxLayout *group = nullptr;
    QString heading;
    for (const CShortcutProgram::Action &action : m_actions) {
        if (group == nullptr || action.group != heading) {
            heading = action.group;
            group = addGroup(heading);
        }
        m_rows.push_back(new Row(*this, action.id));
        group->addWidget(m_rows.back());
    }
    // The only heading of a sub-section would repeat its name.
    if (!m_isWhole && groupCount() == 1)
        hideGroupHeading(0);
    showNames();
    showKeys();
    CWindowLook::whenScaled(this, [this] {
        fitKeys();
        // Once the words have their new font.
        QTimer::singleShot(0, this, &CKeyboardShortcutsSection::fitKeys);
    });
}

QString CKeyboardShortcutsSection::title() const
{
    return m_isWhole || m_actions.isEmpty() ? tr("Keyboard shortcuts") : m_actions.first().subSection;
}

bool CKeyboardShortcutsSection::hasChanges() const
{
    return inUse() != m_saved;
}

void CKeyboardShortcutsSection::save()
{
    if (!hasChanges())
        return;
    m_program.saveKeys();
    m_saved = inUse();
}

void CKeyboardShortcutsSection::revert()
{
    use(m_saved);
}

void CKeyboardShortcutsSection::restoreDefaults()
{
    CShortcutProgram::Keys defaults;
    for (const CShortcutProgram::Action &action : m_actions)
        defaults.insert(action.id, m_program.defaultKeys(action.id));
    for (const CShortcutProgram::Action &action : m_actions) {
        for (const QKeySequence &key : m_program.defaultKeys(action.id)) {
            if (!takeFromOthers(action, key, defaults))
                defaults[action.id].removeOne(key);
        }
    }
    use(defaults);
}

bool CKeyboardShortcutsSection::takeFromOthers(const CShortcutProgram::Action &action, const QKeySequence &key, CShortcutProgram::Keys &changes)
{
    const auto isKey = [this, &key](const QKeySequence &each) { return m_program.isSameKey(each, key); };
    for (const CShortcutProgram::Action &other : m_program.actions()) {
        if (other.id == action.id || m_program.mayShareKey(other.id, action.id))
            continue;
        QList<QKeySequence> keys = changes.contains(other.id) ? changes.value(other.id) : m_program.keys(other.id);
        if (std::none_of(keys.cbegin(), keys.cend(), isKey))
            continue;
        if (!CKeyQuestion::reassign(window(), key, other.name, action.name))
            return false;
        keys.removeIf(isKey);
        changes.insert(other.id, keys);
    }
    return true;
}

QStringList CKeyboardShortcutsSection::shownKeys(const QString &id) const
{
    const Row *found = row(id);
    return found == nullptr ? QStringList() : found->shownKeys();
}

QPushButton *CKeyboardShortcutsSection::addButton(const QString &id) const
{
    const Row *found = row(id);
    return found == nullptr ? nullptr : found->addButton();
}

QPushButton *CKeyboardShortcutsSection::removeButton(const QString &id, int index) const
{
    const Row *found = row(id);
    return found == nullptr ? nullptr : found->removeButton(index);
}

void CKeyboardShortcutsSection::assign(const QString &id, const QKeySequence &key)
{
    const auto action = std::find_if(m_actions.cbegin(), m_actions.cend(), [&id](const CShortcutProgram::Action &each) { return each.id == id; });
    if (action == m_actions.cend() || key.isEmpty())
        return;
    if (m_program.isReserved(id, key)) {
        CKeyQuestion::tellReserved(window(), key);
        return;
    }
    const auto isKey = [this, &key](const QKeySequence &each) { return m_program.isSameKey(each, key); };
    QList<QKeySequence> own = m_program.keys(id);
    if (std::any_of(own.cbegin(), own.cend(), isKey))
        return;  // it has this key already
    CShortcutProgram::Keys changes;
    if (!takeFromOthers(*action, key, changes))
        return;
    own.append(key);
    changes.insert(id, own);
    use(changes);
    emit changed();
}

void CKeyboardShortcutsSection::changeEvent(QEvent *event)
{
    CSettingsSection::changeEvent(event);
    // After the program's own menus have taken the new language: the names come from them.
    if (event->type() == QEvent::LanguageChange)
        QTimer::singleShot(0, this, [this] {
            const QString before = title();
            showNames();
            fitKeys();
            if (title() != before)
                emit titleChanged();
        });
}

QList<CShortcutProgram::Action> CKeyboardShortcutsSection::ownActions() const
{
    QList<CShortcutProgram::Action> own = m_program.actions();
    if (!m_isWhole)
        own.removeIf([this](const CShortcutProgram::Action &action) { return !m_ids.contains(action.id); });
    return own;
}

CShortcutProgram::Keys CKeyboardShortcutsSection::inUse() const
{
    CShortcutProgram::Keys keys;
    for (const CShortcutProgram::Action &action : m_actions)
        keys.insert(action.id, m_program.keys(action.id));
    return keys;
}

void CKeyboardShortcutsSection::use(const CShortcutProgram::Keys &keys)
{
    m_program.setKeys(keys);
    showKeys();
    emit keysChanged();
}

void CKeyboardShortcutsSection::remove(const QString &id, int index)
{
    QList<QKeySequence> keys = m_program.keys(id);
    if (index < 0 || index >= keys.size())
        return;
    keys.removeAt(index);
    use({{id, keys}});
    emit changed();
}

void CKeyboardShortcutsSection::askKey(const QString &id)
{
    if (const Row *asking = row(id); asking != nullptr)
        assign(id, CKeyQuestion::newKey(window(), asking->name()));
}

void CKeyboardShortcutsSection::showNames()
{
    m_actions = ownActions();
    for (std::size_t index = 0; index < m_rows.size(); ++index) {
        const CShortcutProgram::Action &action = m_actions[static_cast<qsizetype>(index)];
        m_rows[index]->setTexts(action.name, tr("no key"));
        setGroupHeading(m_rows[index], action.group);
    }
}

void CKeyboardShortcutsSection::showKeys()
{
    for (Row *each : m_rows) {
        const QList<QKeySequence> keys = m_program.keys(each->id());
        QStringList texts;
        for (const QKeySequence &key : keys)
            texts.append(CKeyQuestion::text(key));
        if (texts != each->shownKeys() || texts.isEmpty())
            each->showKeys(keys);
    }
    fitKeys();
}

void CKeyboardShortcutsSection::fitKeys()
{
    int width = 0;
    for (const Row *each : m_rows)
        width = std::max(width, each->keyWidth());
    for (Row *each : m_rows)
        each->fitColumns(width);
}

CKeyboardShortcutsSection::Row *CKeyboardShortcutsSection::row(const QString &id) const
{
    const auto found = std::find_if(m_rows.cbegin(), m_rows.cend(), [&id](const Row *each) { return each->id() == id; });
    return found == m_rows.cend() ? nullptr : *found;
}
