// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QElapsedTimer>
#include <QProcess>
#include <QTemporaryDir>
#include <QUrl>

// Runs the exam browser in the session of the student
class ExamSession : public QObject
{
	Q_OBJECT
public:
	enum Browser {
		// secure exam app which is part of Windows and locks the computer
		TakeATest,
		// Microsoft Edge in full screen kiosk mode
		EdgeKiosk
	};

	explicit ExamSession(QObject* parent);
	~ExamSession() override = default;

	// returns an invalid URL unless it's a proper web address
	static QUrl parseUrl(const QString& text);

	void start(const QUrl& url, Browser browser);
	void end();

private:
	void startEdge();
	void restartEdge();

	static QString edgePath();

	static constexpr int RestartDelay = 1000;
	static constexpr int MinimumRunTime = 5000;
	static constexpr int ExitTimeout = 3000;

	QUrl m_url;
	Browser m_browser{TakeATest};
	bool m_active{false};

	// a separate profile makes sure that a new browser is started and no logins are shared
	QTemporaryDir m_profile;
	QProcess m_edge;
	QElapsedTimer m_edgeRunTime;
};
