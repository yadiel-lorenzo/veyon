// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QProcess>

// Looks for updates of Windows on this computer and installs them. It never restarts the computer.
class WindowsUpdate : public QObject
{
	Q_OBJECT
public:
	enum class State {
		Idle,
		Searching,
		Found,
		Downloading,
		Installing,
		UpToDate,
		RestartRequired,
		Failed
	};

	explicit WindowsUpdate(QObject* parent = nullptr);

	void start(bool install);

	State state() const
	{
		return m_state;
	}

	const QString& details() const
	{
		return m_details;
	}

private:
	void readOutput();
	void finish();

	QProcess m_process;
	State m_state{State::Idle};
	QString m_details;
};
