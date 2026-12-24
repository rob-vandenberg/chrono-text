#include "documents/encoding_menu.h"
#include "documents/language_menu.h"
#include "documents/line_ending_menu.h"
#include "documents/status_bar_menu.h"
#include "menu_table.h"
#include "search/finder.h"
#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/status_bar_sections.h"
#include "main_window.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFile>
#include <QLabel>
#include <QLocale>
#include <QTemporaryDir>
#include <QTranslator>
#include <QAction>
#include <QContextMenuEvent>
#include <QSettings>
#include <QStatusBar>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_status_bar.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.1.153: The lines have the colour of separators in a window
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.1.46: The tick boxes, and clicking the sections
// v0.1.43: The lines in a stronger color; the column of a caret past the end of its line
// v0.0.42: The lines between the sections
// v0.0.41: Equal shares; the short form of the encoding; a change of language
// v0.0.39: The sections never overlap; their short forms
// v0.0.15: Initial release

using namespace chrono_text;

namespace {

using Sections = StatusBarSections;

// A language whose words are longer than the English ones.
class LongWords : public QTranslator
{
public:
    bool isEmpty() const override { return false; }
    QString translate(const char *context, const char *source, const char *, int) const override
    {
        if (qstrcmp(context, "StatusBar") != 0)
            return {};
        QString text = QString::fromLatin1(source);
        return text.replace("length", "Zeichenkettenlaenge").replace("lines", "Zeilenanzahl").replace("Ln", "Zeilennummer")
            .replace("Col", "Spaltennummer").replace("Unix", "Unixzeilenende").replace("INS", "EINF").replace("Pos", "Position");
    }
};

} // namespace

class TestStatusBar : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void aNewFileShowsItsSixFields();
    void lengthCountsBytesAndColCountsTabs();
    void numbersHaveTheSystemsSeparators();
    void aCaretPastTheEndOfItsLineShowsItsColumn();
    void oneSelectionShowsCharactersAndLines();
    void aColumnSelectionShowsRowsAndWidth();
    void severalSelectionsShowTheirCount();
    void anOpenedFileShowsItsLineEndingAndEncoding();
    void insertSwitchesToOvr();
    void theFieldsFollowTheCurrentTab();
    void everySectionGetsAnEqualShare();
    void theEncodingLosesItsExplanation();
    void aChangeOfLanguageIsMeasuredAgain();
    void aLineStandsBetweenTheSections();
    void aRightClickOpensTheSixTickBoxes();
    void withAllSixOffTheBarStays();
    void findNextShowsItsResultWithEveryBoxOff();
    void theTextsFitWithEveryCombinationOfBoxes();
    void theBoxesAreKeptForTheNextStart();
    void aClickOpensTheMenuOfTheMenuBar();
    void aClickOnTheEditModeChangesIt();
    void theSectionsNeverOverlap_data();
    void theSectionsNeverOverlap();
    void roomIsGivenUpInOrder();
    void theShortFormsOfThePosition();
    void theLanguageIsCutOffWithDots();
    void nothingJumpsWhileTyping();
    void aShortenedPositionStaysShort();
    void onlyAShortenedSectionHasATooltip();

private:
    // The text area reports a moved caret or selection while it paints, as on screen.
    QStringList fields() const
    {
        area()->repaint();
        return m_window->documentStatusBar()->fieldTexts();
    }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void type(const char *text) { area()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text)); }

    // A right click there, as Qt reports it.
    static StatusBarMenu *openBoxes(QWidget *place)
    {
        const QPoint middle = place->rect().center();
        QContextMenuEvent event(QContextMenuEvent::Mouse, middle, place->mapToGlobal(middle));
        QApplication::sendEvent(place, &event);
        return place->window()->findChild<StatusBarMenu *>();
    }
    static void click(QMenu *menu, int index) { QTest::mouseClick(menu, Qt::LeftButton, {}, menu->actionGeometry(menu->actions()[index]).center()); }
    // The box of the menu, in its order.
    bool isOn(int index) const
    {
        constexpr Sections::Section order[] = {Sections::Language, Sections::Size, Sections::Position, Sections::LineEnding, Sections::Encoding, Sections::TypingMode};
        return sections()->isSwitchedOn(order[index]);
    }
    void clickOn(Sections::Section section) const { QTest::mouseClick(sections(), Qt::LeftButton, {}, sections()->label(section)->geometry().center()); }
    StatusBarSections *sections() const { return m_window->findChild<StatusBarSections *>(); }
    QString shown(Sections::Section section) const
    {
        const QLabel *label = sections()->label(section);
        return label->isVisible() ? label->text() : QString();
    }
    // At 100%; the window is as wide as that at the scale in use.
    void setWidth(int width)
    {
        m_window->resize(width * programScale() / 100, m_window->height());
        QCoreApplication::processEvents();
    }
    QList<QRect> places() const
    {
        QList<QRect> places;
        for (int section = 0; section < Sections::sectionCount; ++section)
            places.append(sections()->label(static_cast<Sections::Section>(section))->geometry());
        return places;
    }
    // How much is given up: 0 everything is whole, up to the last, the position that is empty.
    int given() const;
    bool isEveryTextInItsPlace() const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestStatusBar::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
}

