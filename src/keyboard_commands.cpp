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

#include "keyboard_commands.h"
#include "language_switch.h"

#include "custom_texts/custom_text_dialog.h"
#include "custom_texts/custom_texts.h"
#include "text_area_keys.h"

#include "chrono/sections_window/c_keyboard_layout.h"
#include <Scintilla.h>

#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QMenuBar>
#include <QRegularExpression>
#include <QSettings>
#include <QShortcutEvent>
#include <QUrl>

#include <algorithm>
#include <initializer_list>
#include <tuple>

// --- Version ------------------------------------------------------------
// keyboard_commands.cpp 2.0.200

// --- Version history ----------------------------------------------------
// v2.0.200: A digit that needs Shift: Ctrl+1 before Ctrl+Shift+1 (a French keyboard)
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v2.0.194: Ctrl+Shift+R starts and stops recording (D-009)
// v1.3.176: Chrono Text in twelve more languages
// v1.0.139: Localization is called Regional Formats
// v0.2.120: A command runs with its own key of the number pad
// v0.2.111: The name of a command with its menu
// v0.2.110: A macro has one key
// v0.2.109: Restore Defaults for all shortcuts at once
// v0.2.108: Takes the changes of the window Edit Macros
// v0.2.106: The macros; says which command was used; runs a command
// v0.2.105: Reads keys from a text
// v0.2.103: Shortcuts of two keys in a row
// v0.2.97: Says how keys and custom texts are named in settings; its messages have the name of the window
// v0.2.96: The keys of the Settings window work in the window Keyboard Shortcuts too
// v0.1.66: Import and Export
// v0.1.59: The group User-interface scaling
// v0.1.53: Add Shortcut
// v0.1.52: Custom texts
// v0.0.37: The UI scaling works in both windows
// v0.0.36: The sub-sections, and the commands of the Settings window
// v0.0.31: Initial release

