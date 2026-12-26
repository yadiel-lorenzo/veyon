// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QCryptographicHash>
#include <QFile>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QVersionNumber>

class QNetworkReply;
class QProgressDialog;

// Looks for a new version when Veyon Master is started and installs it if the teacher wants to
class UpdateChecker : public QObject
{
	Q_OBJECT
public:
	explicit UpdateChecker(QWidget* mainWindow);

	void start();

private:
	struct Update
	{
		QVersionNumber version;
		QUrl url;
		QByteArray sha256;
		QString notes;
	};

	void check();
	static Update parse(const QByteArray& data);
	void offer(const Update& update);
	void download(const Update& update);
	void finishDownload();
	void install();
	void fail(const QString& reason);

	static QVersionNumber currentVersion();

	// do not slow down the start of the program
	static constexpr int StartDelay = 3000;
	static constexpr int Timeout = 15000;
	static constexpr qint64 MaximumInfoSize = 64 * 1024;
	static constexpr qint64 MaximumInstallerSize = 512 * 1024 * 1024;

	QWidget* m_mainWindow;
	QNetworkAccessManager m_network;
	Update m_update;
	QFile m_file;
	QCryptographicHash m_hash{QCryptographicHash::Sha256};
	QPointer<QNetworkReply> m_reply;
	QPointer<QProgressDialog> m_progress;
};
