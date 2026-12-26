// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>

#include "ExamSession.h"
#include "VeyonCore.h"


ExamSession::ExamSession(QObject* parent) :
	QObject(parent)
{
	connect(&m_edge, &QProcess::finished, this, &ExamSession::restartEdge);
}



QUrl ExamSession::parseUrl(const QString& text)
{
	auto url = QUrl::fromUserInput(text.trimmed());
	if (url.isValid() == false || url.host().isEmpty() ||
		(url.scheme() != QStringLiteral("https") && url.scheme() != QStringLiteral("http")))
	{
		return {};
	}

	// always use encrypted connections
	url.setScheme(QStringLiteral("https"));

	return url;
}



void ExamSession::start(const QUrl& url, Browser browser)
{
	if (url.isValid() == false)
	{
		vWarning() << "invalid exam address";
		return;
	}

	m_url = url;
	m_browser = browser;
	m_active = true;

	if (m_browser == EdgeKiosk)
	{
		startEdge();
		return;
	}

	const auto link = QStringLiteral("ms-edu-secureassessment:%1#enforceLockdown")
						  .arg(m_url.toString(QUrl::RemoveFragment | QUrl::FullyEncoded));
	if (QDesktopServices::openUrl(QUrl(link)) == false)
	{
		vWarning() << "could not open Take a Test";
		QMessageBox::critical(nullptr, tr("Exam"), tr("The exam app could not be opened. Please tell your teacher."));
	}
}



void ExamSession::end()
{
	if (m_active == false)
	{
		return;
	}

	m_active = false;

	if (m_browser == EdgeKiosk)
	{
		m_edge.kill();
		m_edge.waitForFinished(ExitTimeout);
	}
	else
	{
#ifdef Q_OS_WIN
		QProcess::execute(QStringLiteral("taskkill"),
						  {QStringLiteral("/F"), QStringLiteral("/T"), QStringLiteral("/IM"), QStringLiteral("SecureAssessmentBrowser.exe")});
#endif
	}
}



void ExamSession::startEdge()
{
	const auto program = edgePath();
	if (program.isEmpty())
	{
		QMessageBox::critical(nullptr, tr("Exam"), tr("Microsoft Edge was not found. Please tell your teacher."));
		return;
	}

	m_edgeRunTime.start();
	m_edge.start(program, {QStringLiteral("--kiosk"), m_url.toString(QUrl::FullyEncoded),
						   QStringLiteral("--edge-kiosk-type=fullscreen"),
						   QStringLiteral("--no-first-run"),
						   QStringLiteral("--user-data-dir=%1").arg(QDir::toNativeSeparators(m_profile.path()))});
}



// closing the browser must not be a way out of the exam
void ExamSession::restartEdge()
{
	if (m_active && m_edgeRunTime.elapsed() > MinimumRunTime)
	{
		QTimer::singleShot(RestartDelay, this, [this]() {
			if (m_active && m_edge.state() == QProcess::NotRunning)
			{
				startEdge();
			}
		});
	}
}



QString ExamSession::edgePath()
{
	for (const auto* variable : {"ProgramFiles(x86)", "ProgramFiles"})
	{
		const auto path = qEnvironmentVariable(variable) + QStringLiteral("/Microsoft/Edge/Application/msedge.exe");
		if (QFileInfo::exists(path))
		{
			return path;
		}
	}

	return {};
}
