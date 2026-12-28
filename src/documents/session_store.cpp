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


#include "documents/session_store.h"

#include "documents/bookmarks.h"
#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/document_tabs.h"
#include "documents/encoding_detection.h"
#include "documents/languages.h"
#include "user_languages/language_key.h"
#include "documents/large_files.h"
#include "documents/text_place.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

#include <algorithm>

// --- Version ------------------------------------------------------------
// session_store.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.197: A language of the user that is gone is recognized anew
// v0.3.128: A tab with unsaved changes goes to another instance through a copy
// v0.2.92: Large files
// v0.2.90: Restore Previous Session
// v0.2.89: The name the user gave a tab without a file
// v0.2.83: The second area of tabs
// v0.2.82: The color of a tab
// v0.2.80: Word wrap and the folded parts
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.70: Bookmarks and changed lines
// v0.1.55: What comes back at the start, and leaving after the questions
// v0.1.47: Each tab keeps its selection and the part in view
// v0.0.23: Each tab keeps its line ending
// v0.0.16: Each tab keeps its language
// v0.0.14: Each tab keeps its encoding
// v0.0.13: Initial release

namespace chrono_text {

namespace {

const QString listName = QStringLiteral("session.json");
const QString movingName = QStringLiteral("moving");  // the tabs that go to another instance

// The place kept for a tab; a list older than a value has none of it.
TextPlace keptPlace(const QJsonObject &tab)
{
    TextPlace place;
    place.caret = tab.value(QStringLiteral("caret")).toInteger();
    place.anchor = tab.value(QStringLiteral("anchor")).toInteger(place.caret);
    if (tab.contains(QStringLiteral("firstLine")))
        place.view = TextPlace::View{tab.value(QStringLiteral("firstLine")).toInteger(), tab.value(QStringLiteral("xOffset")).toInt()};
    for (const QJsonValue &line : tab.value(QStringLiteral("folded")).toArray())
        place.foldedLines.push_back(static_cast<std::ptrdiff_t>(line.toInteger(-1)));
    return place;
}

// The lines with a bookmark; a list older than the bookmarks has none.
std::vector<bookmarks::Line> keptBookmarks(const QJsonObject &tab)
{
    std::vector<bookmarks::Line> lines;
    for (const QJsonValue &line : tab.value(QStringLiteral("bookmarks")).toArray())
        lines.push_back(static_cast<bookmarks::Line>(line.toInteger(-1)));
    return lines;
}

// Writes a place into the values kept for a tab.
void keepPlace(QJsonObject &tab, const TextPlace &place)
{
    tab.insert(QStringLiteral("caret"), static_cast<qint64>(place.caret));
    tab.insert(QStringLiteral("anchor"), static_cast<qint64>(place.anchor));
    if (place.view.has_value()) {
        tab.insert(QStringLiteral("firstLine"), static_cast<qint64>(place.view->firstLine));
        tab.insert(QStringLiteral("xOffset"), place.view->xOffset);
    }
    QJsonArray folded;
    for (const std::ptrdiff_t line : place.foldedLines)
        folded.append(static_cast<qint64>(line));
    tab.insert(QStringLiteral("folded"), folded);
}

// What is kept of every tab: its file or new number, its look, its place and its bookmarks.
QJsonObject tabValues(const Document *document, const TextPlace &place)
{
    QJsonObject tab;
    tab.insert(QStringLiteral("path"), document->path());
    tab.insert(QStringLiteral("new"), document->newNumber());
    if (!document->givenName().isEmpty())
        tab.insert(QStringLiteral("name"), document->givenName());
    tab.insert(QStringLiteral("pinned"), document->isPinned());
    if (document->tabColor() > 0)
        tab.insert(QStringLiteral("tabColor"), document->tabColor());
    tab.insert(QStringLiteral("readOnly"), document->isReadOnly());
    tab.insert(QStringLiteral("encoding"), document->encoding());
    tab.insert(QStringLiteral("lineEnding"), document->lineEnding());
    tab.insert(QStringLiteral("language"), document->language());
    tab.insert(QStringLiteral("languageChosen"), document->isLanguageChosen());
    keepPlace(tab, place);
    if (document->wrapsLines().has_value())
        tab.insert(QStringLiteral("wordWrap"), *document->wrapsLines());
    QJsonArray marked;
    for (const bookmarks::Line line : bookmarks::lines(document->textArea()))
        marked.append(static_cast<qint64>(line));
    tab.insert(QStringLiteral("bookmarks"), marked);
    return tab;
}

// The copies of texts that the list in a folder doesn't name any more.
void removeOtherTexts(const QDir &folder, const QStringList &kept)
{
    for (const QString &name : folder.entryList({QStringLiteral("*.txt")}, QDir::Files)) {
        if (!kept.contains(name))
            QFile::remove(folder.filePath(name));
    }
}

} // namespace

SessionStore::SessionStore(DocumentTabs *tabs, const QString &folder, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_folder(folder)
    , m_previousFolder(QDir(folder).filePath(QStringLiteral("previous")))
{
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, [this] {
        m_changed = true;
        for (Document *document : m_tabs->documents())
            watch(document);
    });
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this] { m_changed = true; });
    connect(m_tabs, &DocumentTabs::otherChanged, this, [this] { m_changed = true; });
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this] { m_changed = true; });
    connect(&m_timer, &QTimer::timeout, this, &SessionStore::storeIfChanged);
    setInterval(FileSettings().backupSeconds);
}

