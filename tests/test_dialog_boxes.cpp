// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the dialog boxes and of the kind of each window.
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

#include "chrono/dialog/c_dialog_window.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/sections_window/c_window_look.h"
#include "dialog_boxes.h"
#include "documents/column_editor.h"
#include "documents/column_mode_tip.h"
#include "documents/questions.h"
#include "files_on_disk/rename_window.h"
#include "import_export/export_window.h"
#include "import_export/fitting_list.h"
#include "import_export/import_window.h"
#include "import_export/keybindings_file.h"
#include "import_export/part_tick.h"
#include "keyboard_commands.h"
#include "macros/macros.h"
#include "macros/replace_texts_window.h"
#include "macros/run_macro_window.h"
#include "macros/save_macro_window.h"
#include "search/character_range_window.h"
#include "search/go_to_window.h"
#include "search/search_progress_window.h"
#include "search_results/search_in_results_window.h"
#include "theme_editor_fixture.h"
#include "view/summary_window.h"

#include "theme_editor/existing_theme_dialog.h"

#include <QClipboard>
#include <QLabel>
#include <QPlainTextEdit>

// --- Version ------------------------------------------------------------
// test_dialog_boxes.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.160: Files with clear names and places
// v1.2.156: Initial release

using Type = CDialogBox::Type;

namespace {

// A box in one line: title | type | left / right | default button | how it opens.
QStringList names(const QList<QPushButton *> &buttons)
{
    QStringList all;
    for (const QPushButton *each : buttons)
        all += each->text().remove(QLatin1Char('&'));
    return all;
}

} // namespace

// Every box of the program: its title, its icon, its buttons from left to right, and where it opens.
class TestDialogBoxes : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init();
    void cleanup() { finish(); }

    void aQuestionHasItsIconAndButtons_data();
    void aQuestionHasItsIconAndButtons();
    void theBoxesOfOtherWindowsOpenOnTheMainWindow();
    void theBoxesOfExportAndImport();
    void eachWindowIsOfItsKind_data();
    void eachWindowIsOfItsKind();
    void aLetterInAFieldAnswersNothing();
    void aWindowThatOpensAgainKeepsTheKeyboardWhereItWas();
    void aCopyHoldsTheSummary();
    void enterClosesTheSummaryAlsoAfterAClickInItsText();
    void importNamesNoMoreThanFourFilesThatItCantTake();
    void onlyTheListOfImportScrolls_data();
    void onlyTheListOfImportScrolls();
    void theDiskIsNotLookedAtBehindADialog();
    void theProgramEndsWithADialogOpen();

private:
    QString look(const CDialogBox &box) const;
    // Looks at the box that `action` shows, and answers it with Esc.
    QString seen(const std::function<void()> &action) const;
    CDialog *made(const QString &kind) const;
};

void TestDialogBoxes::init()
{
    start();
    m_window->setGeometry(200, 100, 900, 700);
    window()->move(900, 300);  // the Theme Editor stands elsewhere
}

QString TestDialogBoxes::look(const CDialogBox &box) const
{
    const int middle = box.width() / 2;
    QList<QPushButton *> all = buttonsOf(box);
    const auto place = [&box](const QPushButton *button) { return button->mapTo(&box, QPoint()).x(); };
    std::sort(all.begin(), all.end(), [&place](const QPushButton *one, const QPushButton *other) { return place(one) < place(other); });
    const bool isApart = place(all.constFirst()) < middle && all.size() > 1 && all.at(1)->mapTo(&box, QPoint()).x() - place(all.constFirst()) - all.constFirst()->width() > 20;
    const QStringList left = isApart ? names(all.mid(0, 1)) : QStringList();
    const QStringList right = names(isApart ? all.mid(1) : all);
    QString usual;
    for (QPushButton *each : all) {
        if (each->isDefault())
            usual = names({each}).constFirst();
    }
    // In the middle of the main window, but for half of the odd pixels.
    const bool isInTheMiddle = (box.geometry().center() - m_window->geometry().center()).manhattanLength() <= 2;
    return QStringList{box.windowTitle(), QVariant::fromValue(box.type()).toString(), left.join(", ") + " / " + right.join(", "), usual,
                       QString(box.isBlocking() ? "modal" : "not modal") + (isInTheMiddle ? "" : ", not in the middle")}
        .join(" | ");
}

