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

#include "documents/column_editor.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "main_window.h"
#include "menu_table.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QComboBox>
#include <QFontDatabase>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_column_editor.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The font of the text is there on every system
// v0.0.26: Initial release

using namespace chrono_text;

class TestColumnEditor : public QObject
{
    Q_OBJECT

private slots:
    // Columns need a font whose characters are all as wide.
    void initTestCase() { QCOMPARE_GE(QFontDatabase::addApplicationFont(":/fonts/cascadia/CascadiaMono-Regular.ttf"), 0); }
    void init();
    void cleanup();

    void itHasItsTitleAndIsNotModal();
    void theUnchosenFieldsAreGreyed();
    void textGoesIntoEveryRowOfAColumn();
    void numbersReplaceTheSelectedPartOfEachRow();
    void severalCaretsAreNumberedTopToBottom();
    void withoutASelectionItGoesFromTheCaretsLineToTheLast();
    void itIsOneUndoStep();
    void hexNumbersWithUpperCaseAndLeadingZeros();
    void aWrongCharacterShowsTheBalloonAndInsertsNothing_data();
    void aWrongCharacterShowsTheBalloonAndInsertsNothing();
    void emptyFieldsInsertZeros();
    void theValuesAreKeptBetweenStarts();

private:
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    void setText(const char *text) { area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text)); area()->send(SCI_EMPTYUNDOBUFFER); }
    QByteArray text() const
    {
        const auto length = area()->send(SCI_GETLENGTH);
        QByteArray buffer(static_cast<qsizetype>(length) + 1, Qt::Uninitialized);
        area()->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(length + 1), reinterpret_cast<Scintilla::sptr_t>(buffer.data()));
        buffer.truncate(static_cast<qsizetype>(length));
        return buffer;
    }
    Scintilla::sptr_t at(int line, int column) const { return area()->send(SCI_FINDCOLUMN, static_cast<Scintilla::uptr_t>(line), column); }
    void selectColumn(int line, int column, int lastLine, int lastColumn)
    {
        area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, at(line, column));
        area()->send(SCI_SETRECTANGULARSELECTIONCARET, at(lastLine, lastColumn));
        const auto lastEnd = area()->send(SCI_GETLINEENDPOSITION, static_cast<Scintilla::uptr_t>(lastLine));
        if (at(lastLine, lastColumn) == lastEnd)
            area()->send(SCI_SETRECTANGULARSELECTIONCARETVIRTUALSPACE,
                         lastColumn - area()->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(lastEnd)));
    }
    QByteArray selectionText(int index) const
    {
        const auto n = static_cast<Scintilla::uptr_t>(index);
        const auto start = area()->send(SCI_GETSELECTIONNSTART, n);
        return text().mid(static_cast<qsizetype>(start), static_cast<qsizetype>(area()->send(SCI_GETSELECTIONNEND, n) - start));
    }
    ColumnEditor *open()
    {
        m_window->actionFor(Command::ColumnEditor)->trigger();
        return m_window->columnEditor();
    }
    template <typename T>
    T *field(const char *name) const { return m_window->columnEditor()->findChild<T *>(QString::fromLatin1(name)); }
    void numbers(const char *initial, const char *increase, const char *repeat, const char *format = "dec", int leading = 0)
    {
        field<QRadioButton>("numberMode")->setChecked(true);
        field<QLineEdit>("initial")->setText(QString::fromLatin1(initial));
        field<QLineEdit>("increase")->setText(QString::fromLatin1(increase));
        field<QLineEdit>("repeat")->setText(QString::fromLatin1(repeat));
        field<QRadioButton>(format)->setChecked(true);
        field<QComboBox>("leading")->setCurrentIndex(leading);
    }
    void clickOk() { field<QPushButton>("ok")->click(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestColumnEditor::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get());
}