void TestStatusBar::cleanup()
{
    m_window.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestStatusBar::aNewFileShowsItsSixFields()
{
    QCOMPARE(fields(), QStringList({"Normal text file", "length: 0    lines: 1", "Ln: 1    Col: 1    Pos: 1", "Unix (LF)",
                                    "UTF-8", "INS"}));
}

void TestStatusBar::lengthCountsBytesAndColCountsTabs()
{
    type("ab\t\xC3\xA9");  // "é" is two bytes
    QCOMPARE(fields()[1], QString("length: 5    lines: 1"));
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 6    Pos: 6"));  // the tab reaches column 5 at the default width 4
    type("\nx");
    QCOMPARE(fields()[1], QString("length: 7    lines: 2"));
    QCOMPARE(fields()[2], QString("Ln: 2    Col: 2    Pos: 8"));
}

void TestStatusBar::numbersHaveTheSystemsSeparators()
{
    const QByteArray many(1500, 'x');
    area()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(many.size()), reinterpret_cast<Scintilla::sptr_t>(many.constData()));
    QCOMPARE(fields()[1], QString("length: %1    lines: 1").arg(CRegionalFormats().number(1500, 0)));
    // The computer's own formats change while the numbers follow it.
    CRegionalFormats other(QLocale("de_DE"));
    m_window->setRegionalFormats(other);
    QCOMPARE(fields()[1], QString("length: 1.500    lines: 1"));
    QEvent change(QEvent::LocaleChange);
    QCoreApplication::sendEvent(m_window.get(), &change);
    QCOMPARE(fields()[1], QString("length: %1    lines: 1").arg(CRegionalFormats().number(1500, 0)));
    // A user's own separator stays.
    other.setFollowsSystem(CRegionalFormats::Group::Numbers, false);
    m_window->setRegionalFormats(other);
    QCoreApplication::sendEvent(m_window.get(), &change);
    QCOMPARE(fields()[1], QString("length: 1.500    lines: 1"));
}

void TestStatusBar::aCaretPastTheEndOfItsLineShowsItsColumn()
{
    type("ab");
    area()->send(SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION | SCVS_USERACCESSIBLE);
    QTest::keyClick(area(), Qt::Key_Right);
    QTest::keyClick(area(), Qt::Key_Right);
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 5    Pos: 3"));
}

void TestStatusBar::oneSelectionShowsCharactersAndLines()
{
    type("h\xC3\xA9llo\nworld");
    area()->send(SCI_SETSEL, 0, 3);
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 3    Sel: 2 | 1"));  // two characters, three bytes
    area()->send(SCI_SETSEL, 0, 10);
    QCOMPARE(fields()[2], QString("Ln: 2    Col: 4    Sel: 9 | 2"));
}

void TestStatusBar::aColumnSelectionShowsRowsAndWidth()
{
    type("abc\nab\nabc");
    area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, 0);
    area()->send(SCI_SETRECTANGULARSELECTIONCARET, 10);
    QVERIFY(fields()[2].endsWith("Sel: 3x3 -> 8"));
    area()->send(SCI_CHARLEFTRECTEXTEND);  // Alt+Shift+Left, as a person narrows the column
    QCOMPARE(fields()[2].section("    ", 2), QString("Sel: 3x2 = 6"));
}

void TestStatusBar::severalSelectionsShowTheirCount()
{
    type("one two three");
    area()->send(SCI_SETMULTIPLESELECTION, 1);
    area()->send(SCI_SETSELECTION, 0, 3);
    area()->send(SCI_ADDSELECTION, 4, 7);
    QVERIFY(fields()[2].endsWith("Sel 2 : 6 | 2"));
}

