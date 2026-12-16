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

#include "marks/marker.h"
#include "documents/bookmarks.h"
#include "documents/document.h"
#include "search_results/text_in_memory.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QThread>

#include <atomic>
#include <utility>

// --- Version ------------------------------------------------------------
// marker.cpp 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Initial release

namespace chrono_text {

namespace {

constexpr int firstTurn = 50;  // milliseconds: too short to notice
constexpr int nextTurns = 10;  // between two keys

} // namespace

struct Marker::Job {
    std::unique_ptr<TextInMemory> text;
    text_search::Query query;
    std::vector<text_search::Range> ranges;
    std::vector<text_search::Range> found;
    bool isGivenUp = false;
    std::atomic_bool isUnwanted = false;
    std::unique_ptr<QThread> thread;

    ~Job()
    {
        isUnwanted = true;  // it looks at this all the time, so that this takes no time
        thread->wait();
    }

    void search()
    {
        try {
            text->findAll(query, ranges, [this](const text_search::Range &match) {
                found.push_back(match);
                return true;
            }, &isUnwanted);
        } catch (const text_search::TakesTooLong &) {
            isGivenUp = true;
        }
        text.reset();
    }
};

Marker::Marker(QObject *parent)
    : QObject(parent)
{
    m_turn.setSingleShot(true);
    connect(&m_turn, &QTimer::timeout, this, [this] { markFor(nextTurns); });
}

Marker::~Marker() = default;

void Marker::start(Document *document, Order order)
{
    stop();
    m_document = document;
    m_area = document->textArea();
    m_order = std::move(order);
    m_next = 0;
    m_line = -1;
    const auto interrupt = [this] {
        stop();
        emit interrupted();
    };
    connect(m_area, &ScintillaEditBase::modified, this, [interrupt](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            interrupt();
    });
    connect(m_area, &QObject::destroyed, this, interrupt);
    QCoreApplication::instance()->installEventFilter(this);
    const text_search::TextPart text = text_search::textIn(m_area);
    m_job = std::make_unique<Job>();
    m_job->text = std::make_unique<TextInMemory>(QByteArray(text.bytes, text.length), wordCharactersOf(m_area));
    m_job->query = m_order.query;
    m_job->ranges = m_order.ranges;
    m_job->thread.reset(QThread::create([this, job = m_job.get(), number = ++m_jobNumber] {
        job->search();
        // It tells itself that it is ready, as the last thing it does.
        QMetaObject::invokeMethod(this, [this, number] {
            if (m_job != nullptr && number == m_jobNumber)
                take();
        }, Qt::QueuedConnection);
    }));
    QThread *thread = m_job->thread.get();
    thread->start();
    if (thread->wait(firstTurn))
        take();
}

void Marker::stop()
{
    if (m_document == nullptr && m_area == nullptr && m_job == nullptr)
        return;
    m_turn.stop();
    m_job.reset();
    QCoreApplication::instance()->removeEventFilter(this);
    if (m_area != nullptr)
        disconnect(m_area, nullptr, this, nullptr);
    if (m_document != nullptr && m_next > 0)
        emit m_document->marksChanged();
    m_area = nullptr;
    m_document = nullptr;
    m_found = {};
}

void Marker::take()
{
    const std::unique_ptr<Job> job = std::move(m_job);
    job->thread->wait();
    if (job->isGivenUp) {
        stop();
        emit gaveUp();
        return;
    }
    m_found = std::move(job->found);
    if (m_order.purges) {
        text_marks::clear(m_area, m_order.kind, {}, m_order.palette);
        if (m_order.hasBookmarks)
            bookmarks::clear(m_area);
        emit m_document->marksChanged();
    }
    markFor(firstTurn);
}

void Marker::markFor(int milliseconds)
{
    QElapsedTimer clock;
    clock.start();
    constexpr std::size_t between = 64;  // pieces, before the clock is read
    while (m_next < m_found.size()) {
        if (m_next % between == 0 && clock.hasExpired(milliseconds)) {
            m_turn.start(0);
            return;
        }
        const text_search::Range &match = m_found[m_next++];
        text_marks::add(m_area, m_order.kind, match, m_order.palette);
        if (m_order.hasBookmarks) {
            const std::ptrdiff_t line = m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(match.start));
            if (line != std::exchange(m_line, line))
                bookmarks::add(m_area, {line});
        }
    }
    const auto matches = static_cast<qint64>(m_found.size());
    stop();
    emit finished(matches);
}

bool Marker::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress)
        return QObject::eventFilter(watched, event);
    const auto *key = static_cast<QKeyEvent *>(event);
    if (key->key() != Qt::Key_Escape || key->modifiers() != Qt::NoModifier)
        return QObject::eventFilter(watched, event);
    event->accept();
    if (event->type() == QEvent::KeyPress) {
        stop();
        emit stopped();
    }
    return true;
}

} // namespace chrono_text
