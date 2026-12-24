#include "license_file.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

// --- Version ------------------------------------------------------------
// license_file.cpp 1.3.175

// --- Version history ----------------------------------------------------
// v1.3.175: On Windows the licence stands beside the program
// v0.0.8: Copied from Chrono IP Scanner 1.5.160, for Linux only

QString licenseFilePath()
{
    // From its source: the program is built in build/ inside the project, whose own LICENSE is a few folders up.
    QDir folder(QCoreApplication::applicationDirPath());
    for (int level = 0; level < 3 && folder.cdUp(); ++level) {
        if (QFileInfo(folder.filePath(QStringLiteral("LICENSE"))).isFile()
            && QFileInfo(folder.filePath(QStringLiteral("CMakeLists.txt"))).isFile())
            return folder.filePath(QStringLiteral("LICENSE"));
    }
#ifdef Q_OS_WIN
    // The setup puts it beside the program (packaging/chrono-text.iss).
    const QString besideProgram = QCoreApplication::applicationDirPath() + QStringLiteral("/LICENSE");
    if (QFileInfo(besideProgram).isFile())
        return besideProgram;
#endif
    // The package's documentation folder (packaging/nfpm.yaml).
    const QString documentation = QStringLiteral("/usr/share/doc/chrono-text/LICENSE");
    return QFileInfo(documentation).isFile() ? documentation : QString();
}
