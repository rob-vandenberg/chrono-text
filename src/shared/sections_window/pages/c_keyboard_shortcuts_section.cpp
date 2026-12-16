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

#include "shared/sections_window/c_key_pairs.h"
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
// c_keyboard_shortcuts_section.cpp 0.2.113

// --- Version history ----------------------------------------------------
// v0.2.113: What has the key is named with its menu in the window that asks for a key too
// v0.2.111: One question for a key that is in use, also when it starts other shortcuts or its first key is one
// v0.2.110: An action can have one key only
// v0.2.109: Restore Defaults restores the shortcuts of all pages
// v0.2.106: Actions without a page: their keys come back with Cancel too
// v0.2.103: Shortcuts of two keys in a row: what is in the way of a key
// v0.2.97: A program names the messages as its window
// v0.2.96: Its pages can stand in a window of their own
// v0.1.66: Import and Export
// v0.1.53: The button that deletes a row stands in front of its name
// v0.1.52: A sub-section whose rows the user makes himself
// v0.0.36: Sub-sections; Restore Defaults asks for a key of another sub-section
// v0.0.34: A search finds the commands by their names and their keys
// v0.0.31: Initial release

namespace {

constexpr int nameToKey = 18;
constexpr int keyToButtons = 24;
constexpr int betweenButtons = 6;
constexpr int betweenRows = 6;
constexpr int buttonSide = 24;
constexpr int deleteIcon = 14;
constexpr int besideText = 7;

const QString ownPage = QStringLiteral("own");

enum Column { DeleteColumn, NameColumn, KeyColumn, RemoveColumn, AddColumn };

QPushButton *button(const QString &text)
{
    auto *made = new QPushButton(text);
    made->setAutoDefault(false);
    CPageSearch::leaveOut(made);
    return made;
}

} // namespace

