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

#include "files_on_disk/shown_path.h"
#include "user_folders.h"
#include "chrono/dialog/c_window_blocker.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/theme_files.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "custom_texts/custom_texts.h"
#include "documents/file_commands.h"
#include "keyboard_commands.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "import_export/export_window.h"
#include "import_export/import_and_export.h"
#include "import_export/import_window.h"
#include "import_export/part_tick.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include "theme_editor/existing_theme_dialog.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QRegularExpression>
#include <QMenu>
#include <QPointer>
#include <QLineEdit>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QDate>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QFileDialog>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_import_export.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.162: The question says Preferences
// v1.2.160: Files with clear names and places
// v1.2.156: The boxes are a CDialogBox
// v1.2.155: The themes are JSON files; XML ones are converted
// v1.0.143: Export takes the themes for light and dark mode
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.108: The tick boxes stand above the name of the file
// v0.2.107: Macros of the reference program
// v0.2.106: The part "Macros"
// v0.2.105: The two tick boxes of an import of shortcuts
// v0.2.104: Import in Keyboard Shortcuts has a menu
// v0.2.97: Initial release

using namespace chrono_text;

// File › Import... and File › Export..., and the files of Preferences and Keyboard Shortcuts.
class TestImportExport : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theMenu();
    void theShortcutsFile();
    void exportDeleteImport();
    void aFileOfTheVersionBefore();
    void aFileOfTheVersionBeforeInTheWindows();
    void eachWindowRefusesTheOther();
    void theWindowExport();
    void exportTakesTheThemesOfLightAndDarkMode();
    void aFolderThatCantBeWritten();
    void exportBeforeDeleting();
    void whatCantBeImported();
    void theNewestOfTwo();
    void unsavedChangesAreAskedAbout();
    void aPartThatFails();
    void newKeysOfAnotherProgram();
    void keysThatAreLeftOut();
    void aDamagedShortcutsFile();
    void theTickBoxes();
    void withoutOverwriting();
    void cancelAfterClear();

private:
    using Step = std::function<void(QWidget *window)>;
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    static QByteArray theme(const char *color);
    void start();
    void end();
    // Does each step in the next modal window that comes, and checks that all came.
    void during(const std::vector<Step> &steps, const std::function<void()> &action);
    // A step that presses the button of a message and keeps its text.
    Step press(const QString &button);
    void exportAll();
    // Chooses the files in File › Import... and imports what is ticked then.
    void importAll(const QStringList &files, const std::vector<Step> &more = {}, ImportChoices choices = {});
    static void importFile(CSettingsWindow *window) { window->importButton()->click(); }
    QString importShortcuts(const QByteArray &elements);
    QString shown(const QString &id) const { return KeyboardCommands::keysText(keys(id)); }
    QList<QKeySequence> keys(const QString &id) const { return m_window->keyboardCommands().keys(id); }
    void setKeys(const QString &id, const QList<QKeySequence> &keys) { m_window->keyboardCommands().setKeys({{id, keys}}); }
    QString today(const QString &kind) const { return QString("Chrono Text %1 %2.json").arg(kind, QDate::currentDate().toString(Qt::ISODate)); }

    QStringList m_messages;
    QList<CDialogBox::Type> m_types;  // of the same messages
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

const QString save = QStringLiteral("File/Save");
const QString configuration = QStringLiteral(HOME_CONFIG "/chrono-text/");

QKeySequence key(const char *text)
{
    return QKeySequence(QLatin1String(text), QKeySequence::PortableText);
}

// The whole home folder is made up: the real settings and file types are never read or written.
void TestImportExport::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    QVERIFY(QDir().mkpath(at("out")));
    m_messages.clear();
    start();
}

void TestImportExport::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestImportExport::end()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestImportExport::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestImportExport::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestImportExport::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

QByteArray TestImportExport::theme(const char *color)
{
    LayeredTheme theme = *theme_files::shipped(text_themes::lightDefault);
    theme.languages["cpp"].parts[5].text = QColor(QLatin1Char('#') + QLatin1String(color));
    return theme_json::write(theme);
}

void TestImportExport::during(const std::vector<Step> &steps, const std::function<void()> &action)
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

TestImportExport::Step TestImportExport::press(const QString &button)
{
    return [this, button](QWidget *window) {
        if (const auto *existing = qobject_cast<ExistingThemeDialog *>(window)) {
            (button == "Overwrite" ? existing->overwriteButton() : existing->cancelButton())->click();
            QVERIFY(button == "Overwrite" || button == "Cancel");
            return;
        }
        auto *box = qobject_cast<CDialogBox *>(window);
        QVERIFY(box != nullptr);
        m_messages << box->text();
        m_types << box->type();
        for (QPushButton *each : buttonsOf(*box)) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL("no such button");
    };
}

void TestImportExport::exportAll()
{
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               QVERIFY(exporting != nullptr);
               exporting->folderField()->setText(at("out"));
               exporting->exportButton()->click();
           }},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
}

void TestImportExport::importAll(const QStringList &files, const std::vector<Step> &more, ImportChoices choices)
{
    QStringList paths;
    for (const QString &file : files)
        paths << (QDir::isAbsolutePath(file) ? file : at(file));
    m_preferences->importAndExport().setFileChooser([paths, choices](QWidget *, const QString &, ImportChoices &given) {
        given = choices;
        return paths;
    });
    std::vector<Step> steps{[](QWidget *window) {
        auto *importing = qobject_cast<ImportWindow *>(window);
        QVERIFY(importing != nullptr);
        importing->importButton()->click();
    }};
    steps.insert(steps.end(), more.begin(), more.end());
    during(steps, [this] { m_window->actionFor(Command::Import)->trigger(); });
}