void SessionStore::setInterval(int seconds)
{
    constexpr int milliseconds = 1000;
    if (!m_timer.isActive() || m_timer.interval() != seconds * milliseconds)
        m_timer.start(seconds * milliseconds);
}

void SessionStore::watch(Document *document)
{
    if (document->property("watched").toBool())
        return;
    document->setProperty("watched", true);
    connect(document, &Document::edited, this, [this, document] {
        m_edited.insert(document);
        m_changed = true;
    });
    connect(document, &Document::modified, this, [this](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::ChangeMarker))
            m_changed = true;  // a bookmark
    });
    connect(document, &QObject::destroyed, this, [this, document] {
        m_edited.erase(document);
        m_unreachable.erase(document);
    });
    connect(document, &Document::reached, this, [this, document] {
        if (const auto kept = m_unreachable.find(document); kept != m_unreachable.end()) {
            new TextPlaceRestorer(document->textArea(), keptPlace(kept->second));
            bookmarks::add(document->textArea(), keptBookmarks(kept->second));
            document->textArea()->viewport()->update();
            m_unreachable.erase(kept);
        }
    });
}

namespace {

bool hasText(const QJsonObject &tab)
{
    return tab.value(QStringLiteral("unsaved")).toBool() && !tab.value(QStringLiteral("backup")).toString().isEmpty();
}

// A new tab without text is nothing to bring back.
bool hasContent(const QJsonObject &list)
{
    const QJsonArray tabs = list.value(QStringLiteral("tabs")).toArray();
    return std::any_of(tabs.begin(), tabs.end(), [](const QJsonValue &each) {
        const QJsonObject tab = each.toObject();
        return !tab.value(QStringLiteral("path")).toString().isEmpty() || hasText(tab);
    });
}

// "notes.txt" becomes "notes (previous).txt".
QString previousName(const QString &path)
{
    const QFileInfo file(path);
    const QString base = file.completeBaseName().isEmpty() ? file.fileName() : file.completeBaseName();
    const QString extension = base == file.fileName() || file.suffix().isEmpty() ? QString() : QLatin1Char('.') + file.suffix();
    return QCoreApplication::translate("Documents", "%1 (previous)").arg(base) + extension;
}

} // namespace

std::optional<QByteArray> SessionStore::keptText(const QString &folder, const QJsonObject &tab)
{
    QByteArray text;
    if (!hasText(tab) || !readWholeFile(QDir(folder).filePath(tab.value(QStringLiteral("backup")).toString()), text))
        return std::nullopt;
    return text;
}

Document *SessionStore::make(const QJsonObject &tab, const std::optional<QByteArray> &keptText, const FileSettings &settings, bool isAtStart)
{
    return makeIn(m_tabs, &m_unreachable, tab, keptText, settings, isAtStart);
}

