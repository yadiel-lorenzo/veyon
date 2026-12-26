// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QLocalServer>
#include <QTimer>

#include "VeyonCore.h"

// Receives files which have been chosen with "Share with Veyon" in the context menu of Windows
// Explorer. Every program can only be reached by programs of the same user.
class VEYON_CORE_EXPORT ShareServer : public QObject
{
	Q_OBJECT
public:
	enum class Role {
		Teacher,
		Student
	};

	ShareServer(Role role, QObject* parent);

	// returns false if no such program is running
	static bool send(Role role, const QStringList& files);

Q_SIGNALS:
	void filesShared(const QStringList& files);

private:
	void acceptConnection();
	static QString serverName(Role role);

	// Windows Explorer starts one program per file
	static constexpr int CollectInterval = 700;
	static constexpr int Timeout = 3000;
	static constexpr int MaximumFileCount = 100;
	static constexpr int MaximumMessageSize = 256 * 1024;

	QLocalServer m_server;
	QTimer m_collectTimer;
	QStringList m_files;
};