void TestStatusBar::anOpenedFileShowsItsLineEndingAndEncoding()
{
    const QString path = m_folder->filePath("windows.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("\xEF\xBB\xBFone\r\ntwo");
    file.close();
    m_window->fileCommands()->openPath(path);
    QCOMPARE(fields()[3], QString("Windows (CR LF)"));
    QCOMPARE(fields()[4], QString("UTF-8-BOM"));
}

void TestStatusBar::insertSwitchesToOvr()
{
    QTest::keyClick(area(), Qt::Key_Insert);
    QCOMPARE(fields()[5], QString("OVR"));
    QTest::keyClick(area(), Qt::Key_Insert);
    QCOMPARE(fields()[5], QString("INS"));
}

void TestStatusBar::theFieldsFollowTheCurrentTab()
{
    type("first");
    Document *second = m_window->fileCommands()->newFile();
    QCOMPARE(fields()[1], QString("length: 0    lines: 1"));
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[0]);
    QCOMPARE(fields()[1], QString("length: 5    lines: 1"));
    m_window->documentTabs()->setCurrent(second);
    QCOMPARE(fields()[2], QString("Ln: 1    Col: 1    Pos: 1"));
}

int TestStatusBar::given() const
{
    const auto isWhole = [this](Sections::Section section) { return shown(section) == sections()->fullText(section); };
    int given = isWhole(Sections::Language) ? 0 : shown(Sections::Language).isEmpty() ? 2 : 1;
    int step = 3;
    for (const auto section : {Sections::Encoding, Sections::Size, Sections::LineEnding, Sections::Position}) {
        if (!isWhole(section))
            given = step;
        ++step;
    }
    for (const auto section : {Sections::Size, Sections::LineEnding, Sections::Position}) {
        if (shown(section).isEmpty())
            given = step;
        ++step;
    }
    return given;
}

bool TestStatusBar::isEveryTextInItsPlace() const
{
    int left = 0;
    bool isFirst = true;
    for (const auto section : {Sections::Language, Sections::Size, Sections::Position, Sections::LineEnding,
                               Sections::Encoding, Sections::TypingMode}) {
        const QLabel *label = sections()->label(section);
        if (shown(section).isEmpty())
            continue;
        const QRect place = label->geometry();
        if ((isFirst && place.left() != 0) || place.left() < left || place.right() >= sections()->width()
            || label->fontMetrics().horizontalAdvance(label->text()) > place.width()) {
            qWarning() << sections()->width() << section << label->text() << place << left;
            return false;
        }
        left = place.right() + 1;
        isFirst = false;
    }
    return !shown(Sections::Encoding).isEmpty() && sections()->fullText(Sections::Encoding).startsWith(shown(Sections::Encoding))
           && shown(Sections::TypingMode) == sections()->fullText(Sections::TypingMode);
}

void TestStatusBar::everySectionGetsAnEqualShare()
{
    type("one\ntwo");
    for (const int scale : {100, 150, 200}) {
        setProgramScale(scale);
        for (const int width : {1600, 1200, 800, 640, 560, 480, 420, 360, 320}) {
            setWidth(width);
            area()->repaint();
            setWidth(width + 1);  // measured again, with the texts of now
            // What each box has more than its text, the least blank space after it aside, is the same for all.
            QList<int> shares;
            int right = 0;
            for (int index = 0; index < Sections::sectionCount; ++index) {
                const auto section = static_cast<Sections::Section>(index);
                const QLabel *label = sections()->label(section);
                if (shown(section).isEmpty())
                    continue;
                const bool hasGaps = label->text().contains("  ");
                const int blank = section == Sections::TypingMode ? 0 : scaledSize(hasGaps ? 12 : 4);
                shares.append(label->width() - label->fontMetrics().horizontalAdvance(label->text()) - blank);
                right = std::max(right, label->geometry().right() + 1);
            }
            if (given() == 1)
                shares.removeFirst();  // the language is cut off: the others have no more than they need
            const auto [least, most] = std::minmax_element(shares.cbegin(), shares.cend());
            QVERIFY2(*least >= 0 && *most - *least <= 1, qPrintable(QString("%1 at %2%: %3 to %4").arg(width).arg(scale).arg(*least).arg(*most)));
            if (given() != 1)
                QCOMPARE(right, sections()->width());  // nothing is left over
        }
    }
}

