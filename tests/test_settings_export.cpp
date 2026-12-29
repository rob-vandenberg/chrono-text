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
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "main_window.h"
#include "preferences.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/import_export/c_import_export.h"
#include "chrono/import_export/c_parts_dialog.h"
#include "chrono/sections_window/c_settings_window.h"
#include "theme_editor/theme_editor_window.h"

#include "theme_editor/existing_theme_dialog.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_settings_export.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: A file with the setting that is gone
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.160: Files with clear names and places
// v1.2.159: The Theme Editor is ThemeEditorWindow
// v1.2.156: The boxes are a CDialogBox
// v1.2.155: The themes are JSON files; settings files of older versions can still hold XML ones
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.97: The files of 0.2.97, and those of older versions
// v0.2.96: Waits for the layout
// v0.1.67: A damaged theme is named; room between the buttons
// v0.1.66: Initial release

using chrono_text::TextTheme;
namespace text_themes = chrono_text::text_themes;

class TestSettingsExport : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup() { endProgram(); }

    void theButtonsAndTheProposedName();
    void aRoundTripOfEverySection();
    void anImportIsAChangeLikeAnyOther();
    void importedThemesCountAtOnce();
    void aThemeThatCantBeWritten();
    void whatIsNotKnownOrNotAllowedIsSkipped();
    void aFileThatIsNoExportChangesNothing();
    void aFileThatCantBeWritten();
    void aThemeThatIsNotThere();
    void theButtonsNeverTouch();
    void theThemeEditorIsAskedFirst();

private:
    void startProgram();
    void openSettings();
    void endProgram();
    // As Delete All Settings and its restart do.
    void deleteAllSettings();
    CSettingsWindow *window() const { return m_preferences->window(); }
    QString folder() const { return m_folder->path() + "/" CONFIG_ROOT "chrono-text/"; }
    QJsonObject exported();
    // Imports these; `messages` gets the texts of the boxes that came, answered with `answers`.
    void import(const QJsonObject &settings, const QStringList &answers = {});
    // The same from a file of an older version, which has themes too.
    void importOld(const QJsonObject &settings, const QStringList &answers = {});
    void importFile(const QByteArray &text, const QStringList &answers = {});
    // Presses a button in each box that comes, one after the other.
    void answer(const QStringList &buttons, const std::function<void()> &action);
    static QByteArray read(const QString &path);
    static void write(const QString &path, const QByteArray &text);
    // The theme that came with the program, with another text color in its first style.
    static QByteArray changedTheme(const char *color);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_mainWindow;
    std::unique_ptr<chrono_text::Preferences> m_preferences;
    QString m_exportTo;
    QString m_proposed;
    QStringList m_messages;
    bool m_takesThemes = false;
};

void TestSettingsExport::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSettingsExport::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_exportTo = m_folder->filePath("export.json");
    m_takesThemes = false;
    startProgram();
}

void TestSettingsExport::startProgram()
{
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings);
    m_mainWindow = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<chrono_text::Preferences>(*m_mainWindow, *m_appearance, *m_settings);
    m_mainWindow->show();
    openSettings();
}

void TestSettingsExport::openSettings()
{
    QTRY_VERIFY(window() == nullptr);  // one that was closed is gone
    m_preferences->open();
    m_preferences->importExport().setFileDialogs({[this](QWidget *, const QString &) { return QStringList{m_folder->filePath("import.json")}; },
                                                  [this](QWidget *, const QString &proposed, const CSaveFileDialog::Question &) {
                                                      m_proposed = proposed;
                                                      return m_exportTo;
                                                  }});
}

void TestSettingsExport::endProgram()
{
    m_preferences.reset();
    m_mainWindow.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestSettingsExport::deleteAllSettings()
{
    const QStringList changed = text_themes::changedShipped();
    endProgram();
    QVERIFY(QFile::remove(folder() + "settings.conf"));
    for (const QString &file : changed)
        QVERIFY(QFile::remove(file));
    startProgram();
}

QByteArray TestSettingsExport::read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("none");
}

