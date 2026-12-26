// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QHash>
#include <QMutex>
#include <QStringList>
#include <QThread>

#include "BrowserPolicy.h"

// Web browsers check new pages only, so reload pages which have been open already and are not
// allowed any longer. Everything else in the browser is left alone. Students who open a browser or
// a page which is not allowed get a page with all approved websites.
class WebsiteGuard : public QThread
{
public:
	explicit WebsiteGuard(QObject* parent = nullptr);
	~WebsiteGuard() override;

	void setRules(BrowserPolicy::Mode mode, const QStringList& websites);

protected:
	void run() override;

private:
	static bool writeList(BrowserPolicy::Mode mode, const QStringList& websites);
	static void showList(const QString& browser);

	static constexpr auto CheckInterval = 1500;
	static constexpr auto ReloadInterval = 4000;
	static constexpr auto MaximumReloads = 8;
	static constexpr auto ListInterval = 60000;
	static constexpr auto StopTimeout = 5000;

	QMutex m_mutex;
	BrowserPolicy::Mode m_mode{BrowserPolicy::Unrestricted};
	QStringList m_websites;
};