QString TestDialogBoxes::seen(const std::function<void()> &action) const
{
    QString seen;
    QTimer::singleShot(0, m_window.get(), [this, &seen] {
        auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(box != nullptr);
        seen = look(*box);
        QTest::keyClick(box, Qt::Key_Escape);
        QVERIFY(!box->isVisible());
    });
    action();
    return seen;
}

void TestDialogBoxes::aQuestionHasItsIconAndButtons_data()
{
    QTest::addColumn<Question>("question");
    QTest::addColumn<QString>("type");
    QTest::addColumn<QStringList>("buttons");
    QTest::addColumn<int>("escaped");
    using Kind = Question::Kind;
    const auto add = [](const char *name, Kind kind, const std::vector<Answer> &answers, Answer usual, Type type, const QStringList &buttons, Answer escaped) {
        QTest::newRow(name) << Question{.kind = kind, .title = "Title", .text = "Text", .answers = answers, .defaultAnswer = usual} << QVariant::fromValue(type).toString()
                            << buttons << static_cast<int>(escaped);
    };
    add("information", Kind::Information, {Answer::Ok}, Answer::Ok, Type::Information, {"OK"}, Answer::Ok);
    add("error", Kind::Error, {Answer::Ok}, Answer::Ok, Type::Critical, {"OK"}, Answer::Ok);
    add("yes and no", Kind::Warning, {Answer::Yes, Answer::No}, Answer::Yes, Type::Warning, {"Yes", "No"}, Answer::No);
    add("always", Kind::Question, {Answer::Yes, Answer::AlwaysYes, Answer::No}, Answer::Yes, Type::Confirmation, {"Yes", "Always Yes", "No"}, Answer::No);
    add("trash", Kind::Question, {Answer::Yes, Answer::Cancel}, Answer::Cancel, Type::Confirmation, {"Yes", "Cancel"}, Answer::Cancel);
    add("all", Kind::Question, {Answer::Yes, Answer::YesToAll, Answer::No, Answer::NoToAll, Answer::Cancel}, Answer::Yes, Type::Confirmation,
        {"Yes", "Yes to all", "No", "No to all", "Cancel"}, Answer::Cancel);
    add("folder", Kind::Question, {Answer::ThoseOfNow, Answer::ThoseInFolder, Answer::Cancel}, Answer::ThoseInFolder, Type::Confirmation,
        {"The settings of now", "Those in the folder", "Cancel"}, Answer::Cancel);
}

void TestDialogBoxes::aQuestionHasItsIconAndButtons()
{
    QFETCH(const Question, question);
    QFETCH(const QString, type);
    QFETCH(const QStringList, buttons);
    QFETCH(const int, escaped);
    Answer answer = Answer::Ok;
    // From another window of the program too, it opens on the main window.
    const QString box = seen([&] { answer = askWithMessageBox(window(), question); });
    const QString usual = buttons.at(std::find(question.answers.begin(), question.answers.end(), question.defaultAnswer) - question.answers.begin());
    QCOMPARE(box, QString("Title | %1 |  / %2 | %3 | modal").arg(type, buttons.join(", "), usual));
    QCOMPARE(static_cast<int>(answer), escaped);
    // And each button gives its own answer.
    for (std::size_t each = 0; each < question.answers.size(); ++each) {
        QTimer::singleShot(0, m_window.get(), [&buttons, each] {
            auto *shown = qobject_cast<CDialogBox *>(CWindowBlocker::current());
            QVERIFY(shown != nullptr);
            buttonNamed(*shown, buttons.at(static_cast<qsizetype>(each)))->click();
        });
        QCOMPARE(static_cast<int>(askWithMessageBox(window(), question)), static_cast<int>(question.answers[each]));
    }
}