void TestStatusBar::theEncodingLosesItsExplanation()
{
    Document *document = m_window->documentTabs()->current();
    setWidth(320);
    for (const auto &[name, brief] : {std::pair("OEM 860 : Portuguese", "OEM 860"), std::pair("Big5 (Traditional)", "Big5"),
                                      std::pair("OEM-US : CP437", "OEM-US"), std::pair("UTF-16 LE BOM", "UTF-16 LE BOM")}) {
        document->setEncoding(name);
        type("a longer text in this line of the file, so that there is too little room\n");
        area()->repaint();
        QCOMPARE(shown(Sections::Encoding), QString(brief));
        QCOMPARE(sections()->label(Sections::Encoding)->toolTip(), QString(qstrcmp(name, brief) == 0 ? "" : name));
        setWidth(1200);
        QCOMPARE(shown(Sections::Encoding), QString(name));
        setWidth(320);
    }
}

void TestStatusBar::aChangeOfLanguageIsMeasuredAgain()
{
    setWidth(640);
    QCOMPARE(given(), 0);
    LongWords longWords;
    QVERIFY(QCoreApplication::installTranslator(&longWords));
    QCoreApplication::processEvents();
    QCOMPARE(sections()->fullText(Sections::LineEnding), QString("Unixzeilenende (LF)"));
    QVERIFY(given() > 0);
    QVERIFY(isEveryTextInItsPlace());
    QCoreApplication::removeTranslator(&longWords);
    QCoreApplication::processEvents();
    QCOMPARE(sections()->fullText(Sections::LineEnding), QString("Unix (LF)"));
    QCOMPARE(given(), 0);  // all is whole again
}

void TestStatusBar::theSectionsNeverOverlap_data()
{
    QTest::addColumn<int>("scale");
    QTest::addColumn<QString>("kind");
    for (const int scale : {100, 150, 200}) {
        for (const char *kind : {"new file", "long texts", "long words"})
            QTest::addRow("%s at %d%%", kind, scale) << scale << QString::fromLatin1(kind);
    }
}

void TestStatusBar::theSectionsNeverOverlap()
{
    QFETCH(int, scale);
    QFETCH(QString, kind);
    setProgramScale(scale);
    LongWords longWords;
    if (kind == "long words") {
        QVERIFY(QCoreApplication::installTranslator(&longWords));
        m_window->fileCommands()->newFile();
    } else if (kind == "long texts") {  // the numbers of a file of 1 GB
        sections()->setText(Sections::Language, "Nullsoft Scriptable Install System script file");
        sections()->setText(Sections::Size, "length: 1,073,741,824    lines: 1,073,741,825", "1,073,741,824 / 1,073,741,825");
        sections()->setText(Sections::Position, "Ln: 20,000,000    Col: 1,000    Sel: 1,073,741,824 | 20,000,000",
                            "20,000,000 : 1,000 : 1,073,741,824 | 20,000,000");
        sections()->setText(Sections::LineEnding, "Macintosh (CR)", "CR");
        sections()->setText(Sections::Encoding, "OEM 860 : Portuguese");
    }
    const int widest = kind == "new file" ? 1000 : 1700;
    QHash<int, int> goingDown;
    int before = 0;
    for (int width = widest; width >= 320; width -= 9) {
        setWidth(width);
        QVERIFY(isEveryTextInItsPlace());
        QVERIFY(given() >= before);
        before = given();
        goingDown.insert(width, before);
    }
    setWidth(320);
    QVERIFY(isEveryTextInItsPlace());
    for (int width = widest; width >= 320; width -= 9) {  // back to a width from the smallest
        setWidth(320);
        setWidth(width);
        QCOMPARE(given(), goingDown.value(width));
    }
    QCoreApplication::removeTranslator(&longWords);
}

void TestStatusBar::roomIsGivenUpInOrder()
{
    type(QByteArray(1500, 'x').constData());
    area()->repaint();
    sections()->setText(Sections::Encoding, "A rather long name : with a long explanation", "A rather long name");
    QList<int> steps;
    for (int width = 1000; width >= 320; --width) {
        setWidth(width);
        if (steps.isEmpty() || steps.last() != given())
            steps.append(given());
    }
    QCOMPARE(steps, QList<int>({0, 1, 2, 3, 4, 5, 6, 7}));
    const QString column = QLocale::system().toString(1501);
    QCOMPARE(shown(Sections::Position), QString("1 : %1 : %1").arg(column));
    QCOMPARE(shown(Sections::LineEnding), QString("LF"));
    QCOMPARE(shown(Sections::Size), QString());
}

