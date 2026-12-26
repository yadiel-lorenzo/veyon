// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "SoftwareUpdate.h"

class QProgressDialog;
class QWidget;

// Looks for a new version when Veyon Master is started and installs it if the teacher wants to
class UpdateChecker : public QObject
{
	Q_OBJECT
public:
	explicit UpdateChecker(QWidget* mainWindow);

	void start();

private:
	void offer(const SoftwareUpdate::Info& info);
	void download(const SoftwareUpdate::Info& info);
	void closeProgress();
	void install(const QString& fileName);

	// do not slow down the start of the program
	static constexpr int StartDelay = 3000;

	QWidget* m_mainWindow;
	SoftwareUpdate m_update;
	QPointer<QProgressDialog> m_progress;
	bool m_canceled{false};
};