namespace chrono_text {

namespace {

constexpr const char *workingProperty = "chrono-text-working";
const QString settingsGroup = QStringLiteral("keyboard-shortcuts/");

// The menus with a sub-section of their own, by their untranslated names; then come the other sub-sections.
const QStringList menuPlaces{QStringLiteral("File"), QStringLiteral("Edit"), QStringLiteral("Search"),
                             QStringLiteral("View"), QStringLiteral("Encoding"), QStringLiteral("Language")};
enum OtherPlace { TextAreaPlace = 6, SettingsPlace, RemainingPlace, CustomPlace, MacroPlace };

const QString settingsMenuName = QStringLiteral("Settings");
const QString customGroup = QStringLiteral("Custom text/");
const QString macroGroup = QStringLiteral("Macro/Saved/");
const QString textAreaGroup = QStringLiteral("Text area/");
const QString scalingGroup = QStringLiteral("UI scaling/");
const QString largerScale = QStringLiteral("Larger");
const QString smallerScale = QStringLiteral("Smaller");
const QString standardScale = QStringLiteral("Back to 100%");
const QString searchSettings = QStringLiteral("Settings window/Search settings");
const QString previousSection = QStringLiteral("Settings window/Previous section");
const QString nextSection = QStringLiteral("Settings window/Next section");

// One key; empty when there is no such key, or no shortcut can have it.
QKeySequence oneKey(const QString &text)
{
    const QKeySequence key(text, QKeySequence::PortableText);
    return key.count() == 1 && key[0].key() != Qt::Key_unknown && key[0].key() != Qt::Key_Escape ? key : QKeySequence();
}

QList<QKeySequence> fromText(const QString &text)
{
    // The comma can be a key itself, the plus sign too: the first comma behind a whole key divides.
    static const QRegularExpression two(QStringLiteral("^((?:\\w+\\+)*.[^,]*),(.+)$"));
    QList<QKeySequence> keys;
    for (const QString &each : text.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        const QRegularExpressionMatch found = two.match(each);
        const QKeySequence first = oneKey(found.hasMatch() ? found.captured(1) : each);
        if (first.isEmpty())
            continue;
        if (!found.hasMatch())
            keys.append(first);
        else if (const QKeySequence second = oneKey(found.captured(2)); !second.isEmpty())
            keys.append(QKeySequence(first[0], second[0]));
    }
    return keys;
}

// Whether nothing but digits got another name, as on a French keyboard, where they need Shift: Ctrl+Shift+6 becomes Ctrl+Shift+-.
bool isOnlyOfDigits(const QKeySequence &kept, const QKeySequence &corrected)
{
    for (uint place = 0; place < static_cast<uint>(kept.count()); ++place) {
        if (kept[place] != corrected[place] && (kept[place].key() < Qt::Key_0 || kept[place].key() > Qt::Key_9))
            return false;
    }
    return true;
}

} // namespace

void markWorking(QAction *action, const QString &source)
{
    action->setProperty(workingProperty, true);
    if (!source.isEmpty())
        action->setData(source);
}

KeyboardCommands::KeyboardCommands(QMenuBar *menuBar, const QList<QAction *> &scaleActions, CustomTexts *texts, const MacroActions &macros, QSettings *settings)
    : QObject(menuBar)
    , m_menuBar(menuBar)
    , m_texts(texts)
    , m_macros(macros.macros)
    , m_keptMacros(macros.macros == nullptr ? QList<Macro>() : macros.macros->all())
    , m_settings(settings)
    , m_pairs(new CKeyPairs(menuBar->window(), CKeyPairs::First::Field))
{
    for (const QAction *top : menuBar->actions()) {
        if (top->menu() == nullptr)
            continue;
        const QString name = withoutLetter(top->data().toString());
        collect(top->menu(), {top->menu()}, name);
        if (macros.startOrStop != nullptr && name == QLatin1String("Macro")) {
            Entry entry;
            entry.id = name + QLatin1Char('/') + macros.startOrStop->data().toString();
            entry.action = macros.startOrStop;
            entry.defaults = macros.startOrStop->shortcuts();
            entry.menus = {top->menu()};
            entry.place = RemainingPlace;
            add(entry);
        }
    }
    for (QAction *action : scaleActions) {
        Entry entry;
        entry.id = scalingGroup + action->data().toString();
        entry.action = action;
        entry.defaults = action->shortcuts();
        entry.isInSettingsWindow = true;
        entry.place = RemainingPlace;
        add(entry);
    }
    const CSectionKeys::Keys ofSettingsWindow;
    for (const auto &[id, name, defaults] : std::initializer_list<std::tuple<QString, const char *, QList<QKeySequence>>>{
             {searchSettings, QT_TR_NOOP("Search settings"), ofSettingsWindow.search},
             {previousSection, QT_TR_NOOP("Previous section"), ofSettingsWindow.previous},
             {nextSection, QT_TR_NOOP("Next section"), ofSettingsWindow.next}}) {
        Entry entry;
        entry.id = id;
        entry.name = name;
        entry.isInMainWindow = false;
        entry.isInSettingsWindow = true;
        entry.defaults = defaults;
        entry.place = SettingsPlace;
        add(entry);
    }
    for (const text_area_keys::Command &command : text_area_keys::commands()) {
        Entry entry;
        entry.id = textAreaGroup + QLatin1String(command.id);
        entry.message = command.message;
        entry.name = command.name;
        entry.defaults = fromText(QLatin1String(command.defaultKeys));
        entry.place = TextAreaPlace;
        add(entry);
    }
    addTexts();
    addMacros();
    sortEntries();
    if (m_settings != nullptr) {
        takeKeys(*m_settings);
        // On Wayland the keyboard is known only when a window gets it.
        CKeyboardLayout::whenKnown(this, [this] { readAgain(); });
    }
    apply();
    connect(m_texts, &CustomTexts::changed, this, &KeyboardCommands::takeTexts);
    if (m_macros != nullptr)
        connect(m_macros, &Macros::changed, this, &KeyboardCommands::takeMacros);
}

void KeyboardCommands::sortEntries()
{
    std::stable_sort(m_entries.begin(), m_entries.end(), [](const Entry &a, const Entry &b) { return a.place < b.place; });
    m_byId.clear();
    for (std::size_t index = 0; index < m_entries.size(); ++index)
        m_byId.insert(m_entries[index].id, index);
}

CShortcutProgram::Keys KeyboardCommands::allKeys() const
{
    Keys keys;
    for (const Entry &entry : m_entries)
        keys.insert(entry.id, entry.keys);
    return keys;
}

void KeyboardCommands::addTexts()
{
    for (const CustomText &text : m_texts->all()) {
        Entry entry;
        entry.id = customGroup + text.id;
        entry.action = m_texts->action(text.id);
        entry.defaults = CustomTexts::defaultKeys(text.id);
        entry.place = CustomPlace;
        add(entry);
    }
}

void KeyboardCommands::addMacros()
{
    if (m_macros == nullptr)
        return;
    for (const Macro &macro : m_macros->all()) {
        Entry entry;
        entry.id = macroCommand(macro.id);
        entry.action = m_macros->action(macro.id);
        entry.place = MacroPlace;
        add(entry);
    }
}

// A new text or macro gets its keys later, when it is sure that no other command has them.
void KeyboardCommands::takeTexts()
{
    const Keys before = allKeys();
    std::erase_if(m_entries, [](const Entry &entry) { return entry.place == CustomPlace; });
    addTexts();
    for (Entry &entry : m_entries) {
        if (entry.place == CustomPlace)
            entry.keys = before.value(entry.id);
    }
    sortEntries();
    apply();
}

void KeyboardCommands::takeMacros()
{
    const Keys before = allKeys();
    std::erase_if(m_entries, [](const Entry &entry) { return entry.place == MacroPlace; });
    addMacros();
    for (Entry &entry : m_entries) {
        if (entry.place == MacroPlace)
            entry.keys = before.value(entry.id);
    }
    sortEntries();
    apply();
}

QList<CShortcutProgram::Action> KeyboardCommands::actions() const
{
    QList<Action> all;
    for (const Entry &entry : m_entries) {
        if (!entry.isInMainWindow) {
            all.append({entry.id, tr("Settings windows"), tr(entry.name), tr("Settings")});
            continue;
        }
        if (entry.place == CustomPlace) {
            const QString name = CustomTexts::name(m_texts->text(entry.id.sliced(customGroup.size())));
            all.append({entry.id, tr("Custom"), name, tr("Custom")});
            continue;
        }
        if (entry.place == MacroPlace) {
            const Macro *macro = m_macros->find(entry.id.sliced(macroGroup.size()));
            all.append({entry.id, tr("Macro"), macro == nullptr ? QString() : macro->name, tr("Macro"), true});
            continue;
        }
        if (entry.menus.isEmpty()) {
            all.append(entry.action != nullptr
                           ? Action{entry.id, tr("User-interface scaling"), entry.action->text(), tr("Other")}
                           : Action{entry.id, tr("Text area"), QCoreApplication::translate("TextArea", entry.name), tr("Text area")});
            continue;
        }
        const QString menu = withoutLetter(entry.menus.first()->title());
        QStringList name;
        for (qsizetype level = 1; level < entry.menus.size(); ++level)
            name.append(withoutLetter(entry.menus[level]->title()));
        name.append(withoutLetter(entry.action->text()));
        const QString fullName = name.join(QStringLiteral(" \u203a "));
        if (entry.place == SettingsPlace)
            all.append({entry.id, tr("Settings menu"), fullName, tr("Settings")});
        else
            all.append({entry.id, menu, fullName, entry.place == RemainingPlace ? tr("Other") : menu});
    }
    return all;
}

QList<QKeySequence> KeyboardCommands::keys(const QString &id) const
{
    const Entry *entry = find(id);
    return entry == nullptr ? QList<QKeySequence>() : entry->keys;
}

QList<QKeySequence> KeyboardCommands::defaultKeys(const QString &id) const
{
    const Entry *entry = find(id);
    if (entry == nullptr)
        return {};
    return hasOwnKeys(id) ? entry->keys : entry->defaults;
}

// Those of a text or a macro that the user made: Restore Defaults leaves them.
bool KeyboardCommands::hasOwnKeys(const QString &id) const
{
    const Entry *entry = find(id);
    return entry != nullptr && (entry->place == CustomPlace || entry->place == MacroPlace) && entry->defaults.isEmpty();
}

void KeyboardCommands::setKeys(const Keys &keys)
{
    m_areKeysChosen = true;
    for (auto each = keys.cbegin(); each != keys.cend(); ++each) {
        if (const auto found = m_byId.constFind(each.key()); found != m_byId.cend())
            m_entries[found.value()].keys = hasOneKey(each.key()) ? each.value().first(std::min<qsizetype>(each.value().size(), 1)) : each.value();
    }
    apply();
}

void KeyboardCommands::saveKeys()
{
    if (m_settings == nullptr)
        return;
    m_texts->save(*m_settings);
    if (m_macros != nullptr) {
        m_keptMacros = m_macros->all();
        Macros::write(*m_settings, m_keptMacros);
    }
    m_settings->remove(settingsGroup.chopped(1));
    // Only what differs from the default, so a default that changes later reaches everyone who left it.
    for (const Entry &entry : m_entries) {
        if (entry.keys != entry.defaults)
            m_settings->setValue(settingsKey(entry.id), keysText(entry.keys));
    }
}

bool KeyboardCommands::isReserved(const QString &id, const QKeySequence &key) const
{
    const Entry *entry = find(id);
    return entry != nullptr && (isReserved(*entry, key) || (entry->isInSettingsWindow && CSectionKeys::isReserved(key)));
}

bool KeyboardCommands::isReserved(const Entry &entry, const QKeySequence &keys) const
{
    if (keys.isEmpty())
        return false;
    const QKeySequence key = CKeyPairs::firstOf(keys);  // the second can be any key
    if (!entry.isInMainWindow)
        return CSectionKeys::isReserved(key);
    const Qt::KeyboardModifiers modifiers = key[0].keyboardModifiers();
    const bool isCharacter = key[0].key() < Qt::Key_Escape;
    if (isCharacter && (modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0)
        return true;
    const QList<QAction *> menus = m_menuBar->actions();
    return std::any_of(menus.cbegin(), menus.cend(), [&key](const QAction *menu) { return QKeySequence::mnemonic(menu->text()) == key; });
}

QKeySequence KeyboardCommands::corrected(const QString &id, const QKeySequence &key) const
{
    const Entry *entry = find(id);
    const QKeySequence right = CKeyPairs::corrected(key);
    return isOnlyOfDigits(key, right) || (entry != nullptr && entry->defaults.contains(key)) ? key : right;
}

bool KeyboardCommands::mayShareKey(const QString &a, const QString &b) const
{
    const Entry *first = find(a);
    const Entry *second = find(b);
    return first != nullptr && second != nullptr && !(first->isInMainWindow && second->isInMainWindow)
           && !(first->isInSettingsWindow && second->isInSettingsWindow);
}

CShortcutProgram::OwnSubSection KeyboardCommands::ownSubSection() const
{
    return {tr("Custom"), tr("Add Shortcut"), tr("Change this text"), tr("Delete this text"), {tr("Custom text")}};
}

bool KeyboardCommands::editOwn(QWidget *parent, const QString &id)
{
    const QString own = id.isEmpty() ? customGroup + CustomTexts::newId() : id;
    const QString textId = own.sliced(customGroup.size());
    CustomTextDialog dialog(*this, own, m_texts->text(textId), m_regionalFormats, parent);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    m_texts->set({textId, dialog.text()});
    setKeys(dialog.keys());
    return true;
}

void KeyboardCommands::removeOwn(const QString &id)
{
    m_texts->remove(id.sliced(customGroup.size()));
}

namespace {

const QString textsPart = QStringLiteral("texts");
const QString newMacrosPart = QStringLiteral("hasNewMacros");

QVariant packed(const QList<CustomText> &texts)
{
    QVariantList all;
    for (const CustomText &text : texts)
        all.append(QStringList{text.id, text.text});
    return all;
}

} // namespace

QString KeyboardCommands::settingsKey(const QString &id)
{
    return settingsGroup + QString::fromLatin1(QUrl::toPercentEncoding(id));
}

QString KeyboardCommands::keysText(const QList<QKeySequence> &keys)
{
    const auto oneText = [](QKeyCombination key) { return QKeySequence(key).toString(QKeySequence::PortableText); };
    QStringList texts;
    for (const QKeySequence &key : keys)
        texts.append(CKeyPairs::isPair(key) ? oneText(key[0]) + QLatin1Char(',') + oneText(key[1]) : key.toString(QKeySequence::PortableText));
    return texts.join(QLatin1Char(' '));
}

QList<QKeySequence> KeyboardCommands::keysIn(const QString &text)
{
    return fromText(text);
}

QString KeyboardCommands::customTextCommand(const QString &textId)
{
    return customGroup + textId;
}

bool KeyboardCommands::isCustomText(const QString &id)
{
    return id.startsWith(customGroup);
}

QString KeyboardCommands::macroCommand(const QString &macroId)
{
    return macroGroup + macroId;
}

bool KeyboardCommands::isMacro(const QString &id)
{
    return id.startsWith(macroGroup);
}

QString KeyboardCommands::messageTitle() const
{
    return tr("Keyboard Shortcuts");
}

QString KeyboardCommands::fullName(const Action &action) const
{
    const Entry *entry = find(action.id);
    if (entry == nullptr || entry->action == nullptr || entry->menus.isEmpty())
        return action.name;
    QStringList names;
    for (const auto &menu : entry->menus)
        names.append(withoutLetter(menu->title()));
    names.append(withoutLetter(entry->action->text()));
    return names.join(QStringLiteral(" > "));
}

QVariant KeyboardCommands::ownActions() const
{
    return QVariantMap{{textsPart, packed(m_texts->all())}, {newMacrosPart, m_macros != nullptr && m_macros->all() != m_keptMacros}};
}

void KeyboardCommands::setOwnActions(const QVariant &actions)
{
    QList<CustomText> texts;
    const QVariantMap parts = actions.toMap();
    if (m_macros != nullptr && parts.contains(newMacrosPart))
        m_macros->setAll(m_keptMacros);  // those of an import that the user cancels
    for (const QVariant &each : parts.value(textsPart).toList()) {
        const QStringList text = each.toStringList();
        texts.append({text.value(0), text.value(1)});
    }
    m_texts->setAll(texts);
}

QVariant KeyboardCommands::defaultOwnActions() const
{
    return QVariantMap{{textsPart, packed(m_texts->withDefaults())}};
}

bool KeyboardCommands::hasDefaultOwnActions() const
{
    return packed(m_texts->all()) == packed(m_texts->withDefaults());
}

CSectionKeys::Keys KeyboardCommands::settingsWindowKeys() const
{
    return {keys(searchSettings), keys(previousSection), keys(nextSection)};
}

KeyboardCommands::ScaleKeys KeyboardCommands::settingsWindowScaleKeys() const
{
    const auto usable = [this](const QString &name) {
        QList<QKeySequence> found = keys(scalingGroup + name);
        found.removeIf([](const QKeySequence &key) { return CSectionKeys::isReserved(key); });
        return found;
    };
    return {usable(largerScale), usable(smallerScale), usable(standardScale)};
}

void KeyboardCommands::stepScale(int direction) const
{
    const Entry *entry = find(scalingGroup + (direction == 0 ? standardScale : direction > 0 ? largerScale : smallerScale));
    if (entry != nullptr && entry->action != nullptr)
        entry->action->trigger();
}

bool KeyboardCommands::isUsedInMainWindow(const QKeySequence &key) const
{
    return std::any_of(m_entries.cbegin(), m_entries.cend(),
                       [&key](const Entry &entry) {
                           return entry.isInMainWindow
                                  && std::any_of(entry.keys.cbegin(), entry.keys.cend(), [&key](const QKeySequence &each) { return CKeyPairs::firstOf(each) == key; });
                       });
}

void KeyboardCommands::collect(QMenu *menu, QList<QMenu *> menus, const QString &path)
{
    for (QAction *action : menu->actions()) {
        const QString place = path + QLatin1Char('/') + withoutLetter(action->data().toString());
        if (action->menu() != nullptr) {
            collect(action->menu(), menus + QList<QMenu *>{action->menu()}, place);
        } else if (action->property(workingProperty).toBool()) {
            Entry entry;
            entry.id = place;
            entry.action = action;
            entry.menus = menus;
            const QString top = place.section(QLatin1Char('/'), 0, 0);
            const qsizetype own = menuPlaces.indexOf(top);
            entry.place = own >= 0 ? static_cast<int>(own) : top == settingsMenuName ? SettingsPlace : RemainingPlace;
            entry.defaults = action->shortcuts();
            add(entry);
        } else if (!action->shortcuts().isEmpty()) {
            m_unbuilt.push_back({action, action->shortcuts()});
        }
    }
}

void KeyboardCommands::add(Entry entry)
{
    if (entry.action != nullptr)
        connect(entry.action, &QAction::triggered, this, &KeyboardCommands::tellUsed, Qt::UniqueConnection);
    entry.defaults.removeIf([](const QKeySequence &key) { return key.isEmpty(); });
    entry.keys = entry.defaults;
    m_entries.push_back(std::move(entry));
}

void KeyboardCommands::write(QSettings &settings) const
{
    m_texts->save(settings);
    if (m_macros != nullptr)
        Macros::write(settings, m_macros->all());
    // Of every command, so that an import gives the same keys in a version with other defaults.
    for (const Entry &entry : m_entries)
        settings.setValue(settingsKey(entry.id), keysText(entry.keys));
}

void KeyboardCommands::load(const QSettings &settings)
{
    m_texts->setAll(CustomTexts::kept(&settings));
    if (m_macros != nullptr)
        m_macros->setAll(Macros::kept(&settings));
    m_areKeysChosen = true;
    for (Entry &entry : m_entries)
        entry.keys = entry.defaults;
    takeKeys(settings);
    apply();
}

void KeyboardCommands::readAgain()
{
    if (m_areKeysChosen)
        return;
    for (Entry &entry : m_entries)
        entry.keys = entry.defaults;
    takeKeys(*m_settings);
    apply();
}

void KeyboardCommands::takeKeys(const QSettings &settings)
{
    // The user's own keys first; a default, for example of a command that is new, never takes one of them.
    QList<QKeySequence> takenInMainWindow;
    QList<QKeySequence> takenInSettingsWindow;
    const auto isTaken = [&](const Entry &entry, const QKeySequence &key) {
        const auto isKey = [this, &key](const QKeySequence &each) { return isInTheWay(each, key); };
        return (entry.isInMainWindow && std::any_of(takenInMainWindow.cbegin(), takenInMainWindow.cend(), isKey))
               || (entry.isInSettingsWindow && std::any_of(takenInSettingsWindow.cbegin(), takenInSettingsWindow.cend(), isKey));
    };
    const auto take = [&](const Entry &entry, const QKeySequence &key) {
        if (entry.isInMainWindow)
            takenInMainWindow.append(key);
        if (entry.isInSettingsWindow)
            takenInSettingsWindow.append(key);
    };
    const auto give = [&](Entry &entry, const QKeySequence &key) {
        if (isTaken(entry, key) || isReserved(entry, key) || (hasOneKey(entry.id) && !entry.keys.isEmpty()))
            return;  // of a macro the first one stays
        entry.keys.append(key);
        take(entry, key);
    };
    struct Own {
        std::size_t index;
        QList<QKeySequence> all;
        QList<QKeySequence> neverRan;  // kept by an earlier version with the sign: Ctrl+Shift+*
        QList<QKeySequence> digits;    // with a digit that needs Shift on this keyboard
    };
    std::vector<Own> own;
    std::vector<bool> isOwn(m_entries.size());
    for (std::size_t index = 0; index < m_entries.size(); ++index) {
        Entry &entry = m_entries[index];
        if (!settings.contains(settingsKey(entry.id)))
            continue;
        isOwn[index] = true;
        entry.keys.clear();
        Own one{index, {}, {}, {}};
        for (const QKeySequence &kept : fromText(settings.value(settingsKey(entry.id)).toString())) {
            const QKeySequence key = corrected(entry.id, kept);
            one.all.append(key);
            // Only Qt never ran it: the text area, the Preferences window and two keys in a row did.
            if (key != kept && entry.action != nullptr && !CKeyPairs::isPair(key))
                one.neverRan.append(key);
            else
                give(entry, key);
            if (CKeyPairs::corrected(key) != key && !entry.defaults.contains(key) && entry.keys.contains(key))
                one.digits.append(key);
        }
        if (!one.neverRan.isEmpty() || !one.digits.isEmpty())
            own.push_back(one);
    }
    for (std::size_t index = 0; index < m_entries.size(); ++index) {
        Entry &entry = m_entries[index];
        if (!isOwn[index])
            entry.keys.removeIf([&](const QKeySequence &key) { return isTaken(entry, key); });
    }
    if (own.empty())
        return;
    // They give way to every key that worked, a default too.
    for (std::size_t index = 0; index < m_entries.size(); ++index) {
        for (const QKeySequence &key : isOwn[index] ? QList<QKeySequence>() : m_entries[index].keys)
            take(m_entries[index], key);
    }
    for (const Own &one : own) {
        Entry &entry = m_entries[one.index];
        for (const QKeySequence &key : one.neverRan)
            give(entry, key);
        std::stable_sort(entry.keys.begin(), entry.keys.end(), [&one](const QKeySequence &a, const QKeySequence &b) { return one.all.indexOf(a) < one.all.indexOf(b); });
    }
    // Ctrl+Shift+6 becomes what can be pressed there, Ctrl+Shift+-, when nobody has that press. Otherwise it stays: on most keyboards it is a key of its own.
    for (const Own &one : own) {
        Entry &entry = m_entries[one.index];
        for (const QKeySequence &key : one.digits) {
            const QKeySequence right = CKeyPairs::corrected(key);
            takenInMainWindow.removeOne(key);
            takenInSettingsWindow.removeOne(key);
            const bool isFree = !isTaken(entry, right) && !isReserved(entry, right);
            if (isFree)
                entry.keys.replace(entry.keys.indexOf(key), right);
            take(entry, isFree ? right : key);
        }
    }
}

void KeyboardCommands::apply()
{
    text_area_keys::Keys textArea;
    QList<QKeySequence> changed;
    QList<CKeyPairs::Pair> pairs;
    for (const Entry &entry : m_entries) {
        if (!entry.isInMainWindow)
            continue;
        if (entry.action != nullptr)
            entry.action->setShortcuts(entry.keys);  // the menu shows the first
        else
            textArea[entry.message] = entry.keys;
        for (const QKeySequence &key : entry.keys) {
            // Qt never runs a key of the number pad itself; the text area runs its own.
            const bool isNumberPadKey = key.count() == 1 && CKeyPairs::isNumberPadKey(key[0]) && entry.action != nullptr;
            if (!CKeyPairs::isPair(key) && !isNumberPadKey)
                continue;
            if (entry.action != nullptr)
                pairs.append({key, [action = entry.action, key] {
                                  // As a shortcut, not as a click: those that guard the text tell them apart.
                                  QShortcutEvent pressed(key, 0);
                                  QCoreApplication::sendEvent(action, &pressed);
                              }});
            else
                pairs.append({key, [this, message = entry.message, first = key[0]] {
                                  m_pairs->letThrough([message, first] { text_area_keys::run(message, first); });
                              }, &text_area_keys::hasFocus});
        }
        if (entry.keys != entry.defaults)
            changed += entry.keys;
    }
    text_area_keys::setKeys(textArea);
    m_pairs->setPairs(pairs);
    // A greyed item does not show a key the user gave to a command that works.
    for (const Unbuilt &item : m_unbuilt) {
        QList<QKeySequence> shown = item.defaults;
        shown.removeIf([this, &changed](const QKeySequence &key) {
            return std::any_of(changed.cbegin(), changed.cend(), [this, &key](const QKeySequence &each) { return isInTheWay(each, key); });
        });
        item.action->setShortcuts(shown);
    }
    emit keysChanged();
}

void KeyboardCommands::tellUsed()
{
    const auto found = std::find_if(m_entries.cbegin(), m_entries.cend(), [this](const Entry &entry) { return entry.action != nullptr && entry.action == sender(); });
    if (found != m_entries.cend())
        emit used(QString(found->id));  // the commands can change while it is told
}

void KeyboardCommands::addMacro(const Macro &macro, const Keys &keys)
{
    m_macros->setAll(m_macros->all() + QList<Macro>{macro});
    setKeys(keys);
    m_keptMacros.append(macro);
    if (m_settings == nullptr)
        return;
    Macros::write(*m_settings, m_keptMacros);
    for (auto each = keys.cbegin(); each != keys.cend(); ++each)
        m_settings->setValue(settingsKey(each.key()), keysText(each.value()));
}

void KeyboardCommands::changeMacros(const QList<Macro> &macros, const Keys &keys)
{
    m_macros->setAll(macros);
    setKeys(keys);
    saveKeys();
    // The last recording can be saved again once no macro has its steps.
    const MacroSteps recording = m_macros->recording();
    if (m_macros->isRecordingSaved() && std::none_of(macros.cbegin(), macros.cend(), [&recording](const Macro &each) { return each.steps == recording; }))
        m_macros->setRecording(recording, false);
}

QAction *KeyboardCommands::action(const QString &id) const
{
    const auto found = m_byId.constFind(id);
    return found == m_byId.cend() ? nullptr : m_entries[found.value()].action;
}

void KeyboardCommands::run(const QString &id, ScintillaEditBase *textArea)
{
    if (id == textAreaGroup + QLatin1String(text_area_keys::cancelId)) {
        m_pairs->letThrough([textArea] { text_area_keys::runIn(textArea, SCI_CANCEL); });
        return;
    }
    const auto found = m_byId.constFind(id);
    if (found == m_byId.cend())
        return;
    const Entry &entry = m_entries[found.value()];
    if (entry.action != nullptr)
        entry.action->trigger();  // does nothing when it is gray
    else if (entry.message != 0)
        m_pairs->letThrough([textArea, message = entry.message] { text_area_keys::runIn(textArea, message); });
}

const KeyboardCommands::Entry *KeyboardCommands::find(const QString &id) const
{
    const auto found = m_byId.constFind(id);
    if (found != m_byId.cend())
        return &m_entries[found.value()];
    // A text or a macro that is still being made already follows the rules of the others.
    static const Entry newText = [] {
        Entry entry;
        entry.id = customGroup;
        entry.place = CustomPlace;
        return entry;
    }();
    return isCustomText(id) || isMacro(id) ? &newText : nullptr;
}

} // namespace chrono_text