void TestStatusBar::theShortFormsOfThePosition()
{
    type("abc\nab\nabc");
    sections()->setText(Sections::Encoding, "OEM 860 : Portuguese");
    setWidth(340);
    const auto position = [this] {
        area()->repaint();
        return shown(Sections::Position);
    };
    QCOMPARE(position(), QString("3 : 4 : 11"));
    area()->send(SCI_SETSEL, 0, 5);
    QCOMPARE(position(), QString("2 : 2 : 5 | 2"));
    area()->send(SCI_SETRECTANGULARSELECTIONANCHOR, 0);
    area()->send(SCI_SETRECTANGULARSELECTIONCARET, 10);
    area()->send(SCI_CHARLEFTRECTEXTEND);  // the keys report a changed selection, the calls above don't
    QVERIFY(position().endsWith(" : 3x2 = 6"));
    area()->send(SCI_CHARRIGHTRECTEXTEND);
    QVERIFY(position().endsWith(" : 3x3 -> 8"));
    area()->send(SCI_SETMULTIPLESELECTION, 1);
    area()->send(SCI_CLEARALL);
    type("one two three");
    area()->send(SCI_SETSELECTION, 0, 3);
    area()->send(SCI_ADDSELECTION, 4, 7);
    QVERIFY(position().endsWith(" : 2 : 6 | 2"));
    area()->send(SCI_CLEARALL);
    type(QByteArray(400, 'x').constData());
    area()->send(SCI_SETSELECTION, 0, 1);
    for (int index = 1; index < 100; ++index)
        area()->send(SCI_ADDSELECTION, static_cast<Scintilla::uptr_t>(index * 3), index * 3 + 1);
    QVERIFY2(position().endsWith(" : 100 : 100 | ..."), qPrintable(position()));
}

void TestStatusBar::theLanguageIsCutOffWithDots()
{
    bool isCutOff = false;
    for (int width = 800; width >= 320; --width) {
        setWidth(width);
        const QString text = shown(Sections::Language);
        if (text.isEmpty())
            break;
        if (text == "Normal text file")
            continue;
        isCutOff = true;
        QVERIFY(text.endsWith("..."));
        QVERIFY(text.size() >= 9 && QString("Normal text file").startsWith(text.chopped(3)));
    }
    QVERIFY(isCutOff);
    QCOMPARE(shown(Sections::Language), QString());
}

void TestStatusBar::nothingJumpsWhileTyping()
{
    type("one two three\nfour");
    for (const int width : {1200, 640, 560, 400}) {
        setWidth(width);
        area()->send(SCI_GOTOPOS, 12);
        area()->repaint();
        const QList<QRect> before = places();
        const int givenBefore = given();
        for (int position = 12; position > 0; --position) {  // to shorter texts
            area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(position));
            area()->repaint();
            QCOMPARE(places(), before);
        }
        area()->send(SCI_GOTOPOS, 12);
        area()->repaint();
        QCOMPARE(places(), before);
        QCOMPARE(given(), givenBefore);
        QVERIFY(isEveryTextInItsPlace());
    }
}

void TestStatusBar::aShortenedPositionStaysShort()
{
    type("one two three");
    area()->repaint();
    sections()->setText(Sections::Encoding, "OEM 860 : Portuguese");
    int width = 1000;
    setWidth(width);
    for (; width > 320 && shown(Sections::Position) == sections()->fullText(Sections::Position); --width)
        setWidth(width - 1);
    setWidth(width + 1);  // it only just fits
    QCOMPARE(shown(Sections::Position), QString("Ln: 1    Col: 14    Pos: 14"));
    area()->send(SCI_SETSEL, 0, 13);
    area()->repaint();
    QCOMPARE(shown(Sections::Position), QString("1 : 14 : 13 | 1"));
    QVERIFY(isEveryTextInItsPlace());
    area()->send(SCI_SETSEL, 13, 13);
    area()->repaint();
    QCOMPARE(shown(Sections::Position), QString("1 : 14 : 14"));
    Document *first = m_window->documentTabs()->current();
    m_window->fileCommands()->newFile();
    m_window->documentTabs()->setCurrent(first);  // another tab and back
    area()->repaint();
    QCOMPARE(shown(Sections::Position), QString("Ln: 1    Col: 14    Pos: 14"));
}