// One action: its name, and under one another its keys with their buttons.
class CKeyboardShortcutsSection::Row : public QWidget
{
public:
    Row(CKeyboardShortcutsSection &section, QString id, bool isOwn)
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
        connect(m_add, &QPushButton::clicked, &m_section, [this] {
            const CShortcutProgram::Action action{m_id, {}, m_text};
            CShortcutProgram::Keys changes;
            askKey(m_section.m_program, action, changes, m_section.window());
            if (changes.isEmpty())
                return;
            m_section.use(changes);
            emit m_section.changed();
        });
        if (isOwn)
            addOwnButtons();
    }

    const QString &id() const { return m_id; }
    QPushButton *changeButton() const { return m_change; }
    QPushButton *deleteButton() const { return m_delete; }
    void setHelp(const CShortcutProgram::OwnSubSection &texts)
    {
        m_change->setToolTip(texts.change);
        m_delete->setToolTip(texts.remove);
        m_delete->setAccessibleName(texts.remove);
    }
    QPushButton *addButton() const { return m_add; }
    QPushButton *removeButton(int index) const
    {
        return index >= 0 && index < static_cast<int>(m_keys.size()) ? m_keys[static_cast<std::size_t>(index)].remove : nullptr;
    }

    void setTexts(const QString &name, const QString &noKey)
    {
        m_text = name;
        if (m_change != nullptr)
            m_change->setText(QString(name).replace(QLatin1Char('&'), QStringLiteral("&&")));
        else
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
        if (m_change == nullptr) {
            m_grid->removeWidget(m_name);
            m_grid->addWidget(m_name, 0, NameColumn, lines, 1, Qt::AlignTop);
        }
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

    // Light and dark have their own.
    void changeEvent(QEvent *event) override
    {
        QWidget::changeEvent(event);
        if (event->type() == QEvent::PaletteChange && m_delete != nullptr)
            showIcon();
    }

    void showIcon() { m_delete->setIcon(CWindowLook::icon(QStringLiteral("delete"))); }

    // The name becomes a button that opens the action; the search finds its words.
    void addOwnButtons()
    {
        m_name->hide();
        m_delete = button(QString());
        m_change = new QPushButton;
        m_change->setAutoDefault(false);
        m_change->setFlat(true);
        m_change->setCursor(Qt::PointingHandCursor);
        m_grid->addWidget(m_change, 0, NameColumn, Qt::AlignTop | Qt::AlignLeft);
        m_grid->addWidget(m_delete, 0, DeleteColumn, Qt::AlignTop);
        connect(m_change, &QPushButton::clicked, &m_section, [this] { m_section.edit(m_id); });
        connect(m_delete, &QPushButton::clicked, &m_section, [this] { m_section.removeAction(m_id); });
    }

    void fit()
    {
        const int side = CWindowLook::scaledSize(buttonSide);
        m_add->setFixedSize(side, side);
        if (m_change != nullptr) {
            // As wide as its text, which so stands at the left as every other name.
            const int width = m_change->fontMetrics().size(Qt::TextShowMnemonic, m_change->text()).width();
            m_change->setFixedSize(width + 2 * CWindowLook::scaledSize(besideText), side);
            m_delete->setFixedSize(side, side);
            showIcon();
            const int icon = CWindowLook::scaledSize(deleteIcon);
            m_delete->setIconSize({icon, icon});
        }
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
    QString m_text;  // the name as the program gives it
    QLabel *m_name;
    QPushButton *m_change = nullptr;  // in the place of the name
    QPushButton *m_delete = nullptr;
    QLabel *m_noKey;
    QWidget *m_noRemove;
    QPushButton *m_add;
    std::vector<KeyLine> m_keys;
};

bool CShortcutProgram::isInTheWay(const QKeySequence &a, const QKeySequence &b) const
{
    if (isSameKey(a, b))
        return true;
    return a.count() != b.count() && isSameKey(CKeyPairs::firstOf(a), CKeyPairs::firstOf(b));
}

void CKeyboardShortcutsSection::addTo(CSettingsWindow &window, CShortcutProgram &program)
{
    addPages(window, program, true);
}

void CKeyboardShortcutsSection::addPages(CSettingsWindow &window, CShortcutProgram &program, bool hasHeader)
{
    struct SubSection {
        QString name;
        QStringList ids;
    };
    std::vector<SubSection> division;
    const QString own = program.ownSubSection().name;
    for (const CShortcutProgram::Action &action : program.actions()) {
        if (action.isHidden || (!own.isEmpty() && action.subSection == own))
            continue;
        if (division.empty() || division.back().name != action.subSection)
            division.push_back({action.subSection, {}});
        division.back().ids.append(action.id);
    }
    if (own.isEmpty() && (division.empty() || (division.size() == 1 && division.front().name.isEmpty()))) {
        window.addSection(new CKeyboardShortcutsSection(program));
        return;
    }
    const int parentSection = hasHeader ? window.addSection(new CKeyboardShortcutsSection(program, QStringList())) : -1;
    std::vector<CKeyboardShortcutsSection *> all;
    for (const SubSection &each : division) {
        all.push_back(new CKeyboardShortcutsSection(program, each.ids));
        window.addSection(all.back(), parentSection);
    }
    if (!own.isEmpty()) {
        all.push_back(new CKeyboardShortcutsSection(program, {}, Kind::Own, nullptr));
        window.addSection(all.back(), parentSection);
    }
    if (!hasHeader)
        window.setRestorer(all.front());
    // One sub-section can take a key from another, which then shows that it lost it.
    for (CKeyboardShortcutsSection *changing : all) {
        for (CKeyboardShortcutsSection *other : all) {
            if (other != changing)
                connect(changing, &CKeyboardShortcutsSection::keysChanged, other, &CKeyboardShortcutsSection::showKeys);
            if (other != changing && other->m_kind == Kind::Own)
                connect(changing, &CKeyboardShortcutsSection::allRestored, other, &CKeyboardShortcutsSection::remakeRows);
        }
    }
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, QWidget *parent)
    : CKeyboardShortcutsSection(program, {}, Kind::Whole, parent)
{
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, QWidget *parent)
    : CKeyboardShortcutsSection(program, ids, Kind::SubSection, parent)
{
}

CKeyboardShortcutsSection::CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, Kind kind, QWidget *parent)
    : CSettingsSection(parent)
    , m_program(program)
    , m_ids(ids)
    , m_kind(kind)
    , m_actions(ownActions())
    , m_saved(inUse())
    , m_savedActions(m_kind == Kind::Own ? program.ownActions() : QVariant())
{
    if (m_kind == Kind::Own) {
        auto *group = addGroup(QString());
        m_ownRows = new QVBoxLayout;
        m_ownRows->setContentsMargins(0, 0, 0, 0);
        m_addRow = new QPushButton;
        m_addRow->setAutoDefault(false);
        group->addLayout(m_ownRows);
        group->addWidget(m_addRow, 0, Qt::AlignLeft);
        connect(m_addRow, &QPushButton::clicked, this, [this] { edit(QString()); });
    }
    makeRows();
    // The only heading of a sub-section would repeat its name.
    if (m_kind != Kind::Whole && groupCount() == 1)
        hideGroupHeading(0);
    showNames();
    showKeys();
    CWindowLook::whenScaled(this, [this] {
        fitKeys();
        // Once the words have their new font.
        QTimer::singleShot(0, this, &CKeyboardShortcutsSection::fitKeys);
    });
}

