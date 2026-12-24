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

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/file_types.h"
#include "documents/save_dialog.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/opening_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <QAbstractItemModel>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_save_dialog.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.2.156: Our own modal in place of Qt's
// v1.0.133: Uses the Chrono C++ library
// v0.2.74: The last type is Zig, since that language was added
// v0.1.57: Initial release

using namespace chrono_text;

// The file types of Open and Save As, "Append extension" with its setting, and that no file is overwritten without a question.
class TestSaveDialog : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theTypes();
    void theExtensionIsAdded_data();
    void theExtensionIsAdded();
    void nothingIsOverwrittenWithoutTheQuestion_data();
    void nothingIsOverwrittenWithoutTheQuestion();
    void savingAgainKeepsTheName_data();
    void savingAgainKeepsTheName();
    void anotherTypeChangesTheExtension();
    void appendAndTheTypeGoTogether();
    void theListOnlyShowsTheType();
    void aFolderIsOpened();
    void theSettingIsTheOpposite();
    void aCancelKeepsAppendExtension();
    void openStartsWithAllTypes();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    void write(const QString &name, const QByteArray &bytes = "old") const;
    QByteArray read(const QString &name) const;
    // Saves the current tab; `use` works in the dialog. Answers the question before overwriting with `replaces`.
    void saveAs(const std::function<void(SaveDialog &)> &use, bool replaces = true);
    static QLineEdit *name(const QDialog &dialog) { return dialog.findChild<QLineEdit *>("fileNameEdit"); }
    static QComboBox *types(const QDialog &dialog) { return dialog.findChild<QComboBox *>("fileTypeCombo"); }
    static QCheckBox *append(const SaveDialog &dialog);
    // As a user does it, with the keys.
    static void choose(const SaveDialog &dialog, const QString &start);
    static void press(SaveDialog &dialog) { QTest::keyClick(name(dialog), Qt::Key_Return); }
    Document *current() const { return m_window->documentTabs()->current(); }
    FileCommands *files() const { return m_window->fileCommands(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
    QStringList m_questions;
};

void TestSaveDialog::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSaveDialog::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_questions.clear();
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    files()->setAsker([this](QWidget *, const Question &question) {
        m_questions += question.text;
        return question.answers.front();
    });
    FileSettings settings;
    settings.startFolder = FileSettings::StartFolder::This;
    settings.folder = m_folder->path();
    files()->setSettings(settings);
    m_window->show();
}