Document *SessionStore::makeIn(DocumentTabs *tabs, std::map<Document *, QJsonObject> *unreachable, const QJsonObject &tab,
                               const std::optional<QByteArray> &keptText, const FileSettings &settings, bool isAtStart)
{
    const QString path = tab.value(QStringLiteral("path")).toString();
    const bool fromBackup = keptText.has_value();
    QByteArray text = keptText.value_or(QByteArray());
    const bool isTooLarge = !fromBackup && !path.isEmpty() && !large_files::fitsInMemory(QFileInfo(path).size());
    QString encoding = tab.value(QStringLiteral("encoding")).toString(QStringLiteral("UTF-8"));
    const bool isRead = !fromBackup && !path.isEmpty() && !isTooLarge && readWholeFile(path, text);
    if (isRead) {
        // The encoding the tab had, also one the user chose, unless the tab is older than the encodings.
        const DecodedFile decoded = tab.contains(QStringLiteral("encoding")) ? decodeFileAs(text, encoding) : decodeFile(text);
        text = decoded.text;
        encoding = decoded.encoding;
    }  // a file that is gone shows empty, and asks "Keep non existing file"
    Document *document = tabs->createDocument(text.size() >= large_files::forLargeText);
    if (path.isEmpty())
        document->setNewNumber(qMax(1, tab.value(QStringLiteral("new")).toInt()));
    else
        document->setPath(path);
    if (path.isEmpty())
        document->setGivenName(tab.value(QStringLiteral("name")).toString());
    document->setNamedByFirstLine(tab.value(QStringLiteral("namedByFirstLine")).toBool());
    document->setTextFromFile(text);
    document->setEncoding(encoding);
    // The line ending the tab had, also one converted to; a tab older than the conversion keeps the one recognised.
    const int lineEnding = tab.value(QStringLiteral("lineEnding")).toInt(-1);
    if (lineEnding == SC_EOL_CRLF || lineEnding == SC_EOL_CR || lineEnding == SC_EOL_LF)
        document->setLineEnding(lineEnding);
    // The language the tab had, also one the user chose; a tab older than the languages gets it recognised, and one whose language of the user is gone.
    const QString language = tab.value(QStringLiteral("language")).toString();
    if (tab.contains(QStringLiteral("language")) && (!user_language_key::isOne(language) || languages::exists(language)))
        document->setLanguage(language, tab.value(QStringLiteral("languageChosen")).toBool());
    else if (!path.isEmpty())
        document->setLanguage(languages::recognise(path, document->bytes()));
    if (const QString backup = tab.value(QStringLiteral("backup")).toString(); isAtStart && !backup.isEmpty())
        document->setBackupName(backup);
    // A new tab that goes to another instance unchanged has a copy too, and stays unchanged.
    if (fromBackup && tab.value(QStringLiteral("unsaved")).toBool(true)) {
        document->markUnsaved();
        document->setKnownDiskState(tab.value(QStringLiteral("missing")).toBool(),
                                    QDateTime::fromString(tab.value(QStringLiteral("modified")).toString(), Qt::ISODateWithMs),
                                    tab.value(QStringLiteral("size")).toInteger(-1));
    } else if (!path.isEmpty()) {
        if (QFileInfo::exists(path))
            document->rememberDiskState();
        else
            document->setKnownDiskState(false, {}, -1);  // so the tab asks whether to keep it
    }
    document->setPinned(tab.value(QStringLiteral("pinned")).toBool());
    document->setTabColor(tab.value(QStringLiteral("tabColor")).toInt());
    document->setReadOnly(tab.value(QStringLiteral("readOnly")).toBool());
    if (tab.contains(QStringLiteral("wordWrap")))
        document->setWrapsLines(tab.value(QStringLiteral("wordWrap")).toBool());
    large_files::limit(document, path.isEmpty() ? text.size() : std::max(text.size(), isTooLarge ? QFileInfo(path).size() : 0), settings);
    const bool isUnreachable = (settings.showsUnreachable || isTooLarge) && !fromBackup && !path.isEmpty() && !isRead;
    if (isUnreachable) {
        document->setUnreachable(true);
        document->rememberDiskState();
        if (unreachable != nullptr)
            (*unreachable)[document] = tab;
    }
    TextPlace place = keptPlace(tab);
    place.isTextChanged = !fromBackup && !path.isEmpty()
        && (tab.value(QStringLiteral("modified")).toString() != document->knownModified().toString(Qt::ISODateWithMs)
            || tab.value(QStringLiteral("size")).toInteger(-1) != document->knownSize());
    if (!isUnreachable) {
        new TextPlaceRestorer(document->textArea(), place);  // the text area owns it
        bookmarks::add(document->textArea(), keptBookmarks(tab));
    }
    return document;
}

