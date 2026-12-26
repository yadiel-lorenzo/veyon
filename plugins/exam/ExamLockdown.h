// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QList>
#include <QObject>
#include <QTimer>

// Keeps students in the exam while it is shown by a web browser: closes the taskbar and the start menu,
// blocks keyboard shortcuts which leave the exam and minimizes all other programs. Nothing is closed, so
// no work gets lost. The computer works as before after the exam.
class ExamLockdown : public QObject
{
	Q_OBJECT
public:
	explicit ExamLockdown(QObject* parent = nullptr);
	~ExamLockdown() override;

	// has to be called before the browser of the exam is started, browsers which are open already are minimized
	void start();
	void stop();

	// used by Veyon Server as users are not allowed to change policies
	static void disableTaskManager();
	// returns false if it has not been disabled for the current user
	static bool restoreTaskManager();
	static bool isShellRunning();

private:
	void check();
	void closeShell();

	static constexpr int CheckInterval = 250;
	static constexpr int CloseShellInterval = 5000;

	QTimer m_timer;
	bool m_active{false};
	quint64 m_startTime{0};
	int m_closeShellDelay{0};
	QList<quintptr> m_minimizedWindows;
	bool m_firstCheck{true};
};
