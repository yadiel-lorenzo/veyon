// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QCryptographicHash>
#include <QFile>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QUrl>
#include <QVersionNumber>

#include "VeyonCore.h"

class QNetworkReply;

// Finds and downloads new versions of this program. Installers are accepted from the releases of this
// program only and have to match the published checksum.
class VEYON_CORE_EXPORT SoftwareUpdate : public QObject
{
	Q_OBJECT
public:
	struct Info
	{
		QVersionNumber version;
		QUrl url;
		QByteArray sha256;
		QString notes;

		bool isNewer() const
		{
			return version > currentVersion();
		}
	};

	explicit SoftwareUpdate(QObject* parent = nullptr);

	static QVersionNumber currentVersion();

	void check();
	void download(const Info& info, const QString& directory);
	void cancel();

Q_SIGNALS:
	// an empty version means that there was an error
	void checked(const SoftwareUpdate::Info& info, const QString& error);
	void progressChanged(int percent);
	void downloaded(const QString& fileName);
	void failed(const QString& error);

private:
	static Info parse(const QByteArray& data);
	void finishDownload();

	static constexpr int Timeout = 15000;
	static constexpr qint64 MaximumInfoSize = 64 * 1024;
	static constexpr qint64 MaximumInstallerSize = 512 * 1024 * 1024;

	QNetworkAccessManager m_network;
	Info m_info;
	QFile m_file;
	QCryptographicHash m_hash{QCryptographicHash::Sha256};
	QPointer<QNetworkReply> m_reply;
};