void TestImportExport::theMenu()
{
    const QList<QAction *> all = m_window->actionFor(Command::Import)->associatedObjects().isEmpty() ? QList<QAction *>() : qobject_cast<QMenu *>(m_window->actionFor(Command::Import)->associatedObjects().first())->actions();
    QStringList texts;
    for (const QAction *each : all)
        texts << (each->isSeparator() ? QString("-") : each->text().remove('&'));
    const qsizetype first = texts.indexOf("Restore Previous Session");
    QVERIFY(first > 0);
    QCOMPARE(texts.mid(first, 8), QStringList({"Restore Previous Session", "-", "Import...", "Export...", "-", "Print...", "Print Now", "-"}));
    for (const Command command : {Command::Import, Command::Export})
        QVERIFY(m_window->actionFor(command)->isEnabled() && m_window->actionFor(command)->shortcuts().isEmpty());
    m_preferences->openShortcuts();
    const auto *page = qobject_cast<CKeyboardShortcutsSection *>(m_preferences->shortcutsWindow()->section(0));
    QVERIFY(page->addButton("File/Import...") != nullptr && page->addButton("File/Export...") != nullptr);
}

void TestImportExport::theShortcutsFile()
{
    setKeys(save, {key("F9"), key("Ctrl+Alt+F9")});
    setKeys("File/Open...", {});
    m_window->customTexts()->set({"mine", "Kind regards"});
    setKeys("Custom text/mine", {key("Ctrl+Alt+K")});
    m_preferences->openShortcuts();
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    QString proposed;
    window->setFileDialogs({[this](QWidget *, const QString &) { return at("a.json"); },
                            [&](QWidget *, const QString &name) {
                                proposed = name;
                                return at("a.json");
                            }});
    window->exportButton()->click();
    QVERIFY(proposed.endsWith("/" + today("shortcuts")));
    const QByteArray text = read("a.json");
    // The headings in this order, with capitals.
    qsizetype before = -1;
    for (const char *heading : {"\n    \"Application\"", "\n    \"Backup\"", "\n    \"Custom texts\"", "\n    \"Macros\"", "\n    \"Shortcuts\""}) {
        QVERIFY2(text.indexOf(heading) > before, heading);
        before = text.indexOf(heading);
    }
    const QJsonObject all = QJsonDocument::fromJson(text).object();
    QCOMPARE(all.size(), 5);
    QCOMPARE(all["Application"].toObject().keys(), QStringList({"Name", "Version"}));
    const QDateTime created = QDateTime::fromString(all["Backup"].toObject()["Created"].toString(), Qt::ISODate);
    QVERIFY(created.isValid() && std::abs(created.secsTo(QDateTime::currentDateTime())) < 60);
    QVERIFY(all["Backup"].toObject()["Created"].toString().contains(QRegularExpression("^\\d{4}-\\d\\d-\\d\\dT\\d\\d:\\d\\d:\\d\\d([+-]\\d\\d:\\d\\d|Z)$")));
    // Only what differs; a command without a key has an empty list.
    QCOMPARE(all["Shortcuts"].toObject(), QJsonObject({{"File/Save", QJsonArray{"F9", "Ctrl+Alt+F9"}}, {"File/Open...", QJsonArray()}}));
    QCOMPARE(all["Custom texts"].toArray().size(), 4);
    QCOMPARE(all["Custom texts"].toArray().last().toObject(), QJsonObject({{"Keys", QJsonArray{"Ctrl+Alt+K"}}, {"Text", "Kind regards"}}));

    // It is shown at once; Discard puts it back, Apply keeps it. A command that the file doesn't have stays as it is.
    window->closeWithoutAsking();
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    setKeys(save, {key("F10")});
    setKeys("File/Open...", {key("Ctrl+O")});
    setKeys("File/New", {key("Ctrl+Alt+F11")});
    m_window->customTexts()->setAll({{"other", "Something else"}});
    m_window->keyboardCommands().saveKeys();
    m_preferences->openShortcuts();
    window = m_preferences->shortcutsWindow();
    window->setFileDialogs({[this](QWidget *, const QString &) { return at("a.json"); }, {}});
    during({press("OK")}, [window] { importFile(window); });
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 6."));
    QCOMPARE(shown(save), QString("F9 Ctrl+Alt+F9"));
    QCOMPARE(shown("File/Open..."), QString());
    QCOMPARE(shown("File/New"), QString("Ctrl+Alt+F11"));
    QCOMPARE(m_window->customTexts()->all().size(), 5);
    QVERIFY(window->applyButton()->isEnabled());
    during({press("Discard")}, [window] { window->cancelButton()->click(); });
    QCOMPARE(shown(save), QString("F10"));
    QCOMPARE(shown("File/New"), QString("Ctrl+Alt+F11"));
    QCOMPARE(m_window->customTexts()->all(), QList<CustomText>({{"other", "Something else"}}));
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    m_preferences->openShortcuts();
    window = m_preferences->shortcutsWindow();
    window->setFileDialogs({[this](QWidget *, const QString &) { return at("a.json"); }, {}});
    during({press("OK")}, [window] { importFile(window); });
    window->okButton()->click();
    start();
    QCOMPARE(shown(save), QString("F9 Ctrl+Alt+F9"));
    const QList<CustomText> texts = m_window->customTexts()->all();
    QCOMPARE(texts.last().text, QString("Kind regards"));
    QCOMPARE(shown("Custom text/" + texts.last().id), QString("Ctrl+Alt+K"));
    QCOMPARE(texts.first().text, QString("Something else"));
    QCOMPARE(texts.at(1).id, QString("warning"));  // one of the three it starts with stays that one
    // Something unknown is skipped and counted.
    write("marked.json", "\xEF\xBB\xBF" + text);  // as an editor can save it
    importAll({"marked.json"}, {press("OK")});
    QCOMPARE(shown(save), QString("F9 Ctrl+Alt+F9"));
    QJsonObject newer = all;
    newer["Shortcuts"] = QJsonObject{{"File/Save", QJsonArray{"F9"}}, {"File/Something new", QJsonArray{"F3"}}, {"File/New", 3}};
    write("b.json", QJsonDocument(newer).toJson());
    importAll({"b.json"}, {press("OK")});
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 5.\n\nSkipped shortcuts: 2. This version of Chrono Text doesn't know them, or their key isn't allowed."));
    QCOMPARE(shown(save), QString("F9"));
}