bool SessionStore::restore(const FileSettings &settings)
{
    QByteArray listBytes;
    const bool isRead = readWholeFile(QDir(m_folder).filePath(listName), listBytes);
    const QJsonObject list = QJsonDocument::fromJson(listBytes).object();
    const bool isPrevious = hasContent(list);
    if (isPrevious) {
        copyAsPrevious(listBytes, list);
        m_previous = list;
    } else if (QByteArray bytes; readWholeFile(QDir(m_previousFolder).filePath(listName), bytes)) {
        m_previous = QJsonDocument::fromJson(bytes).object();
    }
    if (!isRead)
        return false;
    const QJsonArray tabs = list.value(QStringLiteral("tabs")).toArray();
    std::map<int, Document *> opened;  // by their place in the list
    for (qsizetype index = 0; index < tabs.size(); ++index) {
        const QJsonObject tab = tabs[index].toObject();
        const std::optional<QByteArray> text = keptText(m_folder, tab);
        if (!settings.reopensFiles && !text.has_value())
            continue;
        Document *document = make(tab, text, settings, true);
        opened[static_cast<int>(index)] = document;
        if (isPrevious)
            m_came[static_cast<int>(index)] = document;
    }
    show(list, opened);
    m_changed = false;
    m_edited.clear();
    return m_tabs->count() > 0;
}

void SessionStore::copyAsPrevious(const QByteArray &listBytes, const QJsonObject &list) const
{
    if (!QDir().mkpath(m_previousFolder))
        return;
    const QDir folder(m_previousFolder);
    QStringList kept;
    for (const QJsonValue &value : list.value(QStringLiteral("tabs")).toArray()) {
        const QJsonObject tab = value.toObject();
        const std::optional<QByteArray> text = keptText(m_folder, tab);
        if (!text.has_value())
            continue;
        const QString name = tab.value(QStringLiteral("backup")).toString();
        if (writeWholeFile(folder.filePath(name), *text) != WriteResult::Written)
            return;  // the one of before stays
        kept << name;
    }
    if (writeWholeFile(folder.filePath(listName), listBytes) == WriteResult::Written)
        removeOtherTexts(folder, kept);
}

Document *SessionStore::documentOf(const QString &path) const
{
    const std::vector<Document *> all = m_tabs->documents();
    const auto found = std::find_if(all.begin(), all.end(), [&path](const Document *each) { return !each->isNew() && each->path() == path; });
    return found == all.end() ? nullptr : *found;
}

bool SessionStore::isHere(int index, const QJsonObject &tab) const
{
    const QString path = tab.value(QStringLiteral("path")).toString();
    if (const auto came = m_came.find(index); came != m_came.end() && !came->second.isNull()) {
        // Saved under another name it isn't that file any more. An unsaved text that came in a tab of its own is here.
        const Document *document = came->second;
        if (path.isEmpty() || document->isNew() || document->path() == path)
            return true;
    }
    return path.isEmpty() ? !hasText(tab) : documentOf(path) != nullptr && !hasText(tab);
}

bool SessionStore::hasPrevious() const
{
    const QJsonArray tabs = m_previous.value(QStringLiteral("tabs")).toArray();
    for (qsizetype index = 0; index < tabs.size(); ++index) {
        if (!isHere(static_cast<int>(index), tabs[index].toObject()))
            return true;
    }
    return false;
}