void TestSettingsExport::write(const QString &path, const QByteArray &text)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(text), text.size());
}

QByteArray TestSettingsExport::changedTheme(const char *color)
{
    using namespace chrono_text;
    LayeredTheme theme = *theme_files::shipped(text_themes::lightDefault);
    theme.languages["cpp"].parts[5].text = QColor(QLatin1Char('#') + QLatin1String(color));
    return theme_json::write(theme);
}

void TestSettingsExport::answer(const QStringList &buttons, const std::function<void()> &action)
{
    m_messages.clear();
    QStringList left = buttons;
    QPointer<CPartsDialog> chosen;
    QObject running;  // ends the looking
    // A timer of its own for each look: an answer can open the next window, and a timer never runs inside itself.
    const std::function<void()> look = [&] {
        QTimer::singleShot(1, &running, look);
        auto *box = qobject_cast<CDialog *>(CWindowBlocker::current());
        // The part of the window is ticked already, and the themes when the test wants them.
        if (auto *parts = qobject_cast<CPartsDialog *>(box); parts != nullptr && parts != chosen && parts->isVisible()) {
            chosen = parts;
            if (QCheckBox *themes = parts->box(chrono::FilePart::EditorThemes); themes != nullptr)
                themes->setChecked(m_takesThemes);
            parts->actionButton()->click();
            if (parts->isVisible())
                parts->reject();
            return;
        }
        const auto *message = qobject_cast<CDialogBox *>(box);
        const auto *existing = qobject_cast<chrono_text::ExistingThemeDialog *>(box);
        if ((message == nullptr && existing == nullptr) || !box->isVisible())
            return;
        m_messages += message != nullptr ? message->text() : existing->field()->text();
        const QString wanted = left.isEmpty() ? QString() : left.takeFirst();
        for (QPushButton *each : buttonsOf(*box)) {
            if (each->text().remove('&') == wanted) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL(qPrintable("not expected: " + m_messages.last()));
    };
    look();
    action();
    QCOMPARE(left, QStringList());
}

QJsonObject TestSettingsExport::exported()
{
    answer({}, [this] { window()->exportButton()->click(); });
    const QJsonObject all = QJsonDocument::fromJson(read(m_exportTo)).object();
    return all["Programs"].toObject()["Chrono Text"].toObject()["Settings"].toObject();
}

void TestSettingsExport::import(const QJsonObject &settings, const QStringList &answers)
{
    importFile(QJsonDocument(QJsonObject{{"Application", QJsonObject{{"Name", "Chrono Text"}, {"Version", "0.2.97"}}}, {"Settings", settings}}).toJson(), answers);
}

void TestSettingsExport::importOld(const QJsonObject &settings, const QStringList &answers)
{
    importFile(QJsonDocument(QJsonObject{{"program", "Chrono Text"}, {"version", "0.1.0"}, {"settings", settings}}).toJson(), answers);
}

void TestSettingsExport::importFile(const QByteArray &text, const QStringList &answers)
{
    write(m_folder->filePath("import.json"), text);
    answer(answers, [this] { window()->importButton()->click(); });
}

void TestSettingsExport::theButtonsAndTheProposedName()
{
    QVERIFY(QTest::qWaitForWindowExposed(window()));
    const QPushButton *import = window()->importButton();
    const QPushButton *exporting = window()->exportButton();
    QCOMPARE(import->text(), QString("Import..."));
    QCOMPARE(exporting->text(), QString("Export..."));
    QCOMPARE(import->toolTip(), QString("Import all settings from a file"));
    QCOMPARE(exporting->toolTip(), QString("Export all settings to a file"));
    const auto left = [this](const QWidget *each) { return each->mapTo(window(), QPoint(0, 0)).x(); };
    QVERIFY(left(import) < left(exporting));
    QCOMPARE(left(import), left(window()->sectionList()));
    QTRY_COMPARE(left(exporting) + exporting->width(), left(window()->sectionList()) + window()->sectionList()->width());
    QCOMPARE(import->mapTo(window(), QPoint(0, 0)).y(), window()->okButton()->mapTo(window(), QPoint(0, 0)).y());
    exported();
    QVERIFY(m_proposed.endsWith("/Chrono Text " + QDate::currentDate().toString(Qt::ISODate) + ".json"));
}

void TestSettingsExport::aRoundTripOfEverySection()
{
    const QJsonObject defaults = exported();
    for (const char *outside : {"search/text", "search/replacement", "search/history", "recent-files/list", "ColumnEditor/text"})
        QVERIFY2(!defaults.contains(outside), outside);
    // Every box the other way around, and a value of each other kind in every section.
    QJsonObject other = defaults;
    for (auto each = other.begin(); each != other.end(); ++each) {
        if (each.value().isBool())
            each.value() = !each.value().toBool();
    }
    const std::vector<std::pair<QString, QJsonValue>> chosen = {
        {"appearance/theme", "dark"}, {"appearance/scale", 120}, {"editor/dark-mode-colors", "My own.json"},
        {"editor/light-mode-colors", "Zenburn.json"}, {"regional-formats/date-order", "YMD"}, {"regional-formats/date-separator", "-"}, {"regional-formats/date-follows-system", false}, {"search/mode", "extended"}, {"languages/hidden", QJsonArray{"ada", "asm"}},
        {"languages/own-extensions", QJsonArray{"mine python"}}, {"languages/own-keywords/python-instre1", "chronos kairos"},
        {"files/recent-files", 3}, {"editor/caret-blink-rate", 900},
        {"search/opacity", 45}, {"ColumnEditor/numbers", true}, {"ColumnEditor/initial", "7"}, {"ColumnEditor/format", 2}};
    for (const auto &[key, value] : chosen)
        other[key] = value;
    write(folder() + "themes/My own.json", changedTheme("123456"));
    write(folder() + "themes/chrono-light.json", changedTheme("654321"));
    QJsonObject older = other;
    older["files/recent-submenu"] = false;  // of an older version, gone since
    import(older);  // nothing is skipped
    window()->applyButton()->click();
    QVERIFY(!window()->hasChanges());
    const QJsonObject changed = exported();
    for (auto each = other.begin(); each != other.end(); ++each)
        QVERIFY2(changed[each.key()] == each.value(), qPrintable(each.key()));
    for (const QString &key : changed.keys())  // those have files of their own
        QVERIFY2(!key.startsWith("themes/") && !key.startsWith("keyboard-shortcuts/") && !key.startsWith("custom-texts/"), qPrintable(key));

    deleteAllSettings();
    QCOMPARE(exported(), defaults);
    import(changed);
    QCOMPARE(exported(), changed);
    window()->okButton()->click();
    endProgram();
    startProgram();
    QCOMPARE(exported(), changed);
}

void TestSettingsExport::anImportIsAChangeLikeAnyOther()
{
    const QJsonObject before = exported();
    QJsonObject other = before;
    other["appearance/theme"] = "dark";
    other["search/match-case"] = true;
    other["editor/all-styles-bold"] = true;
    other["ColumnEditor/initial"] = "7";
    import(other);
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
    QVERIFY(m_mainWindow->finder()->options().matchesCase);
    QVERIFY(m_mainWindow->textStyler()->allStyles().isBold);
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(exported(), other);
    QVERIFY(m_settings->value("appearance/theme").toString() != "dark");
    QVERIFY(!m_settings->value("search/match-case").toBool());
    answer({"Discard"}, [this] { window()->cancelButton()->click(); });
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::System);
    QVERIFY(!m_mainWindow->textStyler()->allStyles().isBold);
    openSettings();
    QCOMPARE(exported(), before);
    // What the file doesn't have is the default.
    m_appearance->setScale(150);
    import({{"search/match-case", true}});
    QCOMPARE(m_appearance->scale(), 100);
}