// Everything that the files hold comes back after all settings were deleted.
void TestImportExport::exportDeleteImport()
{
    write(configuration + "themes/Mine.json", theme("123456"));
    LayeredTheme zenburn = *theme_files::shipped("Zenburn.json");
    zenburn.languages["cpp"].parts[5].text = QColor(0x65, 0x43, 0x21);
    QVERIFY(theme_files::save("Zenburn.json", zenburn));
    m_window->textStyler()->readThemesAgain();
    // Every setting of 0.2.96 that differs from the default, with its own shortcuts and custom text.
    write("old.json", read(QStringLiteral(TEST_FOLDER "/data/export_of_0.2.96.json")));
    importAll({"old.json"}, {press("Overwrite"), press("OK")}, {.overwrites = true, .clears = true});
    setKeys("Text area/LINEDELETE", {key("Ctrl+Alt+F5")});
    m_window->customTexts()->set({"mine", "Two\nlines"});
    setKeys("Custom text/mine", {key("Ctrl+Alt+K"), key("Ctrl+Alt+F6")});
    m_window->keyboardCommands().saveKeys();
    exportAll();
    const QStringList files = QDir(at("out")).entryList(QDir::Files, QDir::Name);
    QCOMPARE(files.size(), 4);  // the settings, the shortcuts and the themes for light and dark mode
    QHash<QString, QByteArray> before;
    for (const QString &file : files)
        before.insert(file, read("out/" + file));

    end();
    QVERIFY(QDir(at(configuration)).removeRecursively());
    start();
    QCOMPARE(shown("Text area/LINEDELETE"), QString("Ctrl+Shift+L"));
    QStringList paths;
    for (const QString &file : files)
        paths << "out/" + file;
    importAll(paths, {press("Overwrite"), press("OK")}, {.overwrites = true, .clears = true});
    start();  // all of it was kept
    QVERIFY(QDir(at("out")).removeRecursively() && QDir().mkpath(at("out")));
    exportAll();
    QCOMPARE(QDir(at("out")).entryList(QDir::Files, QDir::Name), files);
    for (const QString &file : files) {
        if (!file.contains("settings") && !file.contains("shortcuts")) {  // a theme
            QCOMPARE(read("out/" + file), before[file]);
            continue;
        }
        QJsonObject now = QJsonDocument::fromJson(read("out/" + file)).object();
        QJsonObject then = QJsonDocument::fromJson(before[file]).object();
        now.remove("Backup");
        then.remove("Backup");
        QCOMPARE(now, then);
        QVERIFY(now[file.contains("settings") ? "Settings" : "Shortcuts"].toObject().size() > 2);
    }
    QCOMPARE(m_window->customTexts()->all().last().text, QString("Two\nlines"));
}

