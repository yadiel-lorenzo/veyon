// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QStringList>

// Controls accessible websites through the policies of Microsoft Edge and Google Chrome
class BrowserPolicy
{
public:
	enum Mode {
		Unrestricted,
		ApprovedOnly,
		BlockRestricted
	};

	// removes everything but host name and path and drops invalid entries
	static QStringList parseWebsites(const QStringList& lines);

	static Mode currentMode();

	// time of the last change in seconds since epoch
	static qint64 activeSince();

	static bool apply(Mode mode, const QStringList& websites);
};
