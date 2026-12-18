#include "main_window.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "single_instance.h"
#include "chrono/look/window_place.h"

#include <QCoreApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QWidget>
#include <QtTest>

// --- Version ------------------------------------------------------------
// test_window_place.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.1.54: A window that opens ten times stays where it was
// v0.0.12: A second start hands over its files
// v0.0.7: Initial release: the main window's size and place, maximized, its smallest size, and one copy per person

class TestWindowPlace : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void theWindowOpensAtItsKeptSizeAndPlace();
    void theWindowStaysWhereItWasTenTimes();
    void theKeptSizeIsAtOneHundredPercent();
    void aMaximizedWindowKeepsItsNormalSize();
    void theMainWindowIsAtLeast320By180();
    void aSecondStartAsksTheFirstToComeToTheFront();
    void aSecondStartHandsOverItsFiles();

private:
    QTemporaryDir m_folder;
};

void TestWindowPlace::initTestCase()
{
    QVERIFY(m_folder.isValid());
    chrono_text::setProgramScale(100);
}

void TestWindowPlace::theWindowOpensAtItsKeptSizeAndPlace()
{
    QSettings settings(m_folder.filePath(QStringLiteral("place.conf")), QSettings::IniFormat);
    {
        QWidget window;
        new chrono_text::WindowPlace(&window, settings, QStringLiteral("main-window/place"), QSize(700, 500));
        window.show();
        QCoreApplication::processEvents();
        // The first size holds the title bar and the frame.
        QCOMPARE(window.size(), QSize(700, 500) - chrono_text::frameAround(&window));
        window.resize(600, 400);
        window.move(100, 80);
        window.hide();
    }
    QWidget again;
    new chrono_text::WindowPlace(&again, settings, QStringLiteral("main-window/place"), QSize(700, 500));
    again.show();
    QCoreApplication::processEvents();
    QCOMPARE(again.size(), QSize(600, 400));
    QCOMPARE(again.pos(), QPoint(100, 80));
}

void TestWindowPlace::theWindowStaysWhereItWasTenTimes()
{
    QSettings settings(m_folder.filePath(QStringLiteral("ten.conf")), QSettings::IniFormat);
    for (int time = 0; time < 10; ++time) {
        QWidget window;
        new chrono_text::WindowPlace(&window, settings, QStringLiteral("window/place"), QSize(400, 300));
        window.show();
        QCoreApplication::processEvents();
        if (time == 0)
            window.move(100, 80);
        QCoreApplication::processEvents();
        QCOMPARE(window.pos(), QPoint(100, 80));
        window.hide();
    }
}

void TestWindowPlace::theKeptSizeIsAtOneHundredPercent()
{
    QSettings settings(m_folder.filePath(QStringLiteral("scale.conf")), QSettings::IniFormat);
    chrono_text::setProgramScale(200);
    {
        QWidget window;
        new chrono_text::WindowPlace(&window, settings, QStringLiteral("main-window/place"));
        window.show();
        QCoreApplication::processEvents();
        window.resize(700, 500);
        window.hide();
    }
    QCOMPARE(settings.value(QStringLiteral("main-window/place-size")).toSizeF(), QSizeF(350, 250));
    chrono_text::setProgramScale(100);
    QWidget again;
    new chrono_text::WindowPlace(&again, settings, QStringLiteral("main-window/place"));
    again.show();
    QCoreApplication::processEvents();
    QCOMPARE(again.size(), QSize(350, 250));
}

void TestWindowPlace::aMaximizedWindowKeepsItsNormalSize()
{
    QSettings settings(m_folder.filePath(QStringLiteral("maximized.conf")), QSettings::IniFormat);
    QSize frame;
    {
        QWidget window;
        new chrono_text::WindowPlace(&window, settings, QStringLiteral("main-window/place"), QSize(700, 400));
        window.show();
        QCoreApplication::processEvents();
        frame = chrono_text::frameAround(&window);
        window.showMaximized();
        QCoreApplication::processEvents();
        window.hide();
    }
    QCOMPARE(settings.value(QStringLiteral("main-window/place-maximized")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("main-window/place-size")).toSizeF().toSize(),
             QSize(700, 400) - frame);
    QWidget again;
    new chrono_text::WindowPlace(&again, settings, QStringLiteral("main-window/place"), QSize(700, 400));
    again.show();
    QCoreApplication::processEvents();
    QVERIFY(again.isMaximized());
}

void TestWindowPlace::theMainWindowIsAtLeast320By180()
{
    MainWindow window;
    QCOMPARE(window.minimumSize(), QSize(320, 180));
}

void TestWindowPlace::aSecondStartAsksTheFirstToComeToTheFront()
{
    const QString name = QStringLiteral("chrono-text-test-%1").arg(QCoreApplication::applicationPid());
    chrono_text::SingleInstance first(name);
    QVERIFY(first.becomeTheOnlyOne());
    QSignalSpy asked(&first, &chrono_text::SingleInstance::showRequested);
    chrono_text::SingleInstance second(name);
    QVERIFY(!second.becomeTheOnlyOne(QByteArrayLiteral("token")));
    QVERIFY(asked.wait(5000) || asked.count() == 1);
    QCOMPARE(asked.first().first().toByteArray(), QByteArrayLiteral("token"));
}

void TestWindowPlace::aSecondStartHandsOverItsFiles()
{
    const QString name = QStringLiteral("chrono-text-test-files-%1").arg(QCoreApplication::applicationPid());
    chrono_text::SingleInstance first(name);
    QVERIFY(first.becomeTheOnlyOne());
    QSignalSpy opened(&first, &chrono_text::SingleInstance::openRequested);
    QSignalSpy asked(&first, &chrono_text::SingleInstance::showRequested);
    chrono_text::SingleInstance second(name);
    const QStringList files{QStringLiteral("/home/user/a b.txt"), QStringLiteral("/home/user/100% & more.txt")};
    QVERIFY(!second.becomeTheOnlyOne(QByteArrayLiteral("token"), files));
    QVERIFY(asked.wait(5000) || asked.count() == 1);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(opened.first().first().toStringList(), files);
}

QTEST_MAIN(TestWindowPlace)
#include "test_window_place.moc"