// The file was made by 0.2.96 itself, with every tick the other way around.
void TestImportExport::aFileOfTheVersionBefore()
{
    const QString file = QStringLiteral(TEST_FOLDER "/data/export_of_0.2.96.json");
    QFile old(file);
    QVERIFY(old.open(QIODevice::ReadOnly));
    const QVariantMap given = QJsonDocument::fromJson(old.readAll()).object()["settings"].toObject().toVariantMap();
    QVERIFY(given.size() > 600);
    m_preferences->importAndExport().setFileChooser([&file](QWidget *, const QString &, ImportChoices &choices) {
        choices.clears = true;
        return QStringList(file);
    });
    during({[](QWidget *window) {
               auto *importing = qobject_cast<ImportWindow *>(window);
               QStringList names;
               for (const PartTick *tick : importing->ticks()) {
                   names << tick->box()->text();
                   QVERIFY(tick->box()->isChecked());
                   QCOMPARE(tick->note()->text(), QString("export_of_0.2.96.json"));
               }
               QCOMPARE(names, QStringList({"Settings", "Keyboard shortcuts", "Theme \"My own\"", "Theme \"Classic Light\""}));
               QVERIFY(importing->problems() == nullptr);
               importing->importButton()->click();
           },
            press("Overwrite"), press("OK")},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    start();
    CPassingSettings now;
    m_window->keyboardCommands().write(now.settings());
    m_preferences->open();
    const CImportedSettings settings = m_preferences->window()->inUse();
    for (auto each = settings.values.begin(); each != settings.values.end(); ++each)
        now.settings().setValue(each.key(), each.value());
    // The program gives a text of the file its own name; nothing on screen shows it.
    const QString textName = now.settings().value("custom-texts/1/id").toString();
    QVERIFY(!textName.isEmpty());
    for (auto each = given.begin(); each != given.end(); ++each) {
        if (each.key() == "custom-texts/1/id" || each.key().startsWith("themes/"))  // the themes are JSON files now, below
            continue;
        if (each.key().endsWith("-mode-colors")) {
            QCOMPARE(now.settings().value(each.key()).toString(), text_themes::savedName(each.value().toString()));
            continue;
        }
        if (each.key() == "keyboard-shortcuts/Custom%20text%2Fone") {
            QCOMPARE(now.settings().value(KeyboardCommands::settingsKey(KeyboardCommands::customTextCommand(textName))).toString(), each.value().toString());
            continue;
        }
        // The regional formats were called localization in the file's version.
        QString key = each.key();
        if (key.startsWith("localization/"))
            key.replace(0, QString("localization/").size(), "regional-formats/");
        const bool isList = each.value().typeId() == QMetaType::QVariantList;
        QVERIFY2(isList ? now.settings().value(key).toStringList() == each.value().toStringList()
                        : now.settings().value(key).toString() == each.value().toString(), qPrintable(key));
    }
    for (const auto &[key, name] : {std::pair("themes/My own.xml", "My own.json"), std::pair("themes/stylers.xml", "classic-light.json")}) {
        const std::optional<LayeredTheme> own = theme_files::read(at(configuration + "themes/" + name));
        QVERIFY(own.has_value());
        QVERIFY(own == theme_files::from(given[key].toByteArray(), name));
    }
}

void TestImportExport::aFileOfTheVersionBeforeInTheWindows()
{
    const QString file = QStringLiteral(TEST_FOLDER "/data/export_of_0.2.96.json");
    const CSettingsFileDialogs dialogs{[file](QWidget *, const QString &) { return file; }, {}};
    m_preferences->open();
    m_preferences->window()->setFileDialogs(dialogs);
    during({press("Overwrite")}, [this] { m_preferences->window()->importButton()->click(); });  // of Classic Light, without a word about the shortcuts in it
    QCOMPARE(m_appearance->scale(), 120);
    QCOMPARE(shown("File/New"), QString("Ctrl+N"));
    m_preferences->window()->okButton()->click();
    QVERIFY(QFile::exists(at(configuration + "themes/My own.json")));
    m_preferences->openShortcuts();
    m_preferences->shortcutsWindow()->setFileDialogs(dialogs);
    during({press("OK")}, [this] { importFile(m_preferences->shortcutsWindow()); });
    QCOMPARE(shown("File/New"), QString("Ctrl+Alt+Shift+F9"));
    QCOMPARE(shown("Edit/Redo"), QString());
    QCOMPARE(m_window->customTexts()->all().last().text, QString("Best regards"));
    QCOMPARE(m_window->customTexts()->all().size(), 4);
    m_preferences->shortcutsWindow()->okButton()->click();
}

void TestImportExport::eachWindowRefusesTheOther()
{
    exportAll();
    write("Nice.json", theme("123456"));
    const auto given = [this](CSettingsWindow *window, const QString &file) {
        window->setFileDialogs({[this, file](QWidget *, const QString &) { return at(file); }, {}});
        during({press("OK")}, [window] { importFile(window); });
        return window->hasChanges() ? QString("changed") : m_messages.last().section("\n\n", 0, 0);
    };
    m_preferences->open();
    m_preferences->openShortcuts();
    QCOMPARE(given(m_preferences->window(), "out/" + today("shortcuts")), QString("This file has keyboard shortcuts. Import it in Keyboard Shortcuts, or with File › Import...."));
    QCOMPARE(given(m_preferences->window(), "Nice.json"), QString("This file has a theme. Import it in the Theme Editor, or with File › Import...."));
    QCOMPARE(given(m_preferences->shortcutsWindow(), "out/" + today("settings")), QString("This file has settings. Import it in Preferences, or with File › Import...."));
    QCOMPARE(given(m_preferences->shortcutsWindow(), "Nice.json"), QString("This file has a theme. Import it in the Theme Editor, or with File › Import...."));
    write("text.json", "Dear reader");
    QCOMPARE(given(m_preferences->shortcutsWindow(), "text.json"), QString("This file has no keyboard shortcuts of Chrono Text, or it is damaged. Nothing was changed."));
    QCOMPARE(given(m_preferences->shortcutsWindow(), "gone.json"), QString("The file can't be read. Nothing was changed."));
}

void TestImportExport::theWindowExport()
{
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               QCOMPARE(exporting->windowTitle(), QString("Export"));
               QCOMPARE(exporting->folder(), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
               QCOMPARE(exporting->ticks().size(), 3U);
               PartTick *themes = exporting->ticks()[2];
               QVERIFY(themes->isEnabled() && themes->box()->isChecked());
               QCOMPARE(themes->note()->text(), QString("The themes for light and dark mode"));
               exporting->setFolderChooser([this](QWidget *, const QString &) { return at("out"); });
               exporting->browseButton()->click();
               QCOMPARE(exporting->fileNames(), QStringList({today("settings"), today("shortcuts"), "Chrono Light.json", "Chrono Dark.json"}));
               themes->box()->setChecked(false);
               QVERIFY(exporting->exportButton()->isEnabled());
               exporting->ticks()[0]->box()->setChecked(false);
               QCOMPARE(exporting->fileList()->text(), today("shortcuts"));
               exporting->ticks()[1]->box()->setChecked(false);
               QVERIFY(!exporting->exportButton()->isEnabled());
               exporting->ticks()[1]->box()->setChecked(true);
               for (const char *none : {"", "/no such folder", "out"}) {
                   exporting->folderField()->setText(none);
                   QVERIFY2(!exporting->exportButton()->isEnabled(), none);
               }
               exporting->folderField()->setText(at("out"));
               exporting->exportButton()->click();
           }},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
    QCOMPARE(QDir(at("out")).entryList(QDir::Files), QStringList(today("shortcuts")));

    // Once more, with themes of the user's own for light and dark mode, and one that is in neither: the folder is the
    // last one, and a file that is there is asked about.
    write(configuration + "themes/Mine.json", theme("123456"));
    write(configuration + "themes/Broken one.json", "no theme");
    write(configuration + "themes/Other.json", theme("654321"));
    m_window->textStyler()->readThemesAgain();
    m_window->textStyler()->setModeThemes({"Mine.json", "Broken one.json"});
    write("out/" + today("shortcuts"), "an older one");
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               QCOMPARE(exporting->folder(), at("out"));
               QCOMPARE(exporting->ticks()[2]->note()->text(), QString("The themes for light and dark mode"));
               QCOMPARE(exporting->fileNames(), QStringList({today("settings"), today("shortcuts"), "Mine.json"}));
               exporting->exportButton()->click();  // and Cancel
               QCOMPARE(read("out/" + today("shortcuts")), QByteArray("an older one"));
               QVERIFY(!QFile::exists(at("out/Mine.json")) && exporting->isVisible());
               QTimer::singleShot(0, exporting->exportButton(), &QPushButton::click);
           },
            [this](QWidget *window) {
                QVERIFY(qobject_cast<CDialogBox *>(window)->defaultButton() == CDialogBox::Cancel);
                press("Cancel")(window);
            },
            press("Replace"), press("OK")},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
    QCOMPARE(m_messages.value(0), "These files are there already. Replace them?\n\n" + today("shortcuts"));
    QCOMPARE(m_messages.last(), QString("Not exported, because their theme files are damaged: Broken one."));
    QCOMPARE(m_types.last(), CDialogBox::Type::Information);
    QCOMPARE(read("out/Mine.json"), theme("123456"));
    QVERIFY(!QFile::exists(at("out/Other.json")));
    QVERIFY(read("out/" + today("shortcuts")).contains("Application"));
}

