// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDesktopServices>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkProxyFactory>
#include <QNetworkReply>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>

#include "UpdateChecker.h"
#include "VeyonCore.h"

#ifndef VEYON_FULL_VERSION
#define VEYON_FULL_VERSION "0"
#endif

#ifndef VEYON_UPDATE_INFO_URL
#define VEYON_UPDATE_INFO_URL "https://raw.githubusercontent.com/yadiel-lorenzo/veyon/updates/latest.json"
#endif

// installers from other places are never offered
#ifndef VEYON_UPDATE_DOWNLOAD_PREFIX
#define VEYON_UPDATE_DOWNLOAD_PREFIX "https://github.com/yadiel-lorenzo/veyon/releases/download/"
#endif


UpdateChecker::UpdateChecker(QWidget* mainWindow) :
	QObject(mainWindow),
	m_mainWindow(mainWindow)
{
}



void UpdateChecker::start()
{
	QTimer::singleShot(StartDelay, this, &UpdateChecker::check);
}



void UpdateChecker::check()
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
			// do not bother teachers without Internet access
			vInfo() << "could not check for updates:" << reply->errorString();
			return;
		}

		const auto update = parse(reply->read(MaximumInfoSize));
		if (update.version.isNull())
		{
			vWarning() << "invalid update information";
		}
		else if (update.version > currentVersion())
		{
			offer(update);
		}
	});
}



UpdateChecker::Update UpdateChecker::parse(const QByteArray& data)
{
	const auto info = QJsonDocument::fromJson(data).object();

	Update update;
	update.version = QVersionNumber::fromString(info[QStringLiteral("version")].toString());
	update.url = QUrl(info[QStringLiteral("url")].toString(), QUrl::StrictMode);
	update.sha256 = QByteArray::fromHex(info[QStringLiteral("sha256")].toString().toLatin1());
	update.notes = info[QStringLiteral("notes")].toString().left(2000);

	if (update.url.toString().startsWith(QStringLiteral(VEYON_UPDATE_DOWNLOAD_PREFIX)) == false ||
		update.sha256.size() != QCryptographicHash::hashLength(QCryptographicHash::Sha256))
	{
		return {};
	}

	return update;
}



void UpdateChecker::offer(const Update& update)
{
	const auto box = new QMessageBox(QMessageBox::Information, tr("Update available"),
									 tr("Veyon %1 is available. You have version %2.").arg(update.version.toString(), currentVersion().toString()),
									 QMessageBox::NoButton, m_mainWindow);
	box->setTextFormat(Qt::PlainText);
	box->setAttribute(Qt::WA_DeleteOnClose);

	auto text = update.notes.trimmed();
	if (text.isEmpty() == false)
	{
		text += QStringLiteral("\n\n");
	}
	box->setInformativeText(text + tr("Veyon Master closes during the update. Install the same version on the student computers afterwards."));

	const auto updateButton = box->addButton(tr("Update now"), QMessageBox::AcceptRole);
	const auto laterButton = box->addButton(tr("Later"), QMessageBox::RejectRole);
	box->setDefaultButton(updateButton);
	box->setEscapeButton(laterButton);
	connect(updateButton, &QPushButton::clicked, this, [this, update]() { download(update); });

	box->open();
}



void UpdateChecker::download(const Update& update)
{
	m_update = update;
	m_hash.reset();

	const QDir directory(QStandardPaths::writableLocation(QStandardPaths::TempLocation));
	m_file.setFileName(directory.filePath(QStringLiteral("veyon-%1-setup.exe").arg(update.version.toString())));
	if (m_file.open(QFile::WriteOnly | QFile::Truncate) == false)
	{
		fail(m_file.errorString());
		return;
	}

	m_progress = new QProgressDialog(tr("Downloading Veyon %1...").arg(update.version.toString()), tr("Cancel"), 0, 100, m_mainWindow);
	m_progress->setWindowTitle(tr("Update"));
	m_progress->setAttribute(Qt::WA_DeleteOnClose);
	m_progress->setAutoClose(false);
	m_progress->setAutoReset(false);
	m_progress->setMinimumDuration(0);
	m_progress->setWindowModality(Qt::WindowModal);
	m_progress->setValue(0);

	QNetworkRequest request(update.url);
	request.setTransferTimeout(Timeout);
	m_reply = m_network.get(request);

	connect(m_progress, &QProgressDialog::canceled, m_reply, &QNetworkReply::abort);
	connect(m_reply, &QNetworkReply::readyRead, this, [this]() {
		const auto data = m_reply->readAll();
		m_hash.addData(data);
		if (m_file.write(data) != data.size() || m_file.size() > MaximumInstallerSize)
		{
			m_reply->abort();
		}
	});
	connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
		if (m_progress && total > 0)
		{
			m_progress->setValue(int(received * 100 / total));
		}
	});
	connect(m_reply, &QNetworkReply::finished, this, &UpdateChecker::finishDownload);
}



void UpdateChecker::finishDownload()
{
	m_reply->deleteLater();

	const auto canceled = m_progress == nullptr || m_progress->wasCanceled();
	if (m_progress)
	{
		m_progress->disconnect(m_reply);
		m_progress->close();
	}

	const auto written = m_file.flush();
	m_file.close();

	if (canceled)
	{
		m_file.remove();
	}
	else if (m_reply->error() != QNetworkReply::NoError)
	{
		fail(m_reply->errorString());
	}
	else if (written == false || m_hash.result() != m_update.sha256)
	{
		fail(tr("The downloaded file is damaged."));
	}
	else
	{
		install();
	}
}



void UpdateChecker::install()
{
	// refuses to close if e.g. the screens are still locked
	if (m_mainWindow->close() == false)
	{
		m_file.remove();
		return;
	}

	// Windows asks for permission
	if (QDesktopServices::openUrl(QUrl::fromLocalFile(m_file.fileName())) == false)
	{
		vCritical() << "could not start" << m_file.fileName();
	}
}



void UpdateChecker::fail(const QString& reason)
{
	m_file.remove();
	QMessageBox::warning(m_mainWindow, tr("Update"), tr("The update could not be installed. You can keep using Veyon.\n\n%1").arg(reason));
}



QVersionNumber UpdateChecker::currentVersion()
{
	return QVersionNumber::fromString(QStringLiteral(VEYON_FULL_VERSION));
}