void TestSettingsExport::importedThemesCountAtOnce()
{
    write(folder() + "themes/Mine.json", changedTheme("111111"));
    write(folder() + "themes/Stays.json", changedTheme("222222"));
    write(folder() + "themes/chrono-light.json", changedTheme("333333"));
    QJsonObject other = exported();
    other["themes/Mine.json"] = QString::fromUtf8(changedTheme("444444"));
    other["themes/New one.json"] = QString::fromUtf8(changedTheme("555555"));
    other["editor/light-mode-colors"] = "New one.json";
    // One has the name of a theme that exists. The settings wait for Apply, the themes don't.
    m_takesThemes = true;
    importOld(other, {"Overwrite"});
    QCOMPARE(m_messages, QStringList("Mine"));
    QCOMPARE(m_mainWindow->textStyler()->modeThemes().light, QString("New one.json"));
    QCOMPARE(read(folder() + "themes/Mine.json"), changedTheme("444444"));
    QCOMPARE(read(folder() + "themes/New one.json"), changedTheme("555555"));
    QCOMPARE(read(folder() + "themes/Stays.json"), changedTheme("222222"));
    QCOMPARE(read(folder() + "themes/chrono-light.json"), changedTheme("333333"));  // an import adds themes, and takes none away
    answer({"Discard"}, [this] { window()->cancelButton()->click(); });
    QCOMPARE(m_mainWindow->textStyler()->modeThemes().light, text_themes::lightDefault);
    QVERIFY(m_mainWindow->textStyler()->themeNames().contains("New one.json"));
    openSettings();
    answer({"Overwrite", "Overwrite"}, [this] { window()->importButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(m_settings->value("editor/light-mode-colors").toString(), QString("New one.json"));
}

void TestSettingsExport::aThemeThatCantBeWritten()
{
    QJsonObject other = exported();
    other["themes/New one.json"] = QString::fromUtf8(changedTheme("555555"));
    QVERIFY(QDir().rmdir(folder() + "themes"));
    write(folder() + "themes", "no folder");
    m_takesThemes = true;
    importOld(other, {"OK"});
    QVERIFY(m_messages.value(0).startsWith("Not imported:\nTheme \"New one\": the file "));
    QVERIFY(m_messages.value(0).contains(chrono_text::shownPath("themes/New one.json")));
    QVERIFY(!m_mainWindow->textStyler()->themeNames().contains("New one.json"));
    QVERIFY(QFile::remove(folder() + "themes"));
}

void TestSettingsExport::whatIsNotKnownOrNotAllowedIsSkipped()
{
    QJsonObject other = exported();
    other["appearance/theme"] = "dark";
    other["from/a-newer-version"] = true;
    other["appearance/scale"] = "large";
    other["appearance/language"] = QJsonObject();  // no value at all
    other["themes/..%2F..%2Foutside.json"] = QString::fromUtf8(changedTheme("555555"));
    other["themes/Broken.json"] = "no theme";
    importOld(other, {"OK"});
    QCOMPARE(m_messages, QStringList("Skipped settings: 5. This version of Chrono Text doesn't know them, or their value isn't allowed."));
    QCOMPARE(m_appearance->theme(), chrono_text::Theme::Dark);
    QCOMPARE(m_appearance->scale(), 100);
    window()->applyButton()->click();
    QVERIFY(!QFile::exists(m_folder->filePath("outside.json")));
    QVERIFY(QDir(folder() + "themes").isEmpty());
    QVERIFY(!m_settings->contains("from/a-newer-version"));
}

void TestSettingsExport::aFileThatIsNoExportChangesNothing()
{
    const QJsonObject before = exported();
    const QString none = "This file has nothing that Chrono Text can import, or it is damaged.";
    for (const QByteArray &text : {QByteArray(), QByteArray("Dear reader"), QByteArray("{\"program\": \"Chrono Text\", \"settings\": {\"appearance/theme\": \"dark\""),
                                   QByteArray("[1, 2]"), QByteArray("{\"program\": \"<b>bold</b>\", \"settings\": {}}")}) {
        importFile(text, {"OK"});
        QVERIFY(m_messages.value(0).startsWith(none));
    }
    importFile("{\"program\": \"Chrono Mail\", \"settings\": {\"appearance/theme\": \"dark\"}}", {"OK"});
    QVERIFY(m_messages.value(0).startsWith("This file was made by Chrono Mail. Its settings can't be used in Chrono Text."));
    QVERIFY(QFile::remove(m_folder->filePath("import.json")));
    answer({"OK"}, [this] { window()->importButton()->click(); });
    QVERIFY(m_messages.value(0).startsWith("The file can't be read."));
    QVERIFY(!window()->hasChanges());
    QCOMPARE(exported(), before);
}

void TestSettingsExport::aFileThatCantBeWritten()
{
    m_exportTo = m_folder->filePath("no folder/export.json");
    answer({"OK"}, [this] { window()->exportButton()->click(); });
    QCOMPARE(m_messages.size(), 1);
    QVERIFY(m_messages.first().startsWith("The file can't be written.\n\n" + chrono_text::shownPath(m_exportTo) + ": "));
    QVERIFY(!QFile::exists(m_exportTo));
}

void TestSettingsExport::aThemeThatIsNotThere()
{
    QJsonObject other = exported();
    other["editor/dark-mode-colors"] = "Gone away.json";
    import(other, {"OK"});
    QCOMPARE(m_messages, QStringList("The theme \"Gone away\" isn't there. The default theme is used instead."));
    QCOMPARE(m_mainWindow->textStyler()->modeThemes().dark, text_themes::darkDefault);
}

void TestSettingsExport::theButtonsNeverTouch()
{
    m_preferences->openThemeEditor();
    const chrono_text::ThemeEditorWindow *editor = m_preferences->themeEditor();
    for (const int scale : {50, 100, 150, 200}) {
        m_appearance->setScale(scale);
        QTest::qWait(50);
        const auto gap = [](const QWidget *left, const QWidget *right) {
            return right->mapToGlobal(QPoint(0, 0)).x() - left->mapToGlobal(QPoint(left->width(), 0)).x();
        };
        for (QWidget *each : {static_cast<QWidget *>(window()), static_cast<QWidget *>(m_preferences->themeEditor())}) {
            each->resize(1, 1);  // as small as it goes
            QCoreApplication::processEvents();
        }
        const int between = gap(window()->importButton(), window()->exportButton());
        QVERIFY(between > 0);
        QVERIFY2(gap(window()->restoreDefaultsButton(), window()->okButton()) >= between, qPrintable(QString::number(scale)));
        QVERIFY2(gap(editor->restoreDefaultsButton(), editor->okButton()) >= between, qPrintable(QString::number(scale)));
    }
    m_appearance->setScale(100);
}

void TestSettingsExport::theThemeEditorIsAskedFirst()
{
    QJsonObject other = exported();
    other["editor/all-styles-bold"] = true;
    m_preferences->openThemeEditor();
    chrono_text::AllStyles italic;
    italic.isItalic = true;
    m_mainWindow->textStyler()->setAllStyles(italic);
    QVERIFY(m_preferences->themeEditor()->hasChanges());
    import(other, {"Cancel"});
    QVERIFY(m_messages.value(0).startsWith("Save the changes you made to the theme"));
    QVERIFY(m_preferences->themeEditor()->isVisible());
    QVERIFY(!m_mainWindow->textStyler()->allStyles().isBold);
    import(other, {"Discard"});
    QVERIFY(m_mainWindow->textStyler()->allStyles().isBold);
    QVERIFY(!m_mainWindow->textStyler()->isEditing());
    QTRY_VERIFY(m_preferences->themeEditor() == nullptr);
    // The other way around: the Theme Editor would change files that the import replaces.
    answer({"Cancel"}, [this] { m_preferences->openThemeEditor(); });
    QCOMPARE(m_messages, QStringList("You imported settings that are not saved yet. Save them before the Theme Editor opens?"));
    QVERIFY(m_preferences->themeEditor() == nullptr);
    answer({"Save"}, [this] { m_preferences->openThemeEditor(); });
    QVERIFY(m_preferences->themeEditor() != nullptr);
    QVERIFY(!window()->hasChanges());
    QVERIFY(m_settings->value("editor/all-styles-bold").toBool());
}

QTEST_MAIN(TestSettingsExport)

#include "test_settings_export.moc"
