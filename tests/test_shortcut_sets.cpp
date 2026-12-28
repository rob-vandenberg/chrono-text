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

#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/import_export/c_import_export.h"
#include "chrono/import_export/c_parts_dialog.h"
#include "chrono/import_export/export_file.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "chrono_library.h"
#include "dialog_boxes.h"
#include "import_export/ready_made_shortcuts.h"
#include "import_export/reference_program.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "user_folders.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_shortcut_sets.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.195: The files with shortcuts of the two other programs have the formats of those programs
// v2.0.194: The Import window names the program that shortcuts are of (D-009)
// v2.0.193: Initial release

using namespace chrono_text;
using Keys = CShortcutProgram::Keys;

// The three files with shortcuts that come with the program, and Import... in Keyboard Shortcuts, which offers them.
class TestShortcutSets : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theFiles();
    void oursAreTheDefaultKeys();
    void thoseOfVsCodeAreTheReadyMadeSet();
    void whatTheReferenceProgramHasElse();
    void eachImportsCompletely_data();
    void eachImportsCompletely();
    void aCommandLeftOutKeepsItsKey();
    void aSetAfterAnotherSet();
    void theFolder();
    void theWindowOfTheImport();
    void theImportNamesTheProgram_data();
    void theImportNamesTheProgram();
    void theImportOfTheFiles_data();
    void theImportOfTheFiles();
    void aCopyElsewhere_data();
    void aCopyElsewhere();

private:
    using Step = std::function<void(QWidget *window)>;
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    void start();
    void end();
    void during(const std::vector<Step> &steps, const std::function<void()> &action);
    static QString folder() { return QDir(QCoreApplication::applicationDirPath()).filePath("keyboard-shortcuts"); }
    static QString fileOf(const QString &program) { return folder() + '/' + program + (program == reference_program::name ? ".xml" : ".json"); }
    // The keys that the file has to give. Those of the two other programs are the ones of 2.0.194, when these files were export files of Chrono Text.
    static Keys inFile(const QString &program);
    Keys inUse() const;
    // The default keys, without the custom texts, which are in no file.
    Keys defaults() const;
    // Imports the file with the button of Keyboard Shortcuts and keeps it; gives the message.
    QString import(const QString &program) { return importPath(fileOf(program)); }
    QString importPath(const QString &path);
    // `before` with the keys of the file: they overwrite, and any other command loses a key that is in the way.
    Keys expected(const Keys &before, const Keys &file) const;
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }
    void setKeys(const QString &id, const QStringList &keys);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

const QString ours = QStringLiteral("Chrono Text");
const QString vsCode = QStringLiteral("VS Code");

// The whole home folder is made up: the real settings and file types are never read or written.
void TestShortcutSets::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    start();
}

void TestShortcutSets::cleanup()
{
    end();
    m_folder.reset();
}

void TestShortcutSets::end()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestShortcutSets::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestShortcutSets::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

void TestShortcutSets::during(const std::vector<Step> &steps, const std::function<void()> &action)
{
    std::size_t done = 0;
    QList<QPointer<QWidget>> seen;
    QObject running;  // ends the looking
    // A timer of its own for each look: a step can open the window of the next one, and a timer never runs inside itself.
    const std::function<void()> look = [&] {
        QTimer::singleShot(1, &running, look);
        QWidget *window = CWindowBlocker::current();
        if (window == nullptr || !window->isVisible() || seen.contains(window))
            return;
        seen.append(window);
        if (done == steps.size()) {
            qWarning() << "not expected:" << window->windowTitle();
            QTest::qFail("a window that was not expected", __FILE__, __LINE__);
            window->close();
            return;
        }
        steps[done++](window);
    };
    look();
    action();
    QCOMPARE(done, steps.size());
}

Keys TestShortcutSets::inFile(const QString &program)
{
    QFile file(program == vsCode ? TEST_DATA "/shortcut-sets/vs-code.json" : program == reference_program::name ? TEST_DATA "/shortcut-sets/reference-program.json" : fileOf(program));
    if (!file.open(QIODevice::ReadOnly))
        qFatal("A file with shortcuts is missing");
    const auto read = chrono::ExportFile::read(file.readAll(), program);
    const QJsonObject all = read->shortcuts("Chrono Text").value("Shortcuts").toObject();
    Keys keys;
    for (auto each = all.begin(); each != all.end(); ++each) {
        for (const QJsonValue &key : each->toArray())
            keys[each.key()].append(QKeySequence(key.toString(), QKeySequence::PortableText));
    }
    return keys;
}