void TestDialogBoxes::theBoxesOfOtherWindowsOpenOnTheMainWindow()
{
    choose(page()->findChild<ColorChoice *>(), QColor("#123456"));
    QCOMPARE(seen([this] { window()->cancelButton()->click(); }), QString("Unsaved changes | Confirmation | Discard / Save, Cancel | Cancel | modal"));
    window()->applyButton()->click();
    QCOMPARE(seen([this] { window()->restoreDefaultsButton()->click(); }), QString("Restore defaults | Generic | Restore Defaults / Cancel | Cancel | modal"));
    name("Mine", [this] { window()->newButton()->click(); });
    QCOMPARE(seen([this] { window()->deleteButton()->click(); }), QString("Delete theme | Confirmation | Delete Theme / Cancel | Cancel | modal"));
    write(folder() + "wrong.json", "no theme");
    choosesFiles({folder() + "wrong.json"});
    QCOMPARE(seen([this] { window()->importButton()->click(); }), QString("Import Themes | Critical |  / OK | OK | modal"));
    QVERIFY(window()->isVisible());
}

void TestDialogBoxes::theBoxesOfExportAndImport()
{
    QCOMPARE(seen([this] { showColumnModeTip(m_window.get()); }), QString("Column Mode Tip | Information |  / OK | OK | modal"));
    ExportWindow exporting({"Export", "Choose."}, {{"Settings", {}, {{"there.json", "text"}}}}, folder(), window());
    exporting.show();
    write(folder() + "there.json", "older");
    QCOMPARE(seen([&exporting] { exporting.exportButton()->click(); }), QString("Export | Confirmation | Replace / Cancel | Cancel | modal"));
    QVERIFY(exporting.isVisible());
    QCOMPARE(read(folder() + "there.json"), QByteArray("older"));
    exporting.close();
}

CDialog *TestDialogBoxes::made(const QString &kind) const
{
    MainWindow *main = m_window.get();
    const auto none = [](const QString &) { return QString(); };
    if (kind == "summary")
        return new SummaryWindow("Lines: 1", main);
    if (kind == "rename")
        return new RenameWindow("a.txt", 1, none, none, main);
    if (kind == "go to")
        return new GoToWindow(area(), CRegionalFormats(QLocale::c()), main);
    if (kind == "in results")
        return new SearchInResultsWindow(main);
    if (kind == "range")
        return new CharacterRangeWindow([this] { return area(); }, nullptr, main);
    if (kind == "column")
        return new ColumnEditor(nullptr, [this] { return area(); }, main);
    if (kind == "run")
        return new RunMacroWindow(*main->keyboardCommands().macros(), nullptr, main);
    if (kind == "progress")
        return new SearchProgressWindow("Find in Files", "Hits:", main);
    if (kind == "save macro")
        return new SaveMacroWindow(main->keyboardCommands(), KeyboardCommands::macroCommand(Macros::newId()), main);
    if (kind == "change text")
        return new ReplaceTextsWindow({}, window());
    if (kind == "theme name")
        return new ThemeNameDialog("New Theme", "Create", "Mine", window());
    if (kind == "existing theme")
        return new ExistingThemeDialog("Mine", {"Mine.json"}, window());
    if (kind == "import") {
        ImportedFile file;
        file.parts.push_back({.path = "/a/file.json"});
        return new ImportWindow({file}, window());
    }
    return new ExportWindow({"Export", "Choose."}, {{"Settings", {}, {{"a.json", "text"}}}}, folder(), window());
}