void CKeyboardShortcutsSection::makeRows()
{
    QVBoxLayout *group = m_ownRows;
    QString heading;
    for (const CShortcutProgram::Action &action : m_actions) {
        if (m_kind != Kind::Own && (group == nullptr || action.group != heading)) {
            heading = action.group;
            group = addGroup(heading);
        }
        m_rows.push_back(new Row(*this, action.id, m_kind == Kind::Own));
        group->addWidget(m_rows.back());
    }
}

void CKeyboardShortcutsSection::remakeRows()
{
    for (Row *each : m_rows) {
        // Later: a button may be handling its own click.
        m_ownRows->removeWidget(each);
        each->hide();
        each->deleteLater();
    }
    m_rows.clear();
    m_actions = ownActions();
    makeRows();
    showNames();
    showKeys();
    for (Row *each : m_rows)
        each->show();
    emit titleChanged();  // a search looks at the new rows
}

void CKeyboardShortcutsSection::edit(const QString &id)
{
    if (!m_program.editOwn(window(), id))
        return;
    remakeRows();
    const QString changedId = id.isEmpty() && !m_actions.isEmpty() ? m_actions.last().id : id;
    if (QPushButton *button = changeButton(changedId); button != nullptr)
        button->setFocus();
    emit keysChanged();
    emit changed();
}

void CKeyboardShortcutsSection::removeAction(const QString &id)
{
    const auto found = std::find_if(m_rows.cbegin(), m_rows.cend(), [&id](const Row *each) { return each->id() == id; });
    const auto place = static_cast<std::size_t>(found - m_rows.cbegin());
    m_program.removeOwn(id);
    remakeRows();
    // The keyboard goes on at the row that came in its place, or at the button under the last.
    (place < m_rows.size() ? m_rows[place]->deleteButton() : m_addRow)->setFocus();
    emit keysChanged();
    emit changed();
}

QString CKeyboardShortcutsSection::title() const
{
    if (m_kind == Kind::Own)
        return m_program.ownSubSection().name;
    return m_kind == Kind::Whole || m_actions.isEmpty() ? tr("Keyboard shortcuts") : m_actions.first().subSection;
}

QString CKeyboardShortcutsSection::pageId() const
{
    return m_kind == Kind::Own ? ownPage : m_ids.value(0);
}

bool CKeyboardShortcutsSection::isPage(const QString &id) const
{
    return m_kind == Kind::Own ? id == ownPage : m_ids.contains(id);
}

bool CKeyboardShortcutsSection::hasChanges() const
{
    if (m_kind == Kind::Own && m_program.ownActions() != m_savedActions)
        return true;
    const CShortcutProgram::Keys now = inUse();
    const QList<CShortcutProgram::Action> hidden = hiddenActions();
    return std::any_of(now.keyBegin(), now.keyEnd(), [&](const QString &id) {
        // A hidden one that came since then was made and kept elsewhere.
        const bool isNew = !m_saved.contains(id) && std::any_of(hidden.cbegin(), hidden.cend(), [&id](const CShortcutProgram::Action &each) { return each.id == id; });
        return !isNew && now.value(id) != m_saved.value(id);
    });
}

void CKeyboardShortcutsSection::save()
{
    if (!hasChanges())
        return;
    m_program.saveKeys();
    m_saved = inUse();
    if (m_kind == Kind::Own)
        m_savedActions = m_program.ownActions();
}

void CKeyboardShortcutsSection::revert()
{
    if (m_kind == Kind::Own) {
        m_program.setOwnActions(m_savedActions);
        remakeRows();
    }
    use(m_saved);
}

void CKeyboardShortcutsSection::load(const QSettings &settings)
{
    m_program.load(settings);
    if (m_kind == Kind::Own)
        remakeRows();
    showKeys();
    emit keysChanged();
}