SessionStore::Restored SessionStore::restorePrevious(const FileSettings &settings)
{
    FileSettings wanted = settings;
    wanted.showsUnreachable = false;  // what is gone is told
    Restored restored;
    const QJsonArray tabs = m_previous.value(QStringLiteral("tabs")).toArray();
    std::map<int, Document *> opened;
    std::set<int> numbers;  // of the new tabs
    for (const Document *document : m_tabs->documents()) {
        if (document->isNew())
            numbers.insert(document->newNumber());
    }
    for (qsizetype place = 0; place < tabs.size(); ++place) {
        const int index = static_cast<int>(place);
        QJsonObject tab = tabs[place].toObject();
        if (isHere(index, tab))
            continue;
        const QString path = tab.value(QStringLiteral("path")).toString();
        const std::optional<QByteArray> text = keptText(m_previousFolder, tab);
        const bool isOpen = !path.isEmpty() && documentOf(path) != nullptr;
        if (!text.has_value()) {
            if (isOpen || path.isEmpty())
                continue;  // its text is gone
            QByteArray bytes;
            if (QFileInfo(path).isDir() || !large_files::fitsInMemory(QFileInfo(path).size()) || !readWholeFile(path, bytes)) {
                restored.missing << path;
                continue;
            }
        }
        if (isOpen) {
            tab.insert(QStringLiteral("name"), previousName(path));
            tab.remove(QStringLiteral("path"));
        }
        Document *document = make(tab, text, wanted, false);
        if (document->isNew()) {
            int number = document->newNumber();
            while (numbers.contains(number))
                ++number;
            document->setNewNumber(number);
            numbers.insert(number);
        } else {
            restored.paths << path;
        }
        opened[index] = document;
        m_came[index] = document;
        if (text.has_value())
            m_edited.insert(document);  // its text has to be written again
    }
    restored.count = static_cast<int>(opened.size());
    show(m_previous, opened);
    m_changed = true;
    return restored;
}

void SessionStore::keepAsPrevious()
{
    const std::vector<Document *> all = m_tabs->documents();
    if (std::any_of(all.begin(), all.end(), [](const Document *each) { return !each->isNew(); }))
        store(m_previousFolder, true);
}

ScintillaEditBase *SessionStore::areaIn(const Document *document, int area) const
{
    ScintillaEditBase *found = m_tabs->textAreaOf(document, area);
    return found == nullptr ? document->textArea() : found;
}

// Gives every document that came back its tab, in one area or in both.
void SessionStore::show(const QJsonObject &list, const std::map<int, Document *> &opened)
{
    struct Second {
        Document *document = nullptr;
        bool isClone = false;
        TextPlace place;
    };
    std::vector<Second> second;
    std::set<const Document *> onlySecond;
    for (const QJsonValue &value : list.value(QStringLiteral("second")).toArray()) {
        const QJsonObject tab = value.toObject();
        const auto found = opened.find(tab.value(QStringLiteral("tab")).toInt(-1));
        if (found == opened.end() || std::any_of(second.begin(), second.end(), [&found](const Second &each) { return each.document == found->second; }))
            continue;
        second.push_back({found->second, tab.value(QStringLiteral("clone")).toBool(), keptPlace(tab)});
        if (!second.back().isClone)
            onlySecond.insert(found->second);
    }
    // The first area is never empty: when none of its tabs came back, all go there.
    const bool isSplit = !second.empty() && onlySecond.size() < opened.size();
    for (const auto &[index, document] : opened) {
        if (!isSplit || onlySecond.count(document) == 0)
            m_tabs->append(document, 0);
    }
    const auto documentOf = [&opened, &list](const QString &key) {
        const auto found = opened.find(list.value(key).toInt());
        return found == opened.end() ? nullptr : found->second;
    };
    Document *current = documentOf(QStringLiteral("current"));
    if (!isSplit) {
        if (current != nullptr)
            m_tabs->setCurrent(current);
        return;
    }
    for (const Second &each : second) {
        if (!each.isClone) {
            m_tabs->append(each.document, 1);
            continue;
        }
        TextPlace place = each.place;
        // The same file as in the first area, changed or not.
        const std::optional<TextPlace> waiting = waitingTextPlace(each.document->textArea());
        place.isTextChanged = waiting.has_value() && waiting->isTextChanged;
        m_tabs->addClone(each.document);
        ScintillaEditBase *area = areaIn(each.document, 1);
        qDeleteAll(area->findChildren<TextPlaceRestorer *>(Qt::FindDirectChildrenOnly));
        new TextPlaceRestorer(area, place);  // the text area owns it
    }
    const int inUse = list.value(QStringLiteral("inUse")).toInt() == 1 ? 1 : 0;
    if (Document *other = documentOf(QStringLiteral("otherCurrent")); other != nullptr)
        m_tabs->setCurrent(other, 1 - inUse);
    if (current != nullptr)
        m_tabs->setCurrent(current, inUse);
}

