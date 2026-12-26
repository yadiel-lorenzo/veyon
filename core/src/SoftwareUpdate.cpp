// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxyFactory>
#include <QNetworkReply>

#include "SoftwareUpdate.h"

#ifndef VEYON_FULL_VERSION
#define VEYON_FULL_VERSION "0"
#endif

#ifndef VEYON_UPDATE_INFO_URL
#define VEYON_UPDATE_INFO_URL "https://raw.githubusercontent.com/yadiel-lorenzo/veyon/updates/latest.json"
#endif

#ifndef VEYON_UPDATE_DOWNLOAD_PREFIX
#define VEYON_UPDATE_DOWNLOAD_PREFIX "https://github.com/yadiel-lorenzo/veyon/releases/download/"
#endif


SoftwareUpdate::SoftwareUpdate(QObject* parent) :
	QObject(parent)
{
}



QVersionNumber SoftwareUpdate::currentVersion()
{
	return QVersionNumber::fromString(QStringLiteral(VEYON_FULL_VERSION));
}



void SoftwareUpdate::check()
{
	const QUrl url(QStringLiteral(VEYON_UPDATE_INFO_URL));

	const auto proxies = QNetworkProxyFactory::systemProxyForQuery(QNetworkProxyQuery(url));
	if (proxies.isEmpty() == false)
	{
		m_network.setProxy(proxies.constFirst());
	}

	QNetworkRequest request(url);
	request.setTransferTimeout(Timeout);
	request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);

	const auto reply = m_network.get(request);
	connect(reply, &QNetworkReply::finished, this, [this, reply]() {
		reply->deleteLater();
		if (reply->error() != QNetworkReply::NoError)
		{
			Q_EMIT checked({}, reply->errorString());
			return;
		}

		const auto info = parse(reply->read(MaximumInfoSize));
		Q_EMIT checked(info, info.version.isNull() ? tr("Invalid update information") : QString{});
	});
}



SoftwareUpdate::Info SoftwareUpdate::parse(const QByteArray& data)
{
	const auto object = QJsonDocument::fromJson(data).object();

	Info info;
	info.version = QVersionNumber::fromString(object[QStringLiteral("version")].toString());
	info.url = QUrl(object[QStringLiteral("url")].toString(), QUrl::StrictMode);
	info.sha256 = QByteArray::fromHex(object[QStringLiteral("sha256")].toString().toLatin1());
	info.notes = object[QStringLiteral("notes")].toString().left(2000);

	if (info.url.toString().startsWith(QStringLiteral(VEYON_UPDATE_DOWNLOAD_PREFIX)) == false ||
		info.sha256.size() != QCryptographicHash::hashLength(QCryptographicHash::Sha256))
	{
		return {};
	}

	return info;
}



void SoftwareUpdate::download(const Info& info, const QString& directory)
{
	if (m_reply)
	{
		return;
	}

	m_info = info;
	m_hash.reset();

	m_file.setFileName(QDir(directory).filePath(QStringLiteral("veyon-%1-setup.exe").arg(info.version.toString())));
	if (QDir().mkpath(directory) == false || m_file.open(QFile::WriteOnly | QFile::Truncate) == false)
	{
		Q_EMIT failed(m_file.errorString());
		return;
	}

	QNetworkRequest request(info.url);
	request.setTransferTimeout(Timeout);
	m_reply = m_network.get(request);

	connect(m_reply, &QNetworkReply::readyRead, this, [this]() {
		const auto data = m_reply->readAll();
		m_hash.addData(data);
		if (m_file.write(data) != data.size() || m_file.size() > MaximumInstallerSize)
		{
			m_reply->abort();
		}
	});
	connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
		if (total > 0)
		{
			Q_EMIT progressChanged(int(received * 100 / total));
		}
	});
	connect(m_reply, &QNetworkReply::finished, this, &SoftwareUpdate::finishDownload);
}



void SoftwareUpdate::cancel()
{
	if (m_reply)
	{
		m_reply->abort();
	}
}



void SoftwareUpdate::finishDownload()
{
	const auto reply = m_reply.data();
	m_reply = nullptr;
	reply->deleteLater();

	const auto written = m_file.flush();
	m_file.close();

	QString error;
	if (reply->error() != QNetworkReply::NoError)
	{
		error = reply->errorString();
	}
	else if (written == false || m_hash.result() != m_info.sha256)
	{
		error = tr("The downloaded file is damaged.");
	}

	if (error.isEmpty())
	{
		Q_EMIT downloaded(m_file.fileName());
	}
	else
	{
		m_file.remove();
		Q_EMIT failed(error);
	}
}
