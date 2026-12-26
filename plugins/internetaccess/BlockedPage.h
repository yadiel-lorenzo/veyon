// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QList>
#include <QObject>
#include <QTimer>

// Shows a page with a lock in the browser while the Internet is blocked. It's shown when blocking the
// Internet and whenever a new browser window is opened.
class BlockedPage : public QObject
{
	Q_OBJECT
public:
	explicit BlockedPage(QObject* parent = nullptr);

	void setBlocked(bool blocked, bool showNow);

private:
	static bool writeFiles(bool blocked);
	void checkWindows();
	void show(const QString& browser);

	static constexpr int CheckInterval = 2000;
	// windows opened by ourselves must not cause the page to be shown again
	static constexpr qint64 SettleTime = 10000;

	QTimer m_timer;
	QList<quintptr> m_knownWindows;
	qint64 m_lastShown{0};
};