// `places`: where each document stands in the list.
void SessionStore::keepSecondArea(QJsonObject &list, const std::map<const Document *, int> &places) const
{
    QJsonArray second;
    const DocumentTabs::Lists lists = m_tabs->homeLists();
    const auto isIn = [&lists](int area, const Document *document) {
        const std::vector<Document *> &all = lists.at(static_cast<std::size_t>(area));
        return std::find(all.begin(), all.end(), document) != all.end();
    };
    for (const Document *document : lists[1]) {
        const auto found = places.find(document);
        if (found == places.end())
            continue;
        QJsonObject tab;
        tab.insert(QStringLiteral("tab"), found->second);
        if (m_tabs->isCloned(document)) {
            tab.insert(QStringLiteral("clone"), true);
            keepPlace(tab, textPlace(areaIn(document, 1)));
        }
        second.append(tab);
    }
    list.insert(QStringLiteral("second"), second);
    const Document *current = m_tabs->current();
    const int inUse = isIn(1 - m_tabs->areaInUse(), current) && !isIn(m_tabs->areaInUse(), current) ? 1 - m_tabs->areaInUse() : m_tabs->areaInUse();
    list.insert(QStringLiteral("inUse"), inUse);
    const Document *otherCurrent = m_tabs->currentIn(1 - m_tabs->areaInUse());
    const auto other = isIn(1 - inUse, otherCurrent) ? places.find(otherCurrent) : places.end();
    list.insert(QStringLiteral("otherCurrent"), other == places.end() ? -1 : other->second);
}

bool SessionStore::storeNow()
{
    return store(m_folder, false);
}

bool SessionStore::storeAnswered()
{
    m_timer.stop();
    return store(m_folder, true);
}

bool SessionStore::store(const QString &folderPath, bool isAnswered)
{
    if (!QDir().mkpath(folderPath))
        return false;
    const QDir folder(folderPath);
    QJsonArray tabs;
    QStringList kept{listName};
    std::map<const Document *, int> places;
    int currentIndex = 0;
    // Where the tabs stand without the comparisons, each once.
    const DocumentTabs::Lists lists = m_tabs->homeLists();
    std::vector<Document *> documents = lists[0];
    for (Document *document : lists[1]) {
        if (std::find(lists[0].begin(), lists[0].end(), document) == lists[0].end())
            documents.push_back(document);
    }
    const Document *current = m_tabs->current();
    if (current != nullptr && current->isTemporary())
        current = m_tabs->currentIn(1 - m_tabs->areaInUse());
    for (std::size_t index = 0; index < documents.size(); ++index) {
        Document *document = documents[index];
        if (document == current)
            currentIndex = static_cast<int>(tabs.size());
        const bool unsaved = !isAnswered && document->isUnsaved();
        const bool isThrownAway = isAnswered && document->isUnsaved();
        if (isAnswered && (document->isNew() || (isThrownAway && document->knownMissing())))
            continue;
        // That in the first area when it has two.
        const TextPlace place = textPlace(areaIn(document, 0));
        QJsonObject tab = tabValues(document, place);
        // The file the place belongs to. Without it the next start takes the text for a changed one.
        if (!isThrownAway && (unsaved || !place.isTextChanged)) {
            tab.insert(QStringLiteral("modified"), document->knownModified().toString(Qt::ISODateWithMs));
            tab.insert(QStringLiteral("size"), document->knownSize());
        }
        tab.insert(QStringLiteral("namedByFirstLine"), document->isNamedByFirstLine());
        if (const auto kept = m_unreachable.find(document); kept != m_unreachable.end()) {
            for (const char *name : {"caret", "anchor", "firstLine", "xOffset", "modified", "size", "bookmarks", "folded"})
                tab.insert(QLatin1String(name), kept->second.value(QLatin1String(name)));
        }
        tab.insert(QStringLiteral("unsaved"), unsaved);
        if (unsaved) {
            const QString backup = document->backupName();
            const QString backupPath = folder.filePath(backup);
            if ((m_edited.count(document) != 0 || !QFileInfo::exists(backupPath))
                && writeWholeFile(backupPath, document->bytes()) != WriteResult::Written)
                return false;
            tab.insert(QStringLiteral("backup"), backup);
            tab.insert(QStringLiteral("missing"), document->knownMissing());
            kept.append(backup);
        }
        places[document] = static_cast<int>(tabs.size());
        tabs.append(tab);
    }
    QJsonObject list;
    list.insert(QStringLiteral("tabs"), tabs);
    list.insert(QStringLiteral("current"), std::clamp<int>(currentIndex, 0, std::max<int>(0, static_cast<int>(tabs.size()) - 1)));
    if (!lists[1].empty())
        keepSecondArea(list, places);
    if (writeWholeFile(folder.filePath(listName), QJsonDocument(list).toJson()) != WriteResult::Written)
        return false;
    // The backups of tabs closed or saved since are not needed any more.
    removeOtherTexts(folder, kept);
    m_changed = false;
    m_edited.clear();
    return true;
}