void TestDialogBoxes::eachWindowIsOfItsKind_data()
{
    QTest::addColumn<QString>("title");
    QTest::addColumn<QStringList>("buttons");
    QTest::addColumn<QString>("kind");
    const QString box = "dialog box";
    const QString withFields = "window with fields";
    const QString onTop = "normal window on top";
    QTest::newRow("summary") << "Summary" << QStringList{"OK"} << box;
    QTest::newRow("progress") << "Find in Files" << QStringList{"Cancel"} << box;
    QTest::newRow("rename") << "Rename" << QStringList{"OK", "Cancel"} << withFields;
    QTest::newRow("go to") << "Go to..." << QStringList{"Go", "Cancel"} << withFields;
    QTest::newRow("in results") << "Find in these search results" << QStringList{"Find All", "Cancel"} << withFields;
    QTest::newRow("save macro") << "Save Macro" << QStringList{"OK", "Cancel"} << withFields;
    QTest::newRow("change text") << "Change Text" << QStringList{"OK", "Cancel"} << withFields;
    QTest::newRow("theme name") << "New Theme" << QStringList{"Create", "Cancel"} << withFields;
    QTest::newRow("existing theme") << "Import Theme" << QStringList{"Overwrite", "Rename", "Cancel"} << withFields;
    QTest::newRow("import") << "Import" << QStringList{"Import", "Cancel"} << withFields;
    QTest::newRow("export") << "Export" << QStringList{"Export", "Cancel"} << withFields;
    QTest::newRow("range") << "Find Characters in Range" << QStringList{"Find", "Close"} << onTop;
    QTest::newRow("column") << "Column / Multi-Selection Editor" << QStringList{"OK", "Cancel"} << onTop;
    QTest::newRow("run") << "Run a Macro Multiple Times" << QStringList{"Run", "Cancel"} << onTop;
}

void TestDialogBoxes::eachWindowIsOfItsKind()
{
    QFETCH(const QString, title);
    QFETCH(const QStringList, buttons);
    QFETCH(const QString, kind);
    QPointer<CDialog> box = made(QTest::currentDataTag());
    const bool isBox = kind == "dialog box";
    QCOMPARE(qobject_cast<CDialogBox *>(box.data()) != nullptr, isBox);
    QCOMPARE(qobject_cast<CDialogWindow *>(box.data()) != nullptr, !isBox);
    box->show();
    box->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), box);
    QCOMPARE(box->windowTitle(), title);
    QCOMPARE(names(buttonsOf(*box)), buttons);
    // Enter never overwrites.
    QVERIFY(buttonsOf(*box).at(buttons.constFirst() == "Overwrite" ? 1 : 0)->isDefault());
    // The progress of Find in Files blocks nothing.
    QCOMPARE(box->isBlocking(), kind != "normal window on top" && title != "Find in Files");
    QCOMPARE(box->windowModality(), Qt::NonModal);
    QCOMPARE(CWindowBlocker::isBlocked(m_window.get()), box->isBlocking());
    QCOMPARE(box->minimumSize() == box->maximumSize(), isBox);
    QVERIFY(!box->windowFlags().testFlag(Qt::WindowMinimizeButtonHint));
    QCOMPARE(box->windowFlags().testFlag(Qt::WindowMaximizeButtonHint), kind == "normal window on top");
    if (kind != "normal window on top")
        QVERIFY((box->geometry().center() - m_window->geometry().center()).manhattanLength() <= 2);
    // The keyboard starts in a field, when there is one.
    if (!isBox)
        QVERIFY(!buttonsOf(*box).contains(box->focusWidget()));
    QTest::keyClick(box, Qt::Key_Escape);
    QTRY_VERIFY(box == nullptr || !box->isVisible());
    QVERIFY(!CWindowBlocker::isBlocked(m_window.get()));
    delete box;
}

void TestDialogBoxes::aLetterInAFieldAnswersNothing()
{
    CharacterRangeWindow box([this] { return area(); }, nullptr, m_window.get());
    box.show();
    box.activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), &box);
    const QPushButton *close = buttonNamed(box, "Close");
    QTest::keyClick(box.focusWidget(), Qt::Key_C);
    QTest::qWait(250);  // longer than a click with the keyboard takes
    QVERIFY(box.isVisible());
    QTest::keyClick(box.windowHandle(), close->shortcut()[0].key(), Qt::AltModifier);
    QTRY_VERIFY(!box.isVisible());
}