void TestStatusBar::onlyAShortenedSectionHasATooltip()
{
    const auto tip = [this](Sections::Section section) { return sections()->label(section)->toolTip(); };
    setWidth(1200);
    for (int section = 0; section < Sections::TypingMode; ++section)  // the edit mode always has its own
        QCOMPARE(tip(static_cast<Sections::Section>(section)), QString());
    type("\n");
    area()->repaint();
    sections()->setText(Sections::Encoding, "OEM 860 : Portuguese");
    setWidth(330);
    QCOMPARE(tip(Sections::Language), QString("Normal text file"));
    QCOMPARE(tip(Sections::Position), QString("Ln: 2    Col: 1    Pos: 2"));
    QCOMPARE(tip(Sections::LineEnding), QString("Unix (LF)"));
    QCOMPARE(tip(Sections::Encoding), QString());
    type("abc");
    area()->repaint();
    QCOMPARE(tip(Sections::Size), QString("length: 4    lines: 2"));
    QCOMPARE(tip(Sections::Position), QString("Ln: 2    Col: 4    Pos: 5"));
    setWidth(1200);
    QCOMPARE(tip(Sections::Position), QString());
}

void TestStatusBar::aLineStandsBetweenTheSections()
{
    type(QByteArray(1500, 'x').constData());
    const QColor colour = coloursOf(sections()).colour(ColourRole::WindowSeparator);
    for (const int scale : {100, 150, 200}) {
        setProgramScale(scale);
        for (const int width : {1200, 560, 480, 340, 320}) {
            setWidth(width);
            area()->repaint();
            QList<const QLabel *> labels;
            for (const auto section : {Sections::Language, Sections::Size, Sections::Position, Sections::LineEnding, Sections::Encoding, Sections::TypingMode}) {
                if (!shown(section).isEmpty())
                    labels.append(sections()->label(section));
            }
            const QList<QRectF> lines = sections()->lines();
            QCOMPARE(lines.size(), labels.size() - 1);
            const QImage picture = sections()->grab().toImage();
            const int middle = picture.height() / 2;
            for (qsizetype index = 0; index < lines.size(); ++index) {
                const QRectF &line = lines[index];
                QCOMPARE(line.width(), 1.0);
                QCOMPARE(line.left(), std::floor(line.left()));
                const int x = static_cast<int>(line.left());
                // Nearer to the text after it than to the one before, and touching neither.
                const int before = labels[index]->x() + labels[index]->fontMetrics().horizontalAdvance(labels[index]->text());
                const int after = labels[index + 1]->x();
                QVERIFY(x - before >= 4);
                QCOMPARE(after - x - 1, scaledSize(4));
                // Whole in one column of pixels, with nothing of it in the next ones.
                QCOMPARE(picture.pixelColor(x, middle), colour);
                QVERIFY(picture.pixelColor(x - 1, middle) != colour && picture.pixelColor(x + 1, middle) != colour);
                QCOMPARE(picture.pixelColor(x - 1, middle), picture.pixelColor(x + 1, middle));
            }
        }
    }
}

void TestStatusBar::aRightClickOpensTheSixTickBoxes()
{
    StatusBarMenu *menu = openBoxes(m_window->statusBar());
    QStringList texts;
    for (const QAction *action : menu->actions()) {
        texts << action->text();
        QVERIFY(action->isChecked());
    }
    QCOMPARE(texts, QStringList({"Text type", "Length", "Position", "Line endings", "Encoding", "Edit mode"}));
    for (int index = 0; index < Sections::sectionCount; ++index) {
        click(menu, index);
        QVERIFY(menu->isVisible());  // it stays open
        QVERIFY(!isOn(index));
        QVERIFY(!menu->actions()[index]->isChecked());
    }
    menu->setActiveAction(menu->actions()[2]);
    QTest::keyClick(menu, Qt::Key_Space);
    QVERIFY(menu->isVisible() && isOn(2));
    QTest::keyClick(menu, Qt::Key_Return);
    QVERIFY(menu->isVisible() && !isOn(2));
    QTest::keyClick(menu, Qt::Key_Escape);
    QVERIFY(!menu->isVisible());
    openBoxes(sections());
    QVERIFY(menu->isVisible());
    QTest::mouseClick(menu, Qt::LeftButton, {}, QPoint(-50, -50));  // elsewhere
    QVERIFY(!menu->isVisible());
}