void CKeyboardShortcutsSection::restoreDefaults()
{
    if (!m_program.ownSubSection().name.isEmpty())
        m_program.setOwnActions(m_program.defaultOwnActions());
    const QList<CShortcutProgram::Action> actions = m_program.actions();
    CShortcutProgram::Keys keys;
    for (const CShortcutProgram::Action &action : actions)
        keys.insert(action.id, m_program.hasOwnKeys(action.id) ? m_program.keys(action.id) : m_program.defaultKeys(action.id));
    for (const CShortcutProgram::Action &own : actions) {
        if (!m_program.hasOwnKeys(own.id))
            continue;
        for (const CShortcutProgram::Action &other : actions) {
            if (m_program.hasOwnKeys(other.id) || m_program.mayShareKey(own.id, other.id))
                continue;
            for (const QKeySequence &needed : keys.value(other.id))
                keys[own.id].removeIf([this, &needed](const QKeySequence &each) { return m_program.isInTheWay(each, needed); });
        }
    }
    m_program.setKeys(keys);
    if (m_kind == Kind::Own)
        remakeRows();
    emit allRestored();
    showKeys();
    emit keysChanged();
}

bool CKeyboardShortcutsSection::canRestoreDefaults() const
{
    if (!m_program.ownSubSection().name.isEmpty() && !m_program.hasDefaultOwnActions())
        return true;
    const QList<CShortcutProgram::Action> actions = m_program.actions();
    return std::any_of(actions.cbegin(), actions.cend(), [this](const CShortcutProgram::Action &action) {
        return !m_program.hasOwnKeys(action.id) && m_program.keys(action.id) != m_program.defaultKeys(action.id);
    });
}

QString CKeyboardShortcutsSection::restoreDefaultsTitle() const
{
    return tr("Restore Keyboard shortcuts");
}

QString CKeyboardShortcutsSection::restoreDefaultsText() const
{
    return tr("This resets ALL keyboard shortcuts to their defaults, not just those on the current page.");
}

