// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDesktopServices>
#include <QFile>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>

#include "UpdateChecker.h"


UpdateChecker::UpdateChecker(QWidget* mainWindow) :
	QObject(mainWindow),
	m_mainWindow(mainWindow)
{
	connect(&m_update, &SoftwareUpdate::checked, this, [this](const SoftwareUpdate::Info& info, const QString& error) {
		if (error.isEmpty() == false)
		{
			// do not bother teachers without Internet access
			vInfo() << "could not check for updates:" << error;
		}
		else if (info.isNewer())
		{
			offer(info);
		}
	});

	connect(&m_update, &SoftwareUpdate::progressChanged, this, [this](int percent) {
		if (m_progress)
		{
			m_progress->setValue(percent);
		}
	});

	connect(&m_update, &SoftwareUpdate::downloaded, this, &UpdateChecker::install);

	connect(&m_update, &SoftwareUpdate::failed, this, [this](const QString& error) {
		closeProgress();
		if (m_canceled == false)
		{
			QMessageBox::warning(m_mainWindow, tr("Update"), tr("The update could not be installed. You can keep using Veyon.\n\n%1").arg(error));
		}
	});
}



void UpdateChecker::start()
{
	QTimer::singleShot(StartDelay, &m_update, &SoftwareUpdate::check);
}



void UpdateChecker::offer(const SoftwareUpdate::Info& info)
{
	const auto box = new QMessageBox(QMessageBox::Information, tr("Update available"),
									 tr("Veyon %1 is available. You have version %2.").arg(info.version.toString(), SoftwareUpdate::currentVersion().toString()),
									 QMessageBox::NoButton, m_mainWindow);
	box->setTextFormat(Qt::PlainText);
	box->setAttribute(Qt::WA_DeleteOnClose);

	auto text = info.notes.trimmed();
	if (text.isEmpty() == false)
	{
		text += QStringLiteral("\n\n");
	}
	box->setInformativeText(text + tr("Veyon Master closes during the update. Afterwards, update the student computers with Administer > Update PCs."));

	const auto updateButton = box->addButton(tr("Update now"), QMessageBox::AcceptRole);
	const auto laterButton = box->addButton(tr("Later"), QMessageBox::RejectRole);
	box->setDefaultButton(updateButton);
	box->setEscapeButton(laterButton);
	connect(updateButton, &QPushButton::clicked, this, [this, info]() { download(info); });

	box->open();
}



void UpdateChecker::download(const SoftwareUpdate::Info& info)
{
	m_canceled = false;

	m_progress = new QProgressDialog(tr("Downloading Veyon %1...").arg(info.version.toString()), tr("Cancel"), 0, 100, m_mainWindow);
	m_progress->setWindowTitle(tr("Update"));
	m_progress->setAutoClose(false);
	m_progress->setAutoReset(false);
	m_progress->setMinimumDuration(0);
	m_progress->setWindowModality(Qt::WindowModal);
	m_progress->setValue(0);
	connect(m_progress, &QProgressDialog::canceled, this, [this]() {
		m_canceled = true;
		m_update.cancel();
	});

	m_update.download(info, QStandardPaths::writableLocation(QStandardPaths::TempLocation));
}



void UpdateChecker::closeProgress()
{
	if (m_progress)
	{
		// closing the dialog must not count as canceling
		m_progress->disconnect(this);
		m_progress->hide();
		m_progress->deleteLater();
	}
}



void UpdateChecker::install(const QString& fileName)
{
	closeProgress();

	// refuses to close if e.g. the screens are still locked
	if (m_canceled || m_mainWindow->close() == false)
	{
		QFile::remove(fileName);
		return;
	}

	// Windows asks for permission
	if (QDesktopServices::openUrl(QUrl::fromLocalFile(fileName)) == false)
	{
		vCritical() << "could not start" << fileName;
	}
}