void TestStatusBar::withAllSixOffTheBarStays()
{
    for (const int scale : {200, 150, 125, 100}) {
        setProgramScale(scale);
        QCoreApplication::processEvents();
        QCOMPARE(sections()->sizeHint().height(), sections()->label(Sections::Position)->sizeHint().height());
#ifdef Q_OS_WIN  // its corner to resize the window is higher than its text
        QTRY_COMPARE(m_window->statusBar()->height(), m_window->statusBar()->sizeHint().height());
#else
        QTRY_COMPARE(sections()->height(), sections()->sizeHint().height());
#endif
    }
    area()->setFocus();
    const int height = m_window->statusBar()->height();
    [[maybe_unused]] const int before = sections()->height();
    StatusBarMenu *menu = openBoxes(m_window->statusBar());
    for (int index = 0; index < Sections::sectionCount; ++index)
        click(menu, index);
    menu->close();
    QCoreApplication::processEvents();
    for (const int width : {1200, 320}) {
        setWidth(width);
        type("abc");
        area()->repaint();
        for (int index = 0; index < Sections::sectionCount; ++index)
            QVERIFY(!sections()->label(static_cast<Sections::Section>(index))->isVisible());
        QVERIFY(sections()->lines().isEmpty());
        QCOMPARE(m_window->statusBar()->height(), height);
#ifndef Q_OS_WIN  // only the bar itself keeps its height there
        QCOMPARE(sections()->height(), before);
#endif
    }
    // A message shows all the same.
    m_window->statusBar()->showMessage("a result", 5000);
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("a result"));
    QVERIFY(!sections()->isVisible());
    QCOMPARE(m_window->statusBar()->height(), height);
    menu = openBoxes(m_window->statusBar());  // also above a message
    click(menu, 5);
    menu->close();
    m_window->statusBar()->clearMessage();
    QCOMPARE(shown(Sections::TypingMode), QString("INS"));
}

void TestStatusBar::findNextShowsItsResultWithEveryBoxOff()
{
    for (int index = 0; index < Sections::sectionCount; ++index)
        sections()->setSwitchedOn(static_cast<Sections::Section>(index), false);
    type("cat");
    area()->send(SCI_SETSEL, 0, 3);
    m_window->actionFor(Command::Find)->trigger();
    m_window->finder()->window()->reject();
    m_window->actionFor(Command::FindNext)->trigger();
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Find: Reached document end, first occurrence from the top found."));
}

void TestStatusBar::theTextsFitWithEveryCombinationOfBoxes()
{
    type(QByteArray(1500, 'x').constData());
    sections()->setText(Sections::Encoding, "OEM 860 : Portuguese", "OEM 860");
    constexpr int combinations = 1 << Sections::sectionCount;
    for (int combination = 0; combination < combinations; ++combination) {
        int boxes = 0;
        for (int index = 0; index < Sections::sectionCount; ++index) {
            const bool isShown = (combination >> index & 1) != 0;
            sections()->setSwitchedOn(static_cast<Sections::Section>(index), isShown);
            boxes += isShown ? 1 : 0;
        }
        for (int width = 1000; width >= 320; width -= 40) {
            setWidth(width);
            int right = -1;
            int visible = 0;
            for (int index = 0; index < Sections::sectionCount; ++index) {
                const QLabel *label = sections()->label(static_cast<Sections::Section>(index));
                if (!label->isVisible())
                    continue;
                ++visible;
                QVERIFY((combination >> index & 1) != 0);  // never comes back by itself
                QCOMPARE(label->x(), right < 0 ? 0 : right + 7);
                QVERIFY(label->fontMetrics().horizontalAdvance(label->text()) <= label->width());
                right = label->geometry().right();
            }
            if (width == 1000)
                QCOMPARE(visible, boxes);
            if (visible > 0 && visible == boxes && width == 1000)
                QCOMPARE(right + 1, sections()->width());  // the room is divided again
            QCOMPARE(sections()->lines().size(), std::max(0, visible - 1));
        }
    }
}

