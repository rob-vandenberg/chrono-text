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

#include "sessions/session_file.h"

#include "sessions/code_pages.h"

#include <QFileInfo>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <algorithm>

// --- Version ------------------------------------------------------------
// session_file.cpp 0.3.126

// --- Version history ----------------------------------------------------
// v0.3.126: sessionExtensionOf and isSessionPath, for a start that has no window yet
// v0.2.90: Initial release

namespace chrono_text {

namespace {

// The names of the format.
const QString rootElement = QStringLiteral("NotepadPlus");
const QString sessionElement = QStringLiteral("Session");
const std::array<QString, 2> viewElements{QStringLiteral("mainView"), QStringLiteral("subView")};

QString yesOrNo(bool isYes)
{
    return isYes ? QStringLiteral("yes") : QStringLiteral("no");
}

void writeTab(QXmlStreamWriter &xml, const SessionTab &tab)
{
    const auto write = [&xml](const char *name, const QString &value) { xml.writeAttribute(QLatin1String(name), value); };
    const TextPlace::View view = tab.place.view.value_or(TextPlace::View{});
    xml.writeStartElement(QStringLiteral("File"));
    write("firstVisibleLine", QString::number(view.firstLine));
    write("xOffset", QString::number(view.xOffset));
    write("scrollWidth", QString::number(tab.scrollWidth));
    write("startPos", QString::number(tab.place.anchor));
    write("endPos", QString::number(tab.place.caret));
    write("selMode", QStringLiteral("0"));
    write("offset", QStringLiteral("0"));
    write("wrapCount", QStringLiteral("1"));
    write("lang", tab.language);
    write("encoding", QString::number(code_pages::numberOf(tab.encoding)));
    write("userReadOnly", yesOrNo(tab.isReadOnly));
    write("filename", tab.path);
    write("backupFilePath", QString());
    write("originalFileLastModifTimestamp", QStringLiteral("0"));
    write("originalFileLastModifTimestampHigh", QStringLiteral("0"));
    write("tabColourId", QString::number(tab.tabColor - 1));
    write("RTL", yesOrNo(false));
    if (tab.wrapsLines.has_value())
        write("wordWrap", yesOrNo(*tab.wrapsLines));
    write("tabPinned", yesOrNo(tab.isPinned));
    const auto writeLines = [&xml](const char *name, const auto &lines) {
        for (const auto line : lines) {
            xml.writeEmptyElement(QLatin1String(name));
            xml.writeAttribute(QStringLiteral("line"), QString::number(line));
        }
    };
    writeLines("Mark", tab.bookmarks);
    writeLines("Fold", tab.place.foldedLines);
    xml.writeEndElement();
}

void writeRoots(QXmlStreamWriter &xml, const SessionFile &session)
{
    xml.writeStartElement(QStringLiteral("FileBrowser"));
    xml.writeAttribute(QStringLiteral("latestSelectedItem"), session.selected);
    for (const SessionFile::Root &root : *session.roots) {
        xml.writeStartElement(QStringLiteral("root"));
        xml.writeAttribute(QStringLiteral("foldername"), root.path);
        for (const QString &folder : root.unfolded) {
            // From the root on.
            xml.writeEmptyElement(QStringLiteral("expanded"));
            xml.writeAttribute(QStringLiteral("path"), folder.mid(root.path == QLatin1String("/") ? 0 : root.path.size()));
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
}

// A number of the file; a wrong or a negative one is 0.
qint64 numberIn(const QXmlStreamAttributes &values, const char *name)
{
    return std::max<qint64>(0, values.value(QLatin1String(name)).toLongLong());
}

SessionTab readTab(QXmlStreamReader &xml)
{
    const QXmlStreamAttributes values = xml.attributes();
    const auto isYes = [&values](const char *name) { return values.value(QLatin1String(name)) == QLatin1String("yes"); };
    SessionTab tab;
    tab.path = values.value(QStringLiteral("filename")).toString();
    tab.place.anchor = numberIn(values, "startPos");
    tab.place.caret = numberIn(values, "endPos");
    constexpr qint64 widest = 1000000;  // pixels
    tab.place.view = TextPlace::View{numberIn(values, "firstVisibleLine"), static_cast<int>(std::min(numberIn(values, "xOffset"), widest))};
    tab.language = values.value(QStringLiteral("lang")).toString();
    tab.encoding = code_pages::encodingOf(values.value(QStringLiteral("encoding")).toInt());
    tab.isReadOnly = isYes("userReadOnly");
    tab.isPinned = isYes("tabPinned");
    bool isNumber = false;
    const int color = values.value(QStringLiteral("tabColourId")).toInt(&isNumber) + 1;
    constexpr int colors = 5;
    tab.tabColor = isNumber && color >= 0 && color <= colors ? color : 0;
    if (values.hasAttribute(QStringLiteral("wordWrap")))
        tab.wrapsLines = isYes("wordWrap");
    while (xml.readNextStartElement()) {
        bool isLine = false;
        const qint64 line = xml.attributes().value(QStringLiteral("line")).toLongLong(&isLine);
        if (isLine && line >= 0) {
            if (xml.name() == QLatin1String("Mark"))
                tab.bookmarks.push_back(static_cast<bookmarks::Line>(line));
            else if (xml.name() == QLatin1String("Fold"))
                tab.place.foldedLines.push_back(static_cast<std::ptrdiff_t>(line));
        }
        xml.skipCurrentElement();
    }
    return tab;
}

SessionFile::Area readArea(QXmlStreamReader &xml)
{
    SessionFile::Area area;
    area.current = xml.attributes().value(QStringLiteral("activeIndex")).toInt();
    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("File"))
            area.tabs.push_back(readTab(xml));
        else
            xml.skipCurrentElement();
    }
    return area;
}

std::vector<SessionFile::Root> readRoots(QXmlStreamReader &xml)
{
    std::vector<SessionFile::Root> roots;
    while (xml.readNextStartElement()) {
        if (xml.name() != QLatin1String("root")) {
            xml.skipCurrentElement();
            continue;
        }
        SessionFile::Root root;
        root.path = xml.attributes().value(QStringLiteral("foldername")).toString();
        while (xml.readNextStartElement()) {
            if (const QString folder = xml.attributes().value(QStringLiteral("path")).toString(); xml.name() == QLatin1String("expanded") && !folder.isEmpty())
                root.unfolded << (root.path == QLatin1String("/") ? QString() : root.path) + folder;
            xml.skipCurrentElement();
        }
        if (!root.path.isEmpty())
            roots.push_back(root);
    }
    return roots;
}

} // namespace

QByteArray sessionBytes(const SessionFile &session)
{
    QByteArray bytes;
    QXmlStreamWriter xml(&bytes);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(rootElement);
    xml.writeStartElement(sessionElement);
    xml.writeAttribute(QStringLiteral("activeView"), QString::number(session.areaInUse));
    for (std::size_t area = 0; area < viewElements.size(); ++area) {
        xml.writeStartElement(viewElements[area]);
        xml.writeAttribute(QStringLiteral("activeIndex"), QString::number(session.areas[area].current));
        for (const SessionTab &tab : session.areas[area].tabs)
            writeTab(xml, tab);
        xml.writeEndElement();
    }
    if (session.roots.has_value())
        writeRoots(xml, session);
    xml.writeEndDocument();
    return bytes;
}

std::optional<SessionFile> readSession(const QByteArray &bytes)
{
    QXmlStreamReader xml(bytes);
    if (!xml.readNextStartElement() || xml.name() != rootElement)
        return std::nullopt;
    std::optional<SessionFile> session;
    while (xml.readNextStartElement()) {
        if (xml.name() != sessionElement || session.has_value()) {
            xml.skipCurrentElement();
            continue;
        }
        session.emplace();
        session->areaInUse = xml.attributes().value(QStringLiteral("activeView")).toInt() == 1 ? 1 : 0;
        while (xml.readNextStartElement()) {
            if (xml.name() == viewElements[0]) {
                session->areas[0] = readArea(xml);
            } else if (xml.name() == viewElements[1]) {
                session->areas[1] = readArea(xml);
            } else if (xml.name() == QLatin1String("FileBrowser")) {
                session->selected = xml.attributes().value(QStringLiteral("latestSelectedItem")).toString();
                session->roots = readRoots(xml);
            } else {
                xml.skipCurrentElement();
            }
        }
    }
    return xml.hasError() ? std::nullopt : session;
}

QString sessionExtensionOf(const QString &written)
{
    QString extension = written.trimmed();
    while (extension.startsWith(QLatin1Char('*')) || extension.startsWith(QLatin1Char('.')))
        extension.remove(0, 1);
    return extension;
}

bool isSessionPath(const QString &path, const QString &written)
{
    const QString wanted = sessionExtensionOf(written);
    return !wanted.isEmpty() && path.endsWith(QLatin1Char('.') + wanted, Qt::CaseInsensitive) && QFileInfo(path).isFile();
}

} // namespace chrono_text