void TestColumnEditor::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestColumnEditor::itHasItsTitleAndIsNotModal()
{
    ColumnEditor *editor = open();
    QVERIFY(editor != nullptr);
    QVERIFY(editor->isVisible());
    QCOMPARE(editor->windowTitle(), QString("Column / Multi-Selection Editor"));
    QVERIFY(!editor->isModal());
    QCOMPARE(field<QRadioButton>("textMode")->text(), QString("&Text to Insert"));
    QCOMPARE(field<QRadioButton>("numberMode")->text(), QString("&Number to Insert"));
    QCOMPARE(field<QPushButton>("ok")->text(), QString("OK"));
    QVERIFY(field<QPushButton>("ok")->isDefault());
    QComboBox *leading = field<QComboBox>("leading");
    QCOMPARE(leading->count(), 3);
    QCOMPARE(leading->itemText(1), QString("Zeros"));
    QCOMPARE(field<QComboBox>("letters")->itemText(1), QString("A-F"));
    QCOMPARE(field<QRadioButton>("hex")->text(), QString("&Hex"));
}

void TestColumnEditor::theUnchosenFieldsAreGreyed()
{
    open();
    field<QRadioButton>("textMode")->setChecked(true);
    QVERIFY(field<QLineEdit>("text")->isEnabled());
    QVERIFY(!field<QLineEdit>("initial")->isEnabled());
    QVERIFY(!field<QComboBox>("leading")->isEnabled());
    QVERIFY(!field<QRadioButton>("hex")->isEnabled());
    field<QRadioButton>("numberMode")->setChecked(true);
    QVERIFY(!field<QLineEdit>("text")->isEnabled());
    QVERIFY(field<QLineEdit>("repeat")->isEnabled());
    field<QRadioButton>("dec")->setChecked(true);
    QVERIFY(!field<QComboBox>("letters")->isEnabled());  // the letters only matter for Hex
    field<QRadioButton>("hex")->setChecked(true);
    QVERIFY(field<QComboBox>("letters")->isEnabled());
}

void TestColumnEditor::textGoesIntoEveryRowOfAColumn()
{
    setText("abcdef\nab\nabcdef\n");
    selectColumn(0, 4, 2, 4);
    open();
    field<QRadioButton>("textMode")->setChecked(true);
    field<QLineEdit>("text")->setText("XY");
    clickOk();
    QCOMPARE(text(), QByteArray("abcdXYef\nab  XY\nabcdXYef\n"));
    QVERIFY(!m_window->columnEditor()->isVisible());
    // The same rows stay selected, around what was inserted.
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 3);
    for (int row = 0; row < 3; ++row)
        QCOMPARE(selectionText(row), QByteArray("XY"));
}

void TestColumnEditor::numbersReplaceTheSelectedPartOfEachRow()
{
    setText("abcdef\nabcdef\nabcdef\n");
    selectColumn(0, 1, 2, 3);
    open();
    numbers("1", "1", "");
    clickOk();
    QCOMPARE(text(), QByteArray("a1def\na2def\na3def\n"));
    QCOMPARE(selectionText(2), QByteArray("3"));
}

void TestColumnEditor::severalCaretsAreNumberedTopToBottom()
{
    setText("a\nb\nc\n");
    area()->send(SCI_SETSELECTION, static_cast<Scintilla::uptr_t>(at(2, 1)), at(2, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(0, 1)), at(0, 1));
    area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(at(1, 1)), at(1, 1));
    open();
    numbers("10", "5", "");
    clickOk();
    QCOMPARE(text(), QByteArray("a10\nb15\nc20\n"));
}

void TestColumnEditor::withoutASelectionItGoesFromTheCaretsLineToTheLast()
{
    setText("first\nabc\na\nabcdef");
    area()->send(SCI_GOTOPOS, at(1, 2));
    open();
    numbers("1", "1", "", "dec", 1);
    clickOk();
    // From the caret's line, at its column; the short line gets spaces up to it.
    QCOMPARE(text(), QByteArray("first\nab1c\na 2\nab3cdef"));
}