void TestDialogBoxes::aWindowThatOpensAgainKeepsTheKeyboardWhereItWas()
{
    CharacterRangeWindow box([this] { return area(); }, nullptr, m_window.get());
    box.show();
    QRadioButton *down = nullptr;
    for (QRadioButton *each : box.findChildren<QRadioButton *>()) {
        if (each->text().remove('&') == "Down")
            down = each;
    }
    down->setFocus();
    QTest::keyClick(&box, Qt::Key_Escape);
    QVERIFY(!box.isVisible());
    box.show();
    QCOMPARE(box.focusWidget(), down);
    // Find leaves it open.
    buttonNamed(box, "Find")->click();
    QVERIFY(box.isVisible());
}

void TestDialogBoxes::enterClosesTheSummaryAlsoAfterAClickInItsText()
{
    QPointer<SummaryWindow> box = new SummaryWindow("Lines: 12", m_window.get());
    box->show();
    box->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), box);
    auto *field = box->findChild<QPlainTextEdit *>();
    QTest::mouseClick(field->viewport(), Qt::LeftButton);
    QCOMPARE(box->focusWidget(), field);
    QTest::keyClick(field, Qt::Key_Return);
    QTRY_VERIFY(box == nullptr || !box->isVisible());
}

void TestDialogBoxes::importNamesNoMoreThanFourFilesThatItCantTake()
{
    const auto linesFor = [this](int files) {
        std::vector<ImportedFile> all(static_cast<std::size_t>(files));
        for (ImportedFile &file : all) {
            file.path = "/a/damaged.json";
            file.problem = ImportedFile::Problem::Nothing;
        }
        return ImportWindow(all, window()).problems()->text().split('\n');
    };
    QCOMPARE(linesFor(4).size(), 5);  // the first line says what they are
    QCOMPARE(linesFor(40).size(), 6);
    QCOMPARE(linesFor(40).constLast(), QString("and 36 more"));
    // A whole folder: it fits on the screen of a small laptop, with the bar of the desktop and a title bar.
    std::vector<ImportedFile> folder(40);
    for (std::size_t i = 0; i < folder.size(); ++i) {
        folder[i].path = QString("/a/a file with some name %1.json").arg(i);
        if (i % 2 == 0)
            folder[i].parts.push_back({.path = folder[i].path});
        else
            folder[i].problem = ImportedFile::Problem::Nothing;
    }
    ImportWindow box(folder, window());
    box.show();
    constexpr int smallScreen = 720 - 44;
    QVERIFY2(box.height() <= CWindowLook::scaledSize(smallScreen), qPrintable(QString::number(box.height())));
}

void TestDialogBoxes::onlyTheListOfImportScrolls_data()
{
    QTest::addColumn<int>("files");
    QTest::addColumn<bool>("scrolls");
    QTest::addColumn<bool>("hasLongName");
    QTest::newRow("a few") << 1 << false << false;
    QTest::newRow("many") << 12 << true << false;
    QTest::newRow("a long name") << 1 << false << true;
}