Keys TestShortcutSets::inUse() const
{
    Keys keys;
    for (const CShortcutProgram::Action &action : commands().actions()) {
        if (const QList<QKeySequence> own = commands().keys(action.id); !own.isEmpty())
            keys.insert(action.id, own);
    }
    return keys;
}

Keys TestShortcutSets::defaults() const
{
    Keys keys;
    for (const CShortcutProgram::Action &action : commands().actions()) {
        if (const QList<QKeySequence> own = commands().defaultKeys(action.id); !own.isEmpty() && !KeyboardCommands::isCustomText(action.id))
            keys.insert(action.id, own);
    }
    return keys;
}

void TestShortcutSets::setKeys(const QString &id, const QStringList &keys)
{
    QList<QKeySequence> all;
    for (const QString &key : keys)
        all.append(QKeySequence(key, QKeySequence::PortableText));
    commands().setKeys({{id, all}});
    commands().saveKeys();
}

QString TestShortcutSets::importPath(const QString &path)
{
    m_preferences->openShortcuts();
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    m_preferences->importExport().setFileDialogs({[&path](QWidget *, const QString &) { return QStringList(path); }, {}});
    QString message;
    during({[](QWidget *shown) { qobject_cast<CPartsDialog *>(shown)->actionButton()->click(); },
            [&message](QWidget *shown) {
                auto *box = qobject_cast<CDialogBox *>(shown);
                QVERIFY(box != nullptr);
                message = box->text();
                box->accept();
            }},
           [window] { window->importButton()->click(); });
    window->okButton()->click();
    // The closed window goes away only after this.
    if (!QTest::qWaitFor([this] { return m_preferences->shortcutsWindow() == nullptr; }))
        qFatal("The window Keyboard Shortcuts stays");
    return message;
}

Keys TestShortcutSets::expected(const Keys &before, const Keys &file) const
{
    Keys keys = before;
    for (auto each = file.cbegin(); each != file.cend(); ++each)
        keys.insert(each.key(), *each);
    for (auto each = keys.begin(); each != keys.end();) {
        if (!file.contains(each.key())) {
            each->removeIf([&](const QKeySequence &own) {
                return std::any_of(file.keyValueBegin(), file.keyValueEnd(), [&](const auto &given) {
                    return !commands().mayShareKey(given.first, each.key())
                           && std::any_of(given.second.cbegin(), given.second.cend(), [&](const QKeySequence &key) { return commands().isInTheWay(key, own); });
                });
            });
        }
        each = each->isEmpty() ? keys.erase(each) : std::next(each);
    }
    return keys;
}