void TestSaveDialog::cleanup()
{
    if (m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestSaveDialog::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

QByteArray TestSaveDialog::read(const QString &name) const
{
    QFile file(path(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("none");
}

void TestSaveDialog::saveAs(const std::function<void(SaveDialog &)> &use, bool replaces)
{
    // Two timers: the dialog waits for its question while `use` still runs, and a timer doesn't fire in its own answer.
    QTimer look;
    QTimer answer;
    bool isUsed = false;
    connect(&answer, &QTimer::timeout, this, [&] {
        if (auto *question = qobject_cast<CDialogBox *>(CWindowBlocker::current()); question != nullptr) {
            m_questions += question->text();
            question->pushButton(replaces ? CDialogBox::Yes : CDialogBox::No)->click();
        }
    });
    connect(&look, &QTimer::timeout, this, [&] {
        auto *dialog = qobject_cast<SaveDialog *>(CWindowBlocker::current());
        if (dialog == nullptr)
            return;
        if (isUsed) {
            dialog->reject();  // it stayed open
            return;
        }
        isUsed = true;
        use(*dialog);
    });
    answer.start(20);
    look.start(20);
    files()->saveAs(current());
    QVERIFY(isUsed);
}

QCheckBox *TestSaveDialog::append(const SaveDialog &dialog)
{
    for (QCheckBox *box : dialog.findChildren<QCheckBox *>()) {
        if (box->text() == "Append extension")
            return box;
    }
    return nullptr;
}

void TestSaveDialog::choose(const SaveDialog &dialog, const QString &start)
{
    QComboBox *list = types(dialog);
    int wanted = 0;
    while (wanted < list->count() && !list->itemText(wanted).startsWith(start))
        ++wanted;
    QVERIFY(wanted < list->count());
    QTest::keyClick(list, Qt::Key_Home);  // All types
    while (list->currentIndex() < wanted)
        QTest::keyClick(list, Qt::Key_Down);
}

void TestSaveDialog::theTypes()
{
    const std::vector<FileType> all = fileTypes({});
    QCOMPARE(all[0].text, QString("All types (*)"));
    QCOMPARE(all[1].text, QString("Normal text file (*.txt)"));
    QCOMPARE(all[2].text, QString("Flash ActionScript file (*.as;*.mx)"));
    QCOMPARE(all.back().text, QString("Zig source file (*.zig;*.zon)"));
    QCOMPARE(all[static_cast<std::size_t>(fileTypeOf(all, "python"))].text, QString("Python file (*.py;*.pyw;*.pyx;*.pxd;*.pxi;*.pyi)"));
    QCOMPARE(fileTypeOf(all, "nonsense"), 0);
    const std::vector<FileType> less = fileTypes({"python", "ada"});
    QCOMPARE(less.size(), all.size() - 2);
    QCOMPARE(fileTypeOf(less, "python"), 0);
}

void TestSaveDialog::theExtensionIsAdded_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<bool>("appends");
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("saved");
    QTest::newRow("python") << "python" << true << "note" << "note.py";
    QTest::newRow("normal text") << "normal" << true << "note" << "note.txt";
    QTest::newRow("it has one") << "python" << true << "note.dat" << "note.dat";
    QTest::newRow("only a dot in front") << "python" << true << ".noterc" << ".noterc";
    QTest::newRow("in a folder with a dot") << "python" << true << "some.folder/note" << "some.folder/note.py";
    QTest::newRow("off") << "python" << false << "note" << "note";
}

void TestSaveDialog::theExtensionIsAdded()
{
    QFETCH(QString, language);
    QFETCH(bool, appends);
    QFETCH(QString, typed);
    QFETCH(QString, saved);
    QVERIFY(QDir(m_folder->path()).mkdir("some.folder"));
    current()->setTextFromFile("new");
    current()->setLanguage(language);
    FileSettings settings = files()->settings();
    settings.appendsExtension = appends;
    files()->setSettings(settings);
    saveAs([&](SaveDialog &dialog) {
        QCOMPARE(append(dialog)->isChecked(), appends);
        QCOMPARE(types(dialog)->currentIndex() > 0, appends);
        name(dialog)->setText(typed);
        press(dialog);
    });
    QCOMPARE(read(saved), QByteArray("new"));
    QCOMPARE(current()->path(), path(saved));
    QVERIFY(m_questions.isEmpty());
}

void TestSaveDialog::nothingIsOverwrittenWithoutTheQuestion_data()
{
    QTest::addColumn<QString>("existing");
    QTest::addColumn<QString>("typed");
    QTest::newRow("typed with its extension") << "note.py" << "note.py";
    QTest::newRow("the extension is added") << "note.py" << "note";
    QTest::newRow("a name without one, off") << "note" << "note";
}

void TestSaveDialog::nothingIsOverwrittenWithoutTheQuestion()
{
    QFETCH(QString, existing);
    QFETCH(QString, typed);
    write(existing);
    current()->setTextFromFile("new");
    current()->setLanguage("python");
    const auto use = [&](SaveDialog &dialog) {
        append(dialog)->setChecked(existing.contains('.'));
        name(dialog)->setText(typed);
        press(dialog);
    };
    saveAs(use, false);
    QCOMPARE(m_questions.size(), 1);
    QVERIFY(m_questions.first().contains(existing));
    QCOMPARE(read(existing), QByteArray("old"));
    QVERIFY(current()->isNew());
    saveAs(use, true);
    QCOMPARE(m_questions.size(), 2);
    QCOMPARE(read(existing), QByteArray("new"));
}

void TestSaveDialog::savingAgainKeepsTheName_data()
{
    QTest::addColumn<QString>("file");
    for (const char *file : {"Makefile", "LICENSE", ".bashrc", "a.pyw", "a.PY", "archive.tar.gz", "a b.txt",
#ifndef Q_OS_WIN
                             "end.",  // Windows leaves such a dot out
#endif
         })
        QTest::newRow(file) << file;
}

void TestSaveDialog::savingAgainKeepsTheName()
{
    QFETCH(QString, file);
    write(file);
    QVERIFY(files()->openPath(path(file)) != nullptr);
    saveAs([&](SaveDialog &dialog) {
        QCOMPARE(name(dialog)->text(), file);
        press(dialog);
    });
    QCOMPARE(current()->path(), path(file));
    QCOMPARE(m_questions.size(), 1);  // Qt's, before it writes over the same file
    QStringList files = QDir(m_folder->path()).entryList(QDir::Files | QDir::Hidden);
    files.removeAll("settings.conf");
    QCOMPARE(files, QStringList(file));
}

void TestSaveDialog::anotherTypeChangesTheExtension()
{
    current()->setTextFromFile("new");
    saveAs([&](SaveDialog &dialog) {
        name(dialog)->setText("note.txt");
        choose(dialog, "Python file");
        QCOMPARE(name(dialog)->text(), QString("note.py"));
        QTest::keyClick(types(dialog), Qt::Key_Home);
        QCOMPARE(name(dialog)->text(), QString("note.py"));  // All types changes nothing
        name(dialog)->setText(".noterc");
        choose(dialog, "Python file");
        QCOMPARE(name(dialog)->text(), QString(".noterc"));
        name(dialog)->setText("note");
        choose(dialog, "eXtensible");
        QCOMPARE(name(dialog)->text(), QString("note"));  // it has none; it comes when it is saved
        press(dialog);
    });
    QCOMPARE(read("note.xml"), QByteArray("new"));
}

void TestSaveDialog::appendAndTheTypeGoTogether()
{
    current()->setLanguage("python");
    saveAs([&](SaveDialog &dialog) {
        name(dialog)->setText("note.dat");
        append(dialog)->click();
        QCOMPARE(types(dialog)->currentIndex(), 0);
        append(dialog)->click();
        QVERIFY(types(dialog)->currentText().startsWith("Python file"));
        choose(dialog, "Ruby file");
        append(dialog)->click();
        QCOMPARE(types(dialog)->currentIndex(), 0);
        const QString before = name(dialog)->text();
        append(dialog)->click();
        QVERIFY(types(dialog)->currentText().startsWith("Ruby file"));  // the one chosen last
        QCOMPARE(name(dialog)->text(), before);
        append(dialog)->click();
        choose(dialog, "Python file");
        QVERIFY(append(dialog)->isChecked());
        dialog.reject();
    });
}

void TestSaveDialog::theListOnlyShowsTheType()
{
    for (const char *file : {"a.py", "b.pyw", "c.txt", "d"})
        write(file);
    current()->setLanguage("python");
    saveAs([&](SaveDialog &dialog) {
        const auto *list = dialog.findChild<QListView *>("listView");
        const auto shown = [list] {
            QStringList names;
            for (int row = 0; row < list->model()->rowCount(list->rootIndex()); ++row)
                names << list->model()->index(row, 0, list->rootIndex()).data().toString();
            names.sort();
            return names;
        };
        QTRY_COMPARE(shown(), QStringList({"a.py", "b.pyw"}));
        append(dialog)->click();
        QTRY_VERIFY(shown().contains("c.txt") && shown().contains("d"));
        dialog.reject();
    });
}

void TestSaveDialog::aFolderIsOpened()
{
    QVERIFY(QDir(m_folder->path()).mkdir("inside"));
    current()->setTextFromFile("new");
    current()->setLanguage("python");
    saveAs([&](SaveDialog &dialog) {
        name(dialog)->setText("inside");
        press(dialog);
        QCOMPARE(dialog.directory().absolutePath(), path("inside"));
        name(dialog)->setText("note");
        press(dialog);
    });
    QCOMPARE(read("inside/note.py"), QByteArray("new"));
    QCOMPARE(read("inside.py"), QByteArray("none"));
}

void TestSaveDialog::theSettingIsTheOpposite()
{
    m_preferences->open();
    auto *page = m_preferences->window()->findChild<OpeningPage *>();
    page->reloadBox()->setChecked(true);  // not applied yet
    QVERIFY(!page->allTypesBox()->isChecked());
    page->allTypesBox()->setChecked(true);
    QVERIFY(!files()->settings().appendsExtension);
    page->allTypesBox()->setChecked(false);
    current()->setLanguage("python");
    saveAs([&](SaveDialog &dialog) {
        append(dialog)->click();
        dialog.reject();
    });
    QVERIFY(page->allTypesBox()->isChecked());
    QVERIFY(page->reloadBox()->isChecked());
    page->revert();
    QVERIFY(page->allTypesBox()->isChecked());  // the dialog kept it
    QVERIFY(!page->reloadBox()->isChecked());
    saveAs([&](SaveDialog &dialog) {
        choose(dialog, "Python file");
        dialog.reject();
    });
    QVERIFY(!page->allTypesBox()->isChecked());
    QVERIFY(!page->hasChanges());
}

void TestSaveDialog::aCancelKeepsAppendExtension()
{
    current()->setLanguage("python");
    m_settings->setValue("save-dialog/append-extension", false);  // of an earlier version: it doesn't count
    QVERIFY(keptFileSettings(m_settings.get()).appendsExtension);
    saveAs([&](SaveDialog &dialog) {
        append(dialog)->click();
        dialog.reject();
    });
    QVERIFY(!keptFileSettings(m_settings.get()).appendsExtension);
    saveAs([&](SaveDialog &dialog) {
        QVERIFY(!append(dialog)->isChecked());
        QCOMPARE(types(dialog)->currentIndex(), 0);
        dialog.reject();
    });
}

void TestSaveDialog::openStartsWithAllTypes()
{
    LanguageSettings languages;
    languages.hidden = QStringList{"python"};
    m_window->setLanguageSettings(languages);
    bool isSeen = false;
    QTimer::singleShot(50, this, [&] {
        auto *dialog = qobject_cast<QFileDialog *>(CWindowBlocker::current());
        QVERIFY(dialog != nullptr);
        QCOMPARE(types(*dialog)->currentText(), QString("All types (*)"));
        QVERIFY(types(*dialog)->findText("Ruby file (*.rb;*.rbw)") > 0);
        QCOMPARE(types(*dialog)->findText("Python file", Qt::MatchStartsWith), -1);  // switched off in Settings
        isSeen = true;
        dialog->reject();
    });
    files()->open();
    QVERIFY(isSeen);
}

QTEST_MAIN(TestSaveDialog)
#include "test_save_dialog.moc"