void TestStatusBar::theBoxesAreKeptForTheNextStart()
{
    const QString file = m_folder->filePath("settings.conf");
    {
        QSettings settings(file, QSettings::IniFormat);
        MainWindow window(&settings);
        window.show();
        openBoxes(window.statusBar());
        auto *menu = window.findChild<StatusBarMenu *>();
        click(menu, 1);
        click(menu, 4);
        menu->close();
    }
    QSettings settings(file, QSettings::IniFormat);
    MainWindow window(&settings);
    const auto *kept = window.findChild<StatusBarSections *>();
    for (int index = 0; index < Sections::sectionCount; ++index)
        QCOMPARE(kept->isSwitchedOn(static_cast<Sections::Section>(index)), index != static_cast<int>(Sections::Size) && index != static_cast<int>(Sections::Encoding));
    settings.clear();  // as a factory reset does
    MainWindow fresh(&settings);
    for (int index = 0; index < Sections::sectionCount; ++index)
        QVERIFY(fresh.findChild<StatusBarSections *>()->isSwitchedOn(static_cast<Sections::Section>(index)));
}

void TestStatusBar::aClickOpensTheMenuOfTheMenuBar()
{
    setWidth(1000);
    const std::pair<Sections::Section, QMenu *> menus[] = {{Sections::Language, m_window->languageMenuItems()->menu()},
                                                           {Sections::LineEnding, m_window->lineEndingMenuItems()->menu()},
                                                           {Sections::Encoding, m_window->encodingMenuItems()->menu()}};
    for (const auto &[section, menu] : menus) {
        QVERIFY(menu != nullptr);
        clickOn(section);
        QVERIFY(menu->isVisible());
        QCOMPARE(QApplication::activePopupWidget(), menu);
        // The second half of a double click changes nothing.
        const QPoint mouse = sections()->mapToGlobal(sections()->label(section)->geometry().center());
        QTest::mousePress(menu, Qt::LeftButton, {}, menu->mapFromGlobal(mouse));
        QTest::mouseRelease(menu, Qt::LeftButton, {}, menu->mapFromGlobal(mouse));
        QVERIFY(menu->isVisible());
        QTest::keyClick(menu, Qt::Key_Escape);
        QVERIFY(!menu->isVisible());
    }
    QCOMPARE(m_window->lineEndingMenuItems()->menu()->actions().size(), 3);
    QVERIFY(!m_window->lineEndingMenuItems()->convertAction(SC_EOL_LF)->isEnabled());  // the mark of the present one
    clickOn(Sections::LineEnding);
    m_window->lineEndingMenuItems()->convertAction(SC_EOL_CRLF)->trigger();
    QCOMPARE(fields()[3], QString("Windows (CR LF)"));
    m_window->lineEndingMenuItems()->menu()->close();
    for (const auto section : {Sections::Size, Sections::Position}) {
        clickOn(section);
        QVERIFY(QApplication::activePopupWidget() == nullptr);
    }
}

void TestStatusBar::aClickOnTheEditModeChangesIt()
{
    area()->setFocus();
    const QLabel *mode = sections()->label(Sections::TypingMode);
    QCOMPARE(mode->toolTip(), QString("Insert: typing moves the text behind it. Click or press Insert to change."));
    clickOn(Sections::TypingMode);
    QCOMPARE(shown(Sections::TypingMode), QString("OVR"));
    QCOMPARE(mode->toolTip(), QString("Overtype: typing replaces the text behind it. Click or press Insert to change."));
    QVERIFY(area()->hasFocus());
    type("ab");
    area()->send(SCI_GOTOPOS, 0);
    QTest::keyClicks(area(), "X");
    QCOMPARE(area()->send(SCI_GETLENGTH), 2);  // typed over the "a"
    clickOn(Sections::TypingMode);
    QCOMPARE(shown(Sections::TypingMode), QString("INS"));
    // A double click counts as one.
    const QPoint place = mode->geometry().center();
    QTest::mouseClick(sections(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(sections(), Qt::LeftButton, {}, place);
    QTest::mouseRelease(sections(), Qt::LeftButton, {}, place);
    QCOMPARE(shown(Sections::TypingMode), QString("OVR"));
    // A right click changes nothing.
    QTest::mouseClick(sections(), Qt::RightButton, {}, place);
    QCOMPARE(shown(Sections::TypingMode), QString("OVR"));
}

QTEST_MAIN(TestStatusBar)
#include "test_status_bar.moc"