void TestDialogBoxes::onlyTheListOfImportScrolls()
{
    QFETCH(const int, files);
    QFETCH(const bool, scrolls);
    QFETCH(const bool, hasLongName);
    constexpr int mostHeight = 320;
    std::vector<ImportedFile> all;
    for (int i = 0; i < files; ++i) {
        ImportedFile file;
        file.path = QString("/a/a file with a name of some words %1.json").arg(i);
        file.parts.push_back({.path = file.path});
        file.parts.push_back({.kind = ImportedPart::Kind::Shortcuts, .path = file.path});
        all.push_back(file);
    }
    ImportedFile theme;
    theme.path = "/a/theme.json";
    theme.parts.push_back({.kind = ImportedPart::Kind::Theme, .path = theme.path, .theme = "a theme with a name that is quite a lot longer than most"});
    if (hasLongName)
        all.push_back(theme);
    ImportedFile damaged;
    damaged.path = "/a/" + QString("averylongnamewithoutspaces").repeated(6) + ".json";
    damaged.problem = ImportedFile::Problem::Nothing;
    all.push_back(damaged);
    ImportWindow box(all, window());
    box.show();
    auto *list = box.findChild<FittingList *>();
    const auto isRight = [&] {
        QCoreApplication::sendPostedEvents();
        const QRect inList(list->mapTo(&box, QPoint()), list->size());
        const QRect message(box.problems()->mapTo(&box, QPoint()), box.problems()->size());
        // Each note is whole.
        for (const PartTick *tick : box.ticks()) {
            if (tick->box()->width() < tick->box()->sizeHint().width() || list->viewport()->width() < tick->box()->sizeHint().width())
                return false;
            if (tick->note()->height() < tick->note()->heightForWidth(tick->note()->width()) || tick->visibleRegion().isEmpty() != (tick->y() >= list->viewport()->height()))
                return false;
        }
        if (list->viewport()->height() != list->height())
            return false;
        const int most = CWindowLook::scaledSize(mostHeight);
        return list->verticalScrollBar()->isVisible() == scrolls && !list->isAncestorOf(box.problems()) && message.top() > inList.bottom()
               && box.problems()->height() >= box.problems()->heightForWidth(box.problems()->width())
               && box.importButton()->mapTo(&box, QPoint()).y() > message.bottom() && (scrolls ? list->height() >= most : list->height() <= most);
    };
    QTRY_VERIFY(isRight());
    const int first = box.height();
    // Narrower: the message takes more lines, and the window becomes higher.
    box.resize(box.minimumWidth(), box.height());
    QTRY_VERIFY(hasLongName || box.height() > first);
    QTRY_VERIFY(isRight());
    box.resize(box.width() + 300, box.height() + 100);
    QTRY_VERIFY(isRight());
}

void TestDialogBoxes::aCopyHoldsTheSummary()
{
    SummaryWindow box("Lines: 12", m_window.get());
    box.setAttribute(Qt::WA_DeleteOnClose, false);
    box.show();
    QTest::keyClick(&box, Qt::Key_C, Qt::ControlModifier);
    const QString copied = QApplication::clipboard()->text();
    QVERIFY2(copied.contains("Summary\n") && copied.contains("Lines: 12\n") && copied.contains("OK"), qPrintable(copied));
}

void TestDialogBoxes::theDiskIsNotLookedAtBehindADialog()
{
    write(folder() + "changed.txt", "one");
    m_window->fileCommands()->openPaths({folder() + "changed.txt"});
    QCoreApplication::processEvents();  // a tab that opens is looked at too
    int asked = 0;
    m_window->fileCommands()->setAsker([&asked](QWidget *, const Question &) {
        ++asked;
        return Answer::Yes;
    });
    SummaryWindow box("Lines: 1", m_window.get());
    box.setAttribute(Qt::WA_DeleteOnClose, false);
    box.show();
    QVERIFY(QFile::remove(folder() + "changed.txt"));
    m_window->activateWindow();  // as a click on it can do for a moment
    QTRY_COMPARE(QApplication::activeWindow(), &box);
    QCOMPARE(asked, 0);
    box.close();
    m_window->activateWindow();
    QTRY_COMPARE(asked, 1);
}

void TestDialogBoxes::theProgramEndsWithADialogOpen()
{
    // As Exit in the menu of the tray icon, with the Theme Editor open too.
    SummaryWindow box("Lines: 1", m_window.get());
    box.setAttribute(Qt::WA_DeleteOnClose, false);
    box.show();
    QVERIFY(CWindowBlocker::isBlocked(window()));
    QVERIFY(m_window->exit());
    QVERIFY(!m_window->isVisible());
}

QTEST_MAIN(TestDialogBoxes)
#include "test_dialog_boxes.moc"