void TestImportExport::exportTakesTheThemesOfLightAndDarkMode()
{
    // A changed shipped theme for light mode is exported as it is now; the same theme for both modes is one file.
    write(configuration + "themes/chrono-light.json", theme("ABCDEF"));
    m_window->textStyler()->readThemesAgain();
    m_window->textStyler()->setModeThemes({"chrono-light.json", "chrono-light.json"});
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               exporting->ticks()[0]->box()->setChecked(false);
               exporting->ticks()[1]->box()->setChecked(false);
               QCOMPARE(exporting->fileNames(), QStringList({"Chrono Light.json"}));
               exporting->folderField()->setText(at("out"));
               exporting->exportButton()->click();
           }},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
    QCOMPARE(QDir(at("out")).entryList(QDir::Files), QStringList("Chrono Light.json"));
    QCOMPARE(read("out/Chrono Light.json"), theme("ABCDEF"));

    // An unchanged shipped theme for dark mode is exported as it comes with the program.
    m_window->textStyler()->setModeThemes({"chrono-light.json", "chrono-dark.json"});
    QVERIFY(QDir().mkpath(at("out2")));
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               exporting->ticks()[0]->box()->setChecked(false);
               exporting->ticks()[1]->box()->setChecked(false);
               QCOMPARE(exporting->fileNames(), QStringList({"Chrono Light.json", "Chrono Dark.json"}));
               exporting->folderField()->setText(at("out2"));
               exporting->exportButton()->click();
           }},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
    QFile shipped(text_themes::shippedFile(text_themes::darkDefault));
    QVERIFY(shipped.open(QIODevice::ReadOnly));
    // As it came, but for the version of the program that wrote it.
    const auto withoutVersion = [](QByteArray text) { return QString::fromUtf8(text).remove(QRegularExpression(R"("version": "[\d.]+",)")); };
    const QByteArray expected = shipped.readAll();
    QCOMPARE(withoutVersion(read("out2/Chrono Dark.json")), withoutVersion(expected));
}

