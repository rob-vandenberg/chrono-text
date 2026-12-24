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

#include "single_instance.h"

#include <QCryptographicHash>
#include <QLocalSocket>
#include <QStandardPaths>
#include <QUrl>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include <memory>

// --- Version ------------------------------------------------------------
// single_instance.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The first instance may come to the front on Windows
// v0.3.126: runAlongside: a window of its own, next to one that runs
// v0.0.12: A later start hands over the files it was given, one line each, before "show"
// v0.0.7: Copied from Chrono IP Scanner 0.0.2

namespace chrono_text {

namespace {

const QByteArray showWord = QByteArrayLiteral("show");
const QByteArray openWord = QByteArrayLiteral("open");
constexpr int waitMilliseconds = 1000;

} // namespace

SingleInstance::SingleInstance(const QString& name, QObject* parent)
    : QObject(parent)
    , m_name(name)
    , m_server(new QLocalServer(this))
{
    connect(m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* socket = m_server->nextPendingConnection()) {
            auto files = std::make_shared<QStringList>();
            connect(socket, &QLocalSocket::readyRead, this, [this, socket, files] {
                while (socket->canReadLine()) {
                    const QByteArray line = socket->readLine().trimmed();
                    if (line.startsWith(openWord)) {
                        // Percent-encoded, so a path with any character fits on one line.
                        files->append(QUrl::fromPercentEncoding(line.mid(openWord.size()).trimmed()));
                        continue;
                    }
                    if (line.startsWith(showWord)) {
                        if (!files->isEmpty())
                            emit openRequested(*files);
                        emit showRequested(line.mid(showWord.size()).trimmed());
                    }
                    // Hanging up tells the later start the message arrived.
                    socket->disconnectFromServer();
                    return;
                }
            });
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        }
    });
}

QString SingleInstance::defaultName()
{
    // The person's own: built from the home folder, so two people on one computer each have their own.
    const QByteArray home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation).toUtf8();
    return QStringLiteral("chrono-text-")
           + QString::fromLatin1(QCryptographicHash::hash(home, QCryptographicHash::Sha256).toHex().left(16));
}

void letOtherComeForward()
{
#ifdef Q_OS_WIN
    AllowSetForegroundWindow(ASFW_ANY);
#endif
}

bool SingleInstance::runAlongside()
{
    QLocalSocket other;
    other.connectToServer(m_name);
    if (other.waitForConnected(waitMilliseconds)) {
        // Hanging up without a word: the running one opens nothing and stays where it is.
        other.disconnectFromServer();
        return false;
    }
    listen();
    return true;
}

void SingleInstance::listen()
{
    // Nobody answered: a name left behind by one that crashed is cleared, so it never blocks a start.
    QLocalServer::removeServer(m_name);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    // If listening fails all the same, this start still goes on: a second window is better than none.
    m_server->listen(m_name);
}

bool SingleInstance::becomeTheOnlyOne(const QByteArray& activationToken, const QStringList& files)
{
    QLocalSocket other;
    other.connectToServer(m_name);
    if (other.waitForConnected(waitMilliseconds)) {
        for (const QString& file : files)
            other.write(openWord + ' ' + QUrl::toPercentEncoding(file) + '\n');
        letOtherComeForward();
        other.write(showWord + ' ' + activationToken + '\n');
        other.waitForBytesWritten(waitMilliseconds);
        // The running one hangs up once it has read the message; only then does this start end.
        if (other.state() == QLocalSocket::ConnectedState) {
            other.waitForDisconnected(waitMilliseconds);
        }
        return false;
    }
    listen();
    return true;
}

} // namespace chrono_text