void TestShortcutSets::theFiles()
{
    QStringList names{"Chrono Text.json", "VS Code.json", reference_program::name + ".xml"};
    names.sort();
    QCOMPARE(QDir(folder()).entryList(QDir::Files, QDir::Name), names);
    const auto bytesOf = [](const QString &program) {
        QFile file(fileOf(program));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    const QJsonObject all = QJsonDocument::fromJson(bytesOf(ours)).object();
    QCOMPARE(all.keys(), QStringList({"Application", "Programs"}));
    QCOMPARE(all["Programs"].toObject().keys(), QStringList("Chrono Text"));
    const QJsonObject program = all["Programs"].toObject()["Chrono Text"].toObject();
    QCOMPARE(program.keys(), QStringList({"Keyboard shortcuts", "Version"}));
    const QJsonObject parts = program["Keyboard shortcuts"].toObject();
    QCOMPARE(parts.keys(), QStringList("Shortcuts"));
    const QJsonObject keys = parts["Shortcuts"].toObject();
    for (auto each = keys.begin(); each != keys.end(); ++each)
        QVERIFY2(!each->toArray().isEmpty() && !KeyboardCommands::isCustomText(each.key()) && !KeyboardCommands::isMacro(each.key()), qPrintable(each.key()));
    // The two others have nothing of our own format.
    const QJsonDocument lines = QJsonDocument::fromJson(bytesOf(vsCode));
    QVERIFY(lines.isArray());
    for (const QJsonValue &line : lines.array())
        QCOMPARE(line.toObject().keys(), QStringList({"command", "key"}));
    QVERIFY(bytesOf(reference_program::name).startsWith("<?xml"));
    QVERIFY(!bytesOf(reference_program::name).contains(ours.toUtf8()));
}

// Whoever changes a default key changes data/keyboard-shortcuts/chrono-text.json too.
void TestShortcutSets::oursAreTheDefaultKeys()
{
    const Keys file = inFile(ours);
    const Keys now = defaults();
    for (const QString &id : file.keys() + now.keys())
        QVERIFY2(file.value(id) == now.value(id), qPrintable(id));
}

void TestShortcutSets::thoseOfVsCodeAreTheReadyMadeSet()
{
    const Keys file = inFile(vsCode);
    const Keys set = ready_made_shortcuts::keys(commands());
    for (auto each = file.cbegin(); each != file.cend(); ++each)
        QVERIFY2(set.value(each.key()) == *each, qPrintable(each.key()));
    // What the set gives a command that isn't in the file are keys that the command had already.
    const Keys before = inUse();
    for (auto each = set.cbegin(); each != set.cend(); ++each) {
        for (const QKeySequence &key : *each)
            QVERIFY2(file.contains(each.key()) || before.value(each.key()).contains(key), qPrintable(each.key()));
    }
    QVERIFY(!file.contains("?/About") && !file.contains("UI scaling/Smaller"));
}

// All that differs from ours.
void TestShortcutSets::whatTheReferenceProgramHasElse()
{
    const Keys file = inFile(reference_program::name);
    const Keys own = inFile(ours);
    QStringList others;
    for (auto each = file.cbegin(); each != file.cend(); ++each) {
        if (own.value(each.key()) != *each)
            others << each.key() + ' ' + KeyboardCommands::keysText(*each);
    }
    QCOMPARE(others, QStringList("Search/Mark... Ctrl+M"));
    QStringList without;
    for (const QString &id : own.keys()) {
        if (!file.contains(id))
            without << id;
    }
    without.sort();
    QCOMPARE(without, QStringList({"Settings window/Next section", "Settings window/Previous section", "Settings window/Search settings", "Settings/Preferences...", "UI scaling/Back to 100%", "UI scaling/Larger", "UI scaling/Smaller",
                                  "View/Compare/Clear Active Compare", "View/Compare/Clear All Compares", "View/Compare/Compare", "View/Compare/First", "View/Compare/Git Diff",
                                  "View/Compare/Last", "View/Compare/Next", "View/Compare/Previous", "View/Compare/SVN Diff", "View/Compare/Set as First to Compare"}));
}

void TestShortcutSets::eachImportsCompletely_data()
{
    QTest::addColumn<QString>("program");
    for (const QString &program : {ours, vsCode, reference_program::name})
        QTest::newRow(qPrintable(program)) << program;
}

void TestShortcutSets::eachImportsCompletely()
{
    QFETCH(const QString, program);
    const Keys file = inFile(program);
    const Keys wanted = expected(inUse(), file);
    const QString message = import(program);
    QVERIFY2(message.startsWith(QString("Shortcuts taken over: %1.").arg(file.size())), qPrintable(message));
    QVERIFY2(!message.contains("ot taken over:"), qPrintable(message));
    const Keys now = inUse();
    for (const QString &id : wanted.keys() + now.keys())
        QVERIFY2(now.value(id) == wanted.value(id), qPrintable(id));
    for (auto one = now.cbegin(); one != now.cend(); ++one) {
        for (auto other = std::next(one); other != now.cend(); ++other) {
            if (commands().mayShareKey(one.key(), other.key()))
                continue;
            for (const QKeySequence &key : *one)
                QVERIFY2(std::none_of(other->cbegin(), other->cend(), [&](const QKeySequence &each) { return commands().isInTheWay(key, each); }), qPrintable(one.key() + " and " + other.key()));
        }
    }
    // It is kept.
    start();
    QVERIFY(inUse() == now);
}

void TestShortcutSets::aCommandLeftOutKeepsItsKey()
{
    // None of the three has a key for it.
    setKeys("File/Print Now", {"Ctrl+Alt+F11"});
    // In the way of Ctrl+M: as the first of two keys, and as a second shortcut.
    setKeys("File/Delete File", {"Ctrl+M, D"});
    setKeys("File/Import...", {"Ctrl+Alt+F10", "Ctrl+M, I"});
    setKeys("File/New", {"Ctrl+Alt+F9"});
    import(reference_program::name);
    const Keys now = inUse();
    QCOMPARE(KeyboardCommands::keysText(now.value("File/Print Now")), QString("Ctrl+Alt+F11"));
    QVERIFY(!now.contains("File/Delete File"));
    QCOMPARE(KeyboardCommands::keysText(now.value("File/Import...")), QString("Ctrl+Alt+F10"));
    QCOMPARE(KeyboardCommands::keysText(now.value("Search/Mark...")), QString("Ctrl+M"));
    QCOMPARE(KeyboardCommands::keysText(now.value("File/New")), QString("Ctrl+N"));
    QCOMPARE(KeyboardCommands::keysText(now.value("UI scaling/Smaller")), QString("Ctrl+Alt+-"));
}

void TestShortcutSets::aSetAfterAnotherSet()
{
    Keys wanted = inUse();
    for (const QString &program : {vsCode, reference_program::name, vsCode, ours}) {
        wanted = expected(wanted, inFile(program));
        import(program);
        const Keys now = inUse();
        for (const QString &id : wanted.keys() + now.keys())
            QVERIFY2(now.value(id) == wanted.value(id), qPrintable(program + ' ' + id));
    }
    // A command that only VS Code gives a key keeps it, when no other key is in its way.
    const Keys file = inFile(vsCode);
    const Keys now = inUse();
    QVERIFY(std::any_of(file.keyBegin(), file.keyEnd(), [&](const QString &id) { return !defaults().contains(id) && now.contains(id); }));
}

void TestShortcutSets::theFolder()
{
    m_preferences->open();
    m_preferences->openShortcuts();
    QVERIFY(QDir().mkpath(at("mine")));
    QStringList asked;
    QStringList chosen;
    m_preferences->importExport().setFileDialogs({[&](QWidget *, const QString &proposed) {
                                                      asked << proposed;
                                                      return chosen;
                                                  },
                                                  [&](QWidget *, const QString &proposed, const CSaveFileDialog::Question &) {
                                                      asked << QFileInfo(proposed).absolutePath();
                                                      return QString();
                                                  }});
    const auto close = [](QWidget *window) { window->close(); };
    const auto imports = [&](QPushButton *button, const QString &file) {
        chosen = file.isEmpty() ? QStringList() : QStringList(file);
        during(file.isEmpty() ? std::vector<Step>() : std::vector<Step>{close}, [button] { button->click(); });
        return asked.takeLast();
    };
    QPushButton *button = m_preferences->shortcutsWindow()->importButton();
    const QString other = imports(m_preferences->window()->importButton(), {});
    QVERIFY(other != folder());
    QCOMPARE(imports(button, fileOf(vsCode)), folder());
    QCOMPARE(imports(button, {}), folder());
    QCOMPARE(imports(m_preferences->window()->importButton(), {}), other);
    during({[](QWidget *window) {
               qobject_cast<CPartsDialog *>(window)->actionButton()->click();
               window->close();  // no file was chosen, which comes back to it
           }},
           [this] { m_preferences->shortcutsWindow()->exportButton()->click(); });
    QCOMPARE(asked.takeLast(), other);
    QVERIFY(QFile::copy(fileOf(vsCode), at("mine/keys.json")));
    imports(button, at("mine/keys.json"));
    QCOMPARE(imports(button, {}), at("mine"));
    QVERIFY(QDir(at("mine")).removeRecursively());
    QCOMPARE(imports(button, {}), folder());
}

void TestShortcutSets::theWindowOfTheImport()
{
    m_preferences->openShortcuts();
    m_preferences->importExport().setFileDialogs({[](QWidget *, const QString &) { return QStringList(fileOf(reference_program::name)); }, {}});
    during({[](QWidget *window) {
               auto *dialog = qobject_cast<CPartsDialog *>(window);
               QVERIFY(dialog != nullptr);
               QCOMPARE(window->windowTitle().remove("[*]"), "Import - " + reference_program::name + ".xml");
               QCOMPARE(dialog->findChildren<QCheckBox *>().size(), 1);
               QVERIFY(dialog->box(chrono::FilePart::Shortcuts)->isChecked());
               window->close();
           }},
           [this] { m_preferences->shortcutsWindow()->importButton()->click(); });
    QVERIFY(!m_preferences->shortcutsWindow()->hasChanges());
}

void TestShortcutSets::theImportNamesTheProgram_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::addColumn<QString>("program");
    QTest::addColumn<QString>("sentence");
    QTest::newRow("a theme of the reference program")
        << QByteArray("<NotepadPlus><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"123456\" bgColor=\"FFFFFF\"/></GlobalStyles></NotepadPlus>")
        << reference_program::name << "This is a theme for %1. You can import these parts:";
    QTest::newRow("shortcuts of the reference program")
        << QByteArray("<NotepadPlus><InternalCommands><Shortcut id=\"41006\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"120\"/></InternalCommands></NotepadPlus>")
        << reference_program::name << "This file has the keyboard shortcuts of %1. You can import these parts:";
    QTest::newRow("shortcuts of VS Code")
        << QByteArray("[{\"key\": \"f9\", \"command\": \"workbench.action.files.save\"}]") << vsCode << "This file has the keyboard shortcuts of %1. You can import these parts:";
}

