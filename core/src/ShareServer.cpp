// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFileInfo>
#include <QLocalSocket>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "ShareServer.h"


ShareServer::ShareServer(Role role, QObject* parent) :
	QObject(parent)
{
	m_collectTimer.setSingleShot(true);
	m_collectTimer.setInterval(CollectInterval);
	connect(&m_collectTimer, &QTimer::timeout, this, [this]() {
		const auto files = m_files;
		m_files.clear();
		Q_EMIT filesShared(files);
	});

	connect(&m_server, &QLocalServer::newConnection, this, &ShareServer::acceptConnection);
	m_server.setSocketOptions(QLocalServer::UserAccessOption);
	if (m_server.listen(serverName(role)) == false)
	{
		// left over by a program which has crashed
		QLocalServer::removeServer(serverName(role));
		if (m_server.listen(serverName(role)) == false)
		{
			vWarning() << "could not listen for shared files:" << m_server.errorString();
		}
	}
}



bool ShareServer::send(Role role, const QStringList& files)
{
	QLocalSocket socket;
	socket.connectToServer(serverName(role), QLocalSocket::WriteOnly);
	if (socket.waitForConnected(Timeout) == false)
	{
		return false;
	}

	socket.write(files.join(QLatin1Char('\n')).toUtf8());
	while (socket.bytesToWrite() > 0)
	{
		if (socket.waitForBytesWritten(Timeout) == false)
		{
			return false;
		}
	}
	socket.disconnectFromServer();
	return socket.state() == QLocalSocket::UnconnectedState || socket.waitForDisconnected(Timeout);
}



void ShareServer::acceptConnection()
{
	while (const auto socket = m_server.nextPendingConnection())
	{
		connect(socket, &QLocalSocket::disconnected, this, [this, socket]() {
			socket->deleteLater();

			const auto files = QString::fromUtf8(socket->read(MaximumMessageSize)).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
			for (const auto& file : files)
			{
				if (m_files.size() < MaximumFileCount && m_files.contains(file) == false && QFileInfo(file).isAbsolute() && QFileInfo::exists(file))
				{
					m_files.append(file);
				}
			}

			if (m_files.isEmpty() == false)
			{
				m_collectTimer.start();
			}
		});
	}
}



// several users can be logged on at the same time
QString ShareServer::serverName(Role role)
{
#ifdef Q_OS_WIN
	DWORD session = 0;
	ProcessIdToSessionId(GetCurrentProcessId(), &session);
#else
	const auto session = getuid();
#endif
	return QStringLiteral("veyon-share-%1-%2").arg(role == Role::Teacher ? QStringLiteral("teacher") : QStringLiteral("student")).arg(session);
}