void TestColumnEditor::itIsOneUndoStep()
{
    setText("abc\nabc\nabc");
    area()->send(SCI_GOTOPOS, 0);
    open();
    field<QRadioButton>("textMode")->setChecked(true);
    field<QLineEdit>("text")->setText("-");
    clickOk();
    QCOMPARE(text(), QByteArray("-abc\n-abc\n-abc"));
    area()->send(SCI_UNDO);
    QCOMPARE(text(), QByteArray("abc\nabc\nabc"));
}

void TestColumnEditor::hexNumbersWithUpperCaseAndLeadingZeros()
{
    setText("x\nx\nx\nx\n");
    selectColumn(0, 1, 3, 1);
    open();
    numbers("e", "1", "", "hex", 1);
    field<QComboBox>("letters")->setCurrentIndex(1);
    clickOk();
    QCOMPARE(text(), QByteArray("x0E\nx0F\nx10\nx11\n"));
}

void TestColumnEditor::aWrongCharacterShowsTheBalloonAndInsertsNothing_data()
{
    QTest::addColumn<QString>("format");
    QTest::addColumn<QString>("fieldName");
    QTest::addColumn<QString>("entry");
    QTest::addColumn<QString>("balloon");
    QTest::newRow("decimal initial") << "dec" << "initial" << "1a" << "Entered string \"1a\":\nDecimal numbers only use 0-9!";
    QTest::newRow("hex increase") << "hex" << "increase" << "g" << "Entered string \"g\":\nHex numbers use 0-9, A-F!";
    QTest::newRow("octal repeat") << "oct" << "repeat" << "9" << "Entered string \"9\":\nOct numbers only use 0-7!";
    QTest::newRow("binary initial") << "bin" << "initial" << "12" << "Entered string \"12\":\nBin numbers only use 0-1!";
}

void TestColumnEditor::aWrongCharacterShowsTheBalloonAndInsertsNothing()
{
    QFETCH(QString, format);
    QFETCH(QString, fieldName);
    QFETCH(QString, entry);
    QFETCH(QString, balloon);
    setText("abc\nabc\n");
    area()->send(SCI_GOTOPOS, 0);
    ColumnEditor *editor = open();
    numbers("1", "1", "1", qPrintable(format));
    QLineEdit *wrong = field<QLineEdit>(qPrintable(fieldName));
    wrong->setText(entry);
    clickOk();
    QCOMPARE(text(), QByteArray("abc\nabc\n"));
    QVERIFY(editor->isVisible());
    QCOMPARE(editor->balloonField(), wrong);
    QCOMPARE(editor->balloonText(), balloon);
    // Put right, it inserts.
    wrong->setText("1");
    clickOk();
    QVERIFY(text() != QByteArray("abc\nabc\n"));
    QVERIFY(editor->balloonText().isEmpty());
}

void TestColumnEditor::emptyFieldsInsertZeros()
{
    setText("a\na\n");
    selectColumn(0, 1, 1, 1);
    open();
    numbers("", "", "");
    clickOk();
    QCOMPARE(text(), QByteArray("a0\na0\n"));
}

void TestColumnEditor::theValuesAreKeptBetweenStarts()
{
    open();
    numbers("7", "3", "2", "oct", 2);
    field<QLineEdit>("text")->setText("kept");
    clickOk();
    m_window = std::make_unique<MainWindow>(m_settings.get());
    open();
    QVERIFY(field<QRadioButton>("numberMode")->isChecked());
    QCOMPARE(field<QLineEdit>("initial")->text(), QString("7"));
    QCOMPARE(field<QLineEdit>("increase")->text(), QString("3"));
    QCOMPARE(field<QLineEdit>("repeat")->text(), QString("2"));
    QVERIFY(field<QRadioButton>("oct")->isChecked());
    QCOMPARE(field<QComboBox>("leading")->currentIndex(), 2);
    QCOMPARE(field<QLineEdit>("text")->text(), QString("kept"));
}

QTEST_MAIN(TestColumnEditor)
#include "test_column_editor.moc"