bool CKeyboardShortcutsSection::takeFromOwners(CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key,
                                               CShortcutProgram::Keys &changes, QWidget *parent)
{
    QList<CKeyQuestion::Owner> owners;
    CShortcutProgram::Keys left;
    const auto look = [&](const CShortcutProgram::Action &owner) {
        QList<QKeySequence> keys = changes.contains(owner.id) ? changes.value(owner.id) : program.keys(owner.id);
        const qsizetype before = owners.size();
        for (const QKeySequence &each : std::as_const(keys)) {
            if (program.isInTheWay(each, key))
                owners.append({program.fullName(owner), each});
        }
        if (owners.size() == before)
            return;
        keys.removeIf([&program, &key](const QKeySequence &each) { return program.isInTheWay(each, key); });
        left.insert(owner.id, keys);
    };
    // Its own keys too, unless it has one, which the new one replaces anyway.
    if (!program.hasOneKey(action.id))
        look(action);
    for (const CShortcutProgram::Action &other : program.actions()) {
        if (other.id != action.id && !program.mayShareKey(other.id, action.id))
            look(other);
    }
    if (!owners.isEmpty() && !CKeyQuestion::reassign(parent, key, owners, program.fullName(action), program.messageTitle()))
        return false;
    changes.insert(left);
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

QPushButton *CKeyboardShortcutsSection::changeButton(const QString &id) const
{
    const Row *found = row(id);
    return found == nullptr ? nullptr : found->changeButton();
}

QPushButton *CKeyboardShortcutsSection::deleteButton(const QString &id) const
{
    const Row *found = row(id);
    return found == nullptr ? nullptr : found->deleteButton();
}

void CKeyboardShortcutsSection::askKey(CShortcutProgram &program, const CShortcutProgram::Action &action, CShortcutProgram::Keys &changes, QWidget *parent)
{
    const QKeySequence key = CKeyQuestion::newKey(parent, action.name, [&](const QKeySequence &pressed) { return obstacle(program, action, pressed, changes); });
    CShortcutProgram::Keys tried = changes;
    if (addKey(program, action, key, tried, parent))
        changes = tried;
}

bool CKeyboardShortcutsSection::addKey(CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key,
                                       CShortcutProgram::Keys &changes, QWidget *parent)
{
    if (key.isEmpty() || !obstacle(program, action, key, changes).canBeTakenAway())
        return false;
    if (!takeFromOwners(program, action, key, changes, parent))
        return false;
    QList<QKeySequence> own = changes.contains(action.id) ? changes.value(action.id) : program.keys(action.id);
    if (program.hasOneKey(action.id))
        own.clear();
    own.append(key);
    changes.insert(action.id, own);
    return true;
}

CKeyQuestion::Obstacle CKeyboardShortcutsSection::obstacle(const CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key,
                                                           const CShortcutProgram::Keys &changes)
{
    using Kind = CKeyQuestion::Obstacle::Kind;
    if (program.isReserved(action.id, key))
        return {Kind::Reserved, {}};
    const bool isPair = CKeyPairs::isPair(key);
    CKeyQuestion::Obstacle found;
    const auto look = [&](const CShortcutProgram::Action &owner, bool isItself) {
        for (const QKeySequence &each : changes.contains(owner.id) ? changes.value(owner.id) : program.keys(owner.id)) {
            if (!program.isInTheWay(each, key))
                continue;
            if (isItself && program.hasOneKey(owner.id) && !program.isSameKey(each, key))
                continue;  // it goes when the new one comes
            const Kind kind = !program.isSameKey(each, key) ? (isPair ? Kind::FirstTaken : Kind::StartsPairs) : isItself ? Kind::Own : Kind::Taken;
            if (kind != found.kind) {
                if (found.kind != Kind::None && kind != Kind::Own)
                    continue;  // the first counts, but a key that it has already is never given again
                found = {kind, {}};
            }
            const QString name = kind == Kind::StartsPairs ? QStringLiteral("%1 (%2)").arg(CKeyQuestion::text(each), program.fullName(owner)) : program.fullName(owner);
            if (!found.names.contains(name))
                found.names.append(name);
        }
    };
    // The action itself can be one that is still being made, which the program doesn't list.
    look(action, true);
    for (const CShortcutProgram::Action &other : program.actions()) {
        if (other.id != action.id && !program.mayShareKey(other.id, action.id))
            look(other, false);
    }
    return found;
}

void CKeyboardShortcutsSection::assign(const QString &id, const QKeySequence &key)
{
    const auto action = std::find_if(m_actions.cbegin(), m_actions.cend(), [&id](const CShortcutProgram::Action &each) { return each.id == id; });
    CShortcutProgram::Keys changes;
    if (action == m_actions.cend() || !addKey(m_program, *action, key, changes, window()))
        return;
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
    own.removeIf([](const CShortcutProgram::Action &action) { return action.isHidden; });
    if (m_kind == Kind::Own) {
        const QString name = m_program.ownSubSection().name;
        own.removeIf([&name](const CShortcutProgram::Action &action) { return action.subSection != name; });
    } else if (m_kind == Kind::SubSection) {
        own.removeIf([this](const CShortcutProgram::Action &action) { return !m_ids.contains(action.id); });
    }
    return own;
}

CShortcutProgram::Keys CKeyboardShortcutsSection::inUse() const
{
    CShortcutProgram::Keys keys;
    for (const CShortcutProgram::Action &action : m_actions)
        keys.insert(action.id, m_program.keys(action.id));
    for (const CShortcutProgram::Action &action : hiddenActions())
        keys.insert(action.id, m_program.keys(action.id));
    return keys;
}

// The page that is always there looks after the keys of the hidden actions.
QList<CShortcutProgram::Action> CKeyboardShortcutsSection::hiddenActions() const
{
    if (m_kind == Kind::SubSection)
        return {};
    QList<CShortcutProgram::Action> hidden = m_program.actions();
    hidden.removeIf([](const CShortcutProgram::Action &action) { return !action.isHidden; });
    return hidden;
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

void CKeyboardShortcutsSection::showNames()
{
    m_actions = ownActions();
    const CShortcutProgram::OwnSubSection own = m_kind == Kind::Own ? m_program.ownSubSection() : CShortcutProgram::OwnSubSection();
    if (m_addRow != nullptr) {
        m_addRow->setText(own.add);
        CPageSearch::alsoFindBy(this, own.otherNames);
    }
    for (std::size_t index = 0; index < m_rows.size(); ++index) {
        const CShortcutProgram::Action &action = m_actions[static_cast<qsizetype>(index)];
        m_rows[index]->setTexts(action.name, tr("no key"));
        if (m_kind == Kind::Own)
            m_rows[index]->setHelp(own);
        else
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