void TestShortcutSets::theImportNamesTheProgram()
{
    QFETCH(const QByteArray, content);
    QFETCH(const QString, program);
    QFETCH(const QString, sentence);
    write("Mine", content);
    m_preferences->importExport().setFileDialogs({[this](QWidget *, const QString &) { return QStringList(at("Mine")); }, {}});
    QStringList sentences;
    for (const auto &language : Appearance::languages()) {
        m_appearance->setLanguage(language.code);
        during({[&](QWidget *window) {
                   for (const QLabel *label : window->findChildren<QLabel *>()) {
                       if (label->text().contains(program))
                           sentences << label->text();
                   }
                   window->close();
               }},
               [this] { m_window->actionFor(Command::Import)->trigger(); });
    }
    m_appearance->setLanguage("en_US");
    QCOMPARE(sentences.size(), Appearance::languages().size());
    QVERIFY2(sentences.contains(sentence.arg(program)), qPrintable(sentences.join('|')));
}

void TestShortcutSets::theImportOfTheFiles_data()
{
    QTest::addColumn<QString>("program");
    QTest::addColumn<QString>("sentence");
    QTest::newRow("Chrono Text") << ours << "This file was made by Chrono Text. You can import these parts:";
    for (const QString &program : {vsCode, reference_program::name})
        QTest::newRow(qPrintable(program)) << program << QString("This file has the keyboard shortcuts of %1. You can import these parts:").arg(program);
}