void SessionStore::forget()
{
    m_timer.stop();
    const QDir folder(m_folder);
    QFile::remove(folder.filePath(listName));
    for (const QString &name : folder.entryList({QStringLiteral("*.txt")}, QDir::Files))
        QFile::remove(folder.filePath(name));
}

void SessionStore::storeIfChanged()
{
    if (m_changed)
        storeNow();
}

QString SessionStore::handOver(const DocumentTabs *tabs, Document *document, int area, const QString &folder)
{
    if (folder.isEmpty())
        return {};
    const QDir moving(QDir(folder).filePath(movingName));
    if (!QDir().mkpath(moving.path()))
        return {};
    const QString name = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QJsonObject tab = tabValues(document, textPlace(tabs->textAreaOf(document, area)));
    tab.insert(QStringLiteral("modified"), document->knownModified().toString(Qt::ISODateWithMs));
    tab.insert(QStringLiteral("size"), document->knownSize());
    tab.insert(QStringLiteral("namedByFirstLine"), document->isNamedByFirstLine());
    tab.insert(QStringLiteral("unsaved"), document->isUnsaved());
    tab.insert(QStringLiteral("backup"), name + QStringLiteral(".txt"));
    tab.insert(QStringLiteral("missing"), document->knownMissing());
    const QString text = moving.filePath(name + QStringLiteral(".txt"));
    const QString list = moving.filePath(name + QStringLiteral(".json"));
    if (writeWholeFile(text, document->bytes()) != WriteResult::Written || writeWholeFile(list, QJsonDocument(tab).toJson()) != WriteResult::Written) {
        QFile::remove(text);
        QFile::remove(list);
        return {};
    }
    return list;
}

namespace {

// The list, when it is one of "moving" in the folder of the copies: another program can't make this one read or remove its files.
bool isHandedOver(const QString &list, const QString &folder)
{
    const QFileInfo file(list);
    return !folder.isEmpty() && file.suffix() == QLatin1String("json")
        && QDir::cleanPath(file.absolutePath()) == QDir::cleanPath(QDir(folder).filePath(movingName));
}

} // namespace

std::optional<SessionStore::HandedOver> SessionStore::readHandedOver(const QString &list, const QString &folder)
{
    QByteArray bytes;
    if (!isHandedOver(list, folder) || !readWholeFile(list, bytes))
        return std::nullopt;
    QJsonParseError fault;
    const QJsonDocument read = QJsonDocument::fromJson(bytes, &fault);
    if (fault.error != QJsonParseError::NoError || !read.isObject())
        return std::nullopt;
    HandedOver handed{read.object(), {}};
    const QString name = handed.tab.value(QStringLiteral("backup")).toString();
    if (name.isEmpty() || name.contains(QLatin1Char('/')) || !readWholeFile(QFileInfo(list).dir().filePath(name), handed.text))
        return std::nullopt;
    return handed;
}

Document *SessionStore::takeOver(DocumentTabs *tabs, const HandedOver &handed, const FileSettings &settings)
{
    return makeIn(tabs, nullptr, handed.tab, handed.text, settings, false);
}

void SessionStore::forgetHandedOver(const QString &list, const QString &folder)
{
    if (!isHandedOver(list, folder))
        return;
    QFile::remove(QFileInfo(list).dir().filePath(QFileInfo(list).completeBaseName() + QStringLiteral(".txt")));
    QFile::remove(list);
}

} // namespace chrono_text