void TestImportExport::aFolderThatCantBeWritten()
{
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    QVERIFY(QFile::setPermissions(at("out"), QFile::ReadOwner | QFile::ExeOwner));
    during({[this](QWidget *window) {
               auto *exporting = qobject_cast<ExportWindow *>(window);
               exporting->folderField()->setText(at("out"));
               exporting->exportButton()->click();
               QVERIFY(exporting->isVisible());
               exporting->cancelButton()->click();
           },
            press("OK")},
           [this] { m_window->actionFor(Command::Export)->trigger(); });
    QVERIFY(QFile::setPermissions(at("out"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QVERIFY(m_messages.value(0).startsWith("These files can't be written.\n\n" + shownPath(at("out/" + today("settings"))) + ": "));
    QVERIFY(!m_messages.value(0).endsWith(": "));
    QVERIFY(QDir(at("out")).isEmpty());
}

void TestImportExport::exportBeforeDeleting()
{
    m_preferences->open();
    const auto *general = qobject_cast<CGeneralSection *>(m_preferences->window()->section(0));
    const Step exporting = [this](QWidget *window) {
        auto *exported = qobject_cast<ExportWindow *>(window);
        QCOMPARE(exported->windowTitle(), QString("Export Before Deleting"));
        exported->folderField()->setText(at("out"));
        exported->exportButton()->click();
    };
    const Step cancelling = [](QWidget *window) { qobject_cast<ExportWindow *>(window)->cancelButton()->click(); };
    during({press("Export First..."), exporting, press("Export First..."), cancelling, press("Cancel")}, [general] { general->factoryResetButton()->click(); });
    QCOMPARE(m_messages.size(), 3);
    QCOMPARE(m_messages[0], m_messages[2]);
    QCOMPARE(QDir(at("out")).entryList(QDir::Files).size(), 4);  // the settings, the shortcuts and the themes for light and dark mode
    QVERIFY(m_window->isVisible() && m_preferences->window()->isVisible());
}

void TestImportExport::whatCantBeImported()
{
    write("text.json", "Dear reader");
    write("mail.json", "{\"Application\": {\"Name\": \"Chrono Mail\"}, \"Settings\": {}}");
    write(".json", theme("123456"));
    // A theme of before 1.2.155 or of another program, whatever its name.
    const QByteArray older = "<x><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"123456\" bgColor=\"FFFFFF\"/></GlobalStyles></x>";
    write("odd.txt", older);
    write(configuration + "themes/odd.json", theme("111111"));
    QStringList files;
    for (const char *each : {"text.json", "mail.json", ".json", "gone.json", "odd.txt"})
        files << at(each);
    m_preferences->importAndExport().setFileChooser([files](QWidget *, const QString &, ImportChoices &) { return files; });
    during({[](QWidget *window) {
               auto *importing = qobject_cast<ImportWindow *>(window);
               QCOMPARE(importing->ticks().size(), 1U);
               QCOMPARE(importing->ticks()[0]->box()->text(), QString("Theme \"odd\""));
               QCOMPARE(importing->ticks()[0]->note()->text(), QString("odd.txt"));
               QCOMPARE(importing->problems()->text(),
                        QString("Can't be imported:\ntext.json: has nothing that Chrono Text can import, or is damaged\nmail.json: has the settings of Chrono Mail\n"
                                ".json: is a theme, but its name can't be the name of a theme\ngone.json: can't be read"));
               importing->ticks()[0]->box()->setChecked(false);
               QVERIFY(!importing->importButton()->isEnabled());
               importing->cancelButton()->click();
           }},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(read(configuration + "themes/odd.json"), theme("111111"));
    importAll({"odd.txt"}, {press("Overwrite")});
    const std::optional<LayeredTheme> converted = theme_json::read(read(configuration + "themes/odd.json"));
    QVERIFY(converted.has_value());
    QCOMPARE(converted->general.at("Default Style").text, std::optional(QColor(0x12, 0x34, 0x56)));
    QVERIFY(m_window->textStyler()->themeNames().contains("odd.json"));
}

void TestImportExport::theNewestOfTwo()
{
    const auto file = [this](const QString &name, const QString &created, int scale) {
        write(name, QJsonDocument(QJsonObject{{"Application", QJsonObject{{"Name", "Chrono Text"}}}, {"Backup", QJsonObject{{"Created", created}}},
                                              {"Settings", QJsonObject{{"appearance/scale", scale}}}}).toJson());
    };
    // Half past one in the one zone is earlier than one o'clock in the other.
    file("a.json", "2026-12-16T13:30:00+01:00", 110);
    file("b.json", "2026-12-16T13:00:00+00:00", 120);
    file("c.json", "no date", 130);
    const QStringList files{at("a.json"), at("b.json"), at("c.json")};
    m_preferences->importAndExport().setFileChooser([&files](QWidget *, const QString &, ImportChoices &) { return files; });
    during({[](QWidget *window) {
               auto *importing = qobject_cast<ImportWindow *>(window);
               const auto ticked = [importing] {
                   QList<bool> all;
                   for (const PartTick *tick : importing->ticks())
                       all << tick->box()->isChecked();
                   return all;
               };
               QCOMPARE(ticked(), QList<bool>({false, true, false}));
               importing->ticks()[0]->box()->click();
               QCOMPARE(ticked(), QList<bool>({true, false, false}));
               importing->importButton()->click();
           }},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(m_appearance->scale(), 110);
    QCOMPARE(m_settings->value("appearance/scale").toInt(), 110);
}

void TestImportExport::unsavedChangesAreAskedAbout()
{
    exportAll();
    m_preferences->open();
    m_preferences->openShortcuts();
    auto *general = qobject_cast<CGeneralSection *>(m_preferences->window()->section(0));
    general->stepScale(1);
    const int larger = m_appearance->scale();
    QVERIFY(larger > 100);
    auto *page = qobject_cast<CKeyboardShortcutsSection *>(m_preferences->shortcutsWindow()->section(0));
    page->assign(save, key("F9"));
    const QStringList files{at("out/" + today("settings")), at("out/" + today("shortcuts"))};
    m_preferences->importAndExport().setFileChooser([&files](QWidget *, const QString &, ImportChoices &) { return files; });
    during({[](QWidget *window) {
               auto *importing = qobject_cast<ImportWindow *>(window);
               importing->importButton()->click();
               QVERIFY(importing->isVisible());  // after Cancel
               importing->cancelButton()->click();
           },
            press("Cancel")},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(m_messages.last(), QString("Save the changes you made in Preferences?"));
    QCOMPARE(m_appearance->scale(), larger);
    importAll({"out/" + today("settings"), "out/" + today("shortcuts")}, {press("Discard"), press("Save"), press("OK")}, {.overwrites = true, .clears = true});
    QCOMPARE(m_messages.at(m_messages.size() - 2), QString("Save the changes you made in Keyboard Shortcuts?"));
    // Both windows are still open and show what came in, with nothing to save.
    QCOMPARE(m_appearance->scale(), 100);
    QCOMPARE(page->shownKeys(save), QStringList("Ctrl+S"));
    QVERIFY(m_preferences->window()->isVisible() && !m_preferences->window()->hasChanges());
    QVERIFY(m_preferences->shortcutsWindow()->isVisible() && !m_preferences->shortcutsWindow()->hasChanges());
}

void TestImportExport::aPartThatFails()
{
    exportAll();
    m_appearance->setScale(150);
    m_appearance->save();
    m_settings->sync();
    write("Nice.json", theme("123456"));
    QVERIFY(QFile::setPermissions(m_settings->fileName(), QFile::ReadOwner));
    importAll({"out/" + today("settings"), "Nice.json"}, {press("OK")});
    QCOMPARE(m_messages.last(), QString("Not imported:\nSettings: the file %1 can't be written").arg(shownPath(m_settings->fileName())));
    QCOMPARE(m_appearance->scale(), 150);
    QCOMPARE(read(configuration + "themes/Nice.json"), theme("123456"));
}

// Imports a file with these elements and returns the message.
QString TestImportExport::importShortcuts(const QByteArray &elements)
{
    write("shortcuts.xml", "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n<NotepadPlus>\n" + elements + "\n</NotepadPlus>\n");
    importAll({"shortcuts.xml"}, {press("OK")});
    return m_messages.value(m_messages.size() - 1);
}

void TestImportExport::newKeysOfAnotherProgram()
{
    setKeys("File/Reload from Disk", {key("Ctrl+Alt+F12")});
    const QString message = importShortcuts(
        "<InternalCommands>"
        "<Shortcut id=\"41006\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"120\"/>"   // Save: F9
        "<Shortcut id=\"41001\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"79\"/>"   // New and Open swap
        "<Shortcut id=\"41002\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"78\"/>"
        "<Shortcut id=\"42003\" Ctrl=\"no\" Alt=\"yes\" Shift=\"no\" Key=\"122\" nth=\"1\"/>"  // the second key of Undo
        "<Shortcut id=\"42007\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"0\"/>"     // Select All: none
        "<Shortcut id=\"44023\" Ctrl=\"yes\" Alt=\"yes\" Shift=\"no\" Key=\"107\"/>" // Zoom In, on the numeric keypad
        "<Shortcut id=\"48501\" Ctrl=\"yes\" Alt=\"yes\" Shift=\"no\" Key=\"70\"/>"  // Chrono Text has none of these
        "</InternalCommands>"
        "<Macros><Macro name=\"a\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"0\"><Action type=\"2\"/></Macro></Macros>"
        "<UserDefinedCommands><Command name=\"b\" Key=\"0\">firefox</Command><Command name=\"c\" Key=\"0\">firefox</Command></UserDefinedCommands>"
        "<PluginCommands><PluginCommand moduleName=\"d.dll\" internalID=\"1\" Key=\"65\"/></PluginCommands>"
        "<ScintillaKeys><ScintKey ScintID=\"2338\" menuCmdID=\"0\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"46\">"
        "<NextKey Ctrl=\"no\" Alt=\"yes\" Shift=\"no\" Key=\"46\"/></ScintKey>"
        "<ScintKey ScintID=\"2336\" menuCmdID=\"0\" Ctrl=\"yes\" Alt=\"yes\" Shift=\"no\" Key=\"46\"/></ScintillaKeys>");
    QCOMPARE(message, QString("Shortcuts taken over: 8.\n\nNot taken over:\nMacro › a: it has no step that Chrono Text can do\n\nAlso not taken over:\nCommands that Chrono Text doesn't have: 1.\nCommands of plugins: 1.\nOwn commands: 2.\n\n"
                              "Lost their key:\nFile › New: Ctrl+N\nFile › Open...: Ctrl+O\nText area › Delete to the start of the next word: Ctrl+Del"));
    QCOMPARE(shown(save), QString("F9"));
    QCOMPARE(shown("File/New"), QString("Ctrl+O"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+N"));
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+Z Alt+F11"));
    QCOMPARE(shown("Edit/Select All"), QString());
    QCOMPARE(shown("View/Zoom/Zoom In (Ctrl+Mouse Wheel Up)"), QString("Ctrl+Alt+Num++"));
    QCOMPARE(shown("Text area/LINEDELETE"), QString("Ctrl+Del Alt+Del"));
    QCOMPARE(shown("Text area/DELWORDRIGHT"), QString("Ctrl+Alt+Del"));
    // Every other command and the custom texts stay.
    QCOMPARE(shown("File/Reload from Disk"), QString("Ctrl+Alt+F12"));
    QCOMPARE(m_window->customTexts()->all().size(), 3);
    QVERIFY(!message.contains("firefox"));
    start();
    QCOMPARE(shown(save), QString("F9"));
}

void TestImportExport::keysThatAreLeftOut()
{
    const QString message = importShortcuts(
        "<InternalCommands>"
        "<Shortcut id=\"41006\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"68\"/>"  // Save: Ctrl+D, which another command has
        "<Shortcut id=\"41001\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"83\"/>"  // New: Ctrl+S, which Save keeps then
        "<Shortcut id=\"41002\" Ctrl=\"no\" Alt=\"yes\" Shift=\"no\" Key=\"70\"/>"  // Open: Alt+F opens the menu File
        "<Shortcut id=\"41003\" Ctrl=\"no\" Alt=\"no\" Shift=\"yes\" Key=\"65\"/>"  // Close: types text
        "<Shortcut id=\"41007\" Ctrl=\"no\" Alt=\"no\" Shift=\"no\" Key=\"255\"/>"  // Save All: a key nobody knows
        "</InternalCommands>");
    QVERIFY(message.startsWith("Shortcuts taken over: 2.\n\nNot taken over:\n"));
    QVERIFY(message.endsWith("\n\nLost their key:\nFile › Save: Ctrl+S\nText area › Duplicate the selection or the line: Ctrl+D"));
    QStringList lines = message.section("\n\n", 1, 1).split('\n').mid(1);
    lines.sort();
    QCOMPARE(lines, QStringList({"File › Close: Shift+A is reserved", "File › Open...: Alt+F is reserved", "File › Save All: its key isn't known to Chrono Text"}));
    // The file wins over the command that had the key.
    QCOMPARE(shown(save), QString("Ctrl+D"));
    QCOMPARE(shown("Text area/SELECTIONDUPLICATE"), QString());
    QCOMPARE(shown("File/New"), QString("Ctrl+S"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+O"));
    QCOMPARE(shown("File/Close"), QString("Ctrl+W"));
    // A long list is cut.
    QByteArray many;
    for (int number = 46002; number < 46020; ++number)
        many += "<Shortcut id=\"" + QByteArray::number(number) + "\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"68\"/>";
    const QString cut = importShortcuts("<InternalCommands>" + many + "</InternalCommands>");
    QCOMPARE(cut.count("is already used by"), 15);
    QVERIFY2(cut.contains(QRegularExpression("\nand \\d more")), qPrintable(cut));
}

void TestImportExport::aDamagedShortcutsFile()
{
    m_preferences->openShortcuts();
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    window->setFileDialogs({[this](QWidget *, const QString &) { return at("shortcuts.xml"); }, {}});
    const QByteArray good = "<NotepadPlus><InternalCommands><Shortcut id=\"41006\" Key=\"120\"/></InternalCommands>";
    for (const QByteArray &text : {good, QByteArray("<NotepadPlus></NotepadPlus>"), QByteArray("<Other><InternalCommands/></Other>"), QByteArray()}) {
        write("shortcuts.xml", text);
        during({press("OK")}, [window] { importFile(window); });
        QVERIFY(m_messages.last().startsWith("This file has no keyboard shortcuts of Chrono Text, or it is damaged."));
        QCOMPARE(shown(save), QString("Ctrl+S"));
    }
    // A whole one is a change in the window, as any other.
    write("shortcuts.xml", good + "</NotepadPlus>");
    during({press("OK")}, [window] { importFile(window); });
    QCOMPARE(shown(save), QString("F9"));
    QVERIFY(window->hasChanges());
    during({press("Discard")}, [window] { window->cancelButton()->click(); });
    QCOMPARE(shown(save), QString("Ctrl+S"));
}

// In both windows for a file, and each time as at first.
void TestImportExport::theTickBoxes()
{
    const Step look = [](QWidget *window) {
        auto *dialog = qobject_cast<QFileDialog *>(window);
        QVERIFY(dialog != nullptr);
        auto *overwrite = dialog->findChild<QCheckBox *>("overwriteKeys");
        auto *clear = dialog->findChild<QCheckBox *>("clearShortcuts");
        QVERIFY(overwrite != nullptr && clear != nullptr);
        QCOMPARE(overwrite->text(), QString("Overwrite existing keys"));
        QCOMPARE(clear->text(), QString("Clear existing shortcuts before import"));
        const auto topOf = [dialog](const QWidget *widget) { return widget->mapTo(dialog, QPoint()).y(); };
        QVERIFY(topOf(overwrite) < topOf(clear) && topOf(clear) < topOf(dialog->findChild<QWidget *>("fileNameEdit")));
        QVERIFY(overwrite->isChecked() && overwrite->isEnabled() && !clear->isChecked());
        overwrite->click();
        clear->click();
        QVERIFY(overwrite->isChecked() && !overwrite->isEnabled());
        clear->click();
        QVERIFY(!overwrite->isChecked() && overwrite->isEnabled());
        dialog->reject();
    };
    for (int time = 0; time < 2; ++time)
        during({look}, [this] { m_window->actionFor(Command::Import)->trigger(); });
    m_preferences->openShortcuts();
    during({look}, [this] { importFile(m_preferences->shortcutsWindow()); });
    // Preferences has no shortcuts.
    m_preferences->open();
    during({[](QWidget *window) {
               auto *dialog = qobject_cast<QFileDialog *>(window);
               QVERIFY(dialog != nullptr && dialog->findChild<QCheckBox *>("overwriteKeys") == nullptr);
               dialog->reject();
           }},
           [this] { m_preferences->window()->importButton()->click(); });
}

const QByteArray ours = R"({"Application": {"Name": "Chrono Text"},
    "Shortcuts": {"File/Save": ["Ctrl+N", "F9"], "File/Open...": [], "Edit/Undo": ["Ctrl+K,Ctrl+U"]},
    "Custom texts": [{"Text": "Kind regards", "Keys": ["Ctrl+Alt+K", "Ctrl+D"]}, {"Text": "Mine", "Keys": ["F10"]}]})";

void TestImportExport::withoutOverwriting()
{
    m_window->customTexts()->set({"mine", "Mine"});
    write("ours.json", ours);
    importAll({"ours.json"}, {press("OK")}, {.overwrites = false, .clears = false});
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 3.\n\nNot taken over:\n"
                                        "Edit › Undo: Ctrl+K is already used by Edit › Comment/Uncomment › Single Line Comment\n"
                                        "File › Save: Ctrl+N is already used by File › New\n"
                                        "Custom › Kind regards: Ctrl+D is already used by Text area › Duplicate the selection or the line"));
    QCOMPARE(shown(save), QString("Ctrl+S F9"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+O"));
    QCOMPARE(shown("File/New"), QString("Ctrl+N"));
    QCOMPARE(m_window->customTexts()->all().size(), 5);  // "Mine" isn't doubled
    QCOMPARE(shown("Custom text/mine"), QString("F10"));
    QCOMPARE(shown("Custom text/" + m_window->customTexts()->all().last().id), QString("Ctrl+Alt+K"));
    importAll({"ours.json"}, {press("OK")});
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 5.\n\nLost their key:\n"
                                        "File › New: Ctrl+N\n"
                                        "Edit › Comment/Uncomment › Single Line Comment: Ctrl+K\n"
                                        "Text area › Duplicate the selection or the line: Ctrl+D"));
    QCOMPARE(shown(save), QString("Ctrl+N F9"));
    QCOMPARE(shown("File/New"), QString());
    QCOMPARE(shown("File/Open..."), QString());
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+K,Ctrl+U"));
    QCOMPARE(shown("Edit/Comment/Uncomment/Single Line Comment"), QString());  // it has the first of the two
    QCOMPARE(shown("Text area/SELECTIONDUPLICATE"), QString());
    QCOMPARE(m_window->customTexts()->all().size(), 5);
}

// Clear is a change in the window as well: Cancel brings everything back, and OK keeps exactly what the file has.
void TestImportExport::cancelAfterClear()
{
    m_window->customTexts()->set({"own", "Own"});
    setKeys("File/New", {key("Ctrl+Alt+F11")});
    m_window->keyboardCommands().saveKeys();
    write("ours.json", ours);
    const Step choose = [this](QWidget *window) {
        auto *dialog = qobject_cast<QFileDialog *>(window);
        QVERIFY(dialog != nullptr);
        dialog->findChild<QCheckBox *>("clearShortcuts")->click();
        dialog->setDirectory(m_folder->path());
        dialog->findChild<QLineEdit *>("fileNameEdit")->setText(at("ours.json"));
        static_cast<QDialog *>(dialog)->accept();
    };
    const auto isFromFile = [this] {
        QStringList texts;
        for (const CustomText &each : m_window->customTexts()->all())
            texts << each.text;
        QCOMPARE(texts, QStringList({"Kind regards", "Mine"}));
        QCOMPARE(shown("File/New"), QString());  // its default is a key of the file
        QCOMPARE(shown("File/Close"), QString("Ctrl+W"));
        QCOMPARE(shown(save), QString("Ctrl+N F9"));
    };
    setKeys("File/Close", {key("F12")});
    m_window->keyboardCommands().saveKeys();
    m_preferences->openShortcuts();
    during({choose, press("OK")}, [this] { importFile(m_preferences->shortcutsWindow()); });
    isFromFile();
    // Compared with the defaults: New had another key of the user, and Open... has none by the choice of the file.
    QVERIFY(m_messages.last().contains("\nFile › New: Ctrl+N\n"));
    QVERIFY(!m_messages.last().contains("Ctrl+Alt+F11") && !m_messages.last().contains("F12") && !m_messages.last().contains("Open..."));
    during({press("Discard")}, [this] { m_preferences->shortcutsWindow()->cancelButton()->click(); });
    QCOMPARE(shown("File/New"), QString("Ctrl+Alt+F11"));
    QCOMPARE(shown("File/Close"), QString("F12"));
    QCOMPARE(m_window->customTexts()->all().last().text, QString("Own"));
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    m_preferences->openShortcuts();
    during({choose, press("OK")}, [this] { importFile(m_preferences->shortcutsWindow()); });
    m_preferences->shortcutsWindow()->okButton()->click();
    start();
    isFromFile();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestImportExport test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_import_export.moc"