void TestShortcutSets::theImportOfTheFiles()
{
    QFETCH(const QString, program);
    QFETCH(const QString, sentence);
    m_preferences->openShortcuts();
    m_preferences->importExport().setFileDialogs({[&program](QWidget *, const QString &) { return QStringList(fileOf(program)); }, {}});
    QStringList texts;
    during({[&texts](QWidget *window) {
               for (const QLabel *label : window->findChildren<QLabel *>())
                   texts << label->text();
               window->close();
           }},
           [this] { m_preferences->shortcutsWindow()->importButton()->click(); });
    QVERIFY2(texts.contains(sentence), qPrintable(texts.join('|')));
}

void TestShortcutSets::aCopyElsewhere_data()
{
    QTest::addColumn<QString>("program");
    for (const QString &program : {vsCode, reference_program::name})
        QTest::newRow(qPrintable(program)) << program;
}

// Its folder and its name count for nothing: no question comes, and the keys are the same.
void TestShortcutSets::aCopyElsewhere()
{
    QFETCH(const QString, program);
    setKeys("File/New", {"Ctrl+Alt+F9", "Ctrl+N"});
    setKeys("File/Print Now", {"Ctrl+Alt+F11"});
    const Keys wanted = expected(inUse(), inFile(program));
    QVERIFY(QFile::copy(fileOf(program), at("Mine")));
    const QString message = importPath(at("Mine"));
    QVERIFY2(!message.contains("ot taken over:"), qPrintable(message));
    const Keys now = inUse();
    for (const QString &id : wanted.keys() + now.keys())
        QVERIFY2(now.value(id) == wanted.value(id), qPrintable(id));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestShortcutSets test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_shortcut_sets.moc"
