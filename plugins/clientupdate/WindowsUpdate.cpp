// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFile>

#include "VeyonCore.h"
#include "WindowsUpdate.h"


WindowsUpdate::WindowsUpdate(QObject* parent) :
	QObject(parent)
{
	connect(&m_process, &QProcess::readyReadStandardOutput, this, &WindowsUpdate::readOutput);
	connect(&m_process, &QProcess::finished, this, &WindowsUpdate::finish);
	connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
		if (error == QProcess::FailedToStart)
		{
			m_state = State::Failed;
			m_details = m_process.errorString();
		}
	});
}



void WindowsUpdate::start(bool install)
{
	if (m_process.state() != QProcess::NotRunning)
	{
		return;
	}

	QFile scriptFile(QStringLiteral(":/clientupdate/windows-update.ps1"));
	if (scriptFile.open(QFile::ReadOnly) == false)
	{
		return;
	}
	const QString script = QStringLiteral("$install = $%1\n").arg(install ? QStringLiteral("true") : QStringLiteral("false")) +
						QString::fromUtf8(scriptFile.readAll());
	const QByteArray encodedScript(reinterpret_cast<const char*>(script.utf16()), script.size() * qsizetype(sizeof(char16_t)));

	m_state = State::Searching;
	m_details.clear();
	m_process.start(qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows")) + QStringLiteral("\\System32\\WindowsPowerShell\\v1.0\\powershell.exe"),
					{QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
					 QStringLiteral("-EncodedCommand"), QString::fromLatin1(encodedScript.toBase64())});
}



void WindowsUpdate::readOutput()
{
	static const QHash<QChar, State> states{
		{QLatin1Char('S'), State::Searching},
		{QLatin1Char('F'), State::Found},
		{QLatin1Char('D'), State::Downloading},
		{QLatin1Char('I'), State::Installing},
		{QLatin1Char('U'), State::UpToDate},
		{QLatin1Char('R'), State::RestartRequired},
		{QLatin1Char('E'), State::Failed},
	};

	while (m_process.canReadLine())
	{
		auto line = QString::fromUtf8(m_process.readLine()).trimmed();
		line.remove(QChar(QChar::ByteOrderMark));
		if (line.isEmpty() || states.contains(line.at(0)) == false)
		{
			continue;
		}
		m_state = states.value(line.at(0));
		m_details = line.mid(1);
		if (m_state == State::Failed)
		{
			vWarning() << "Windows Update failed:" << m_details;
		}
	}
}



void WindowsUpdate::finish()
{
	readOutput();

	if (m_state == State::Searching || m_state == State::Downloading || m_state == State::Installing)
	{
		m_state = State::Failed;
		m_details = QString::fromLocal8Bit(m_process.readAllStandardError()).simplified().left(200);
		vWarning() << "Windows Update stopped unexpectedly:" << m_details;
	}
}
