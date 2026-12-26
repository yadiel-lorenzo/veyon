// SPDX-FileCopyrightText: 2018-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QSettings>
#include <QTimer>

#include "FileTransferController.h"
#include "FileTransferDialog.h"
#include "FileTransferListModel.h"

#include "ui_FileTransferDialog.h"

namespace {

enum AfterTransfer {
	DoNothing,
	OpenFile,
	OpenFolder
};

QString otherFolder()
{
	return QStringLiteral("OTHER");
}

QSettings* createSettings(QObject* parent)
{
	return new QSettings(QSettings::UserScope, QStringLiteral("Veyon Solutions"), QStringLiteral("Veyon File Transfer"), parent);
}

}


FileTransferDialog::FileTransferDialog(FileTransferController* controller, QWidget* parent) :
	QDialog(parent),
	ui(new Ui::FileTransferDialog),
	m_controller(controller),
	m_listModel(new FileTransferListModel(m_controller, this))
{
	ui->setupUi(this);
	ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Send"));

	// the placeholders are resolved on the computers of the students
	ui->destination->addItem(tr("Desktop"), QStringLiteral("%DESKTOP%"));
	ui->destination->addItem(tr("Documents"), QStringLiteral("%DOCUMENTS%"));
	ui->destination->addItem(tr("Downloads"), QStringLiteral("%DOWNLOADS%"));
	ui->destination->addItem(tr("Default folder"), QString());
	ui->destination->addItem(tr("Other folder..."), otherFolder());

	ui->afterTransfer->addItem(tr("Do nothing"), DoNothing);
	ui->afterTransfer->addItem(tr("Open the file"), OpenFile);
	ui->afterTransfer->addItem(tr("Open the folder"), OpenFolder);

	ui->fileListView->setModel(m_listModel);
	ui->progressBar->hide();
	ui->statusLabel->clear();

	setAcceptDrops(true);

	connect(ui->destination, &QComboBox::currentIndexChanged, this, &FileTransferDialog::updateControls);
	connect(ui->addFilesButton, &QPushButton::clicked, this, &FileTransferDialog::browse);

	connect(m_controller, &FileTransferController::progressChanged,
			this, &FileTransferDialog::updateProgress);

	connect(m_controller, &FileTransferController::finished,
			this, &FileTransferDialog::finish);

	connect(m_controller, &FileTransferController::errorOccurred,
			this, &FileTransferDialog::reportError);

	loadSettings();
	updateControls();
}



FileTransferDialog::~FileTransferDialog()
{
	delete ui;

	delete m_listModel;
}



void FileTransferDialog::dragEnterEvent(QDragEnterEvent* event)
{
	if (event->mimeData()->hasUrls() && m_controller->isRunning() == false)
	{
		event->acceptProposedAction();
	}
}



void FileTransferDialog::dropEvent(QDropEvent* event)
{
	QStringList files;
	const auto urls = event->mimeData()->urls();
	for (const auto& url : urls)
	{
		if (QFileInfo(url.toLocalFile()).isFile())
		{
			files.append(url.toLocalFile());
		}
	}

	addFiles(files);
	event->acceptProposedAction();
}



void FileTransferDialog::accept()
{
	saveSettings();

	FileTransferController::Flags flags(FileTransferController::Transfer);

	switch (ui->afterTransfer->currentData().toInt())
	{
	case OpenFile:
		flags |= FileTransferController::OpenFilesInApplication;
		break;
	case OpenFolder:
		flags |= FileTransferController::OpenTransferFolder;
		break;
	default:
		break;
	}

	if (ui->overwriteExistingFiles->isChecked())
	{
		flags |= FileTransferController::OverwriteExistingFiles;
	}

	const auto destination = ui->destination->currentData().toString();
	m_controller->setDestinationDirectory(destination == otherFolder() ? ui->otherDestination->text().trimmed() : destination);

	ui->options->setDisabled(true);
	ui->addFilesButton->setDisabled(true);
	ui->buttonBox->setStandardButtons(QDialogButtonBox::Cancel);
	ui->progressBar->show();
	ui->statusLabel->setText(tr("Sending..."));

	m_controller->setFlags(flags);
	m_controller->start();
}



void FileTransferDialog::reject()
{
	if (m_controller->isRunning())
	{
		m_controller->stop();
	}

	QDialog::reject();
}



void FileTransferDialog::finish()
{
	// the close button triggers reject()
	ui->buttonBox->setStandardButtons(QDialogButtonBox::Close);

	if (m_failed)
	{
		ui->statusLabel->setText(tr("Finished with errors"));
	}
	else
	{
		ui->statusLabel->setText(tr("Done! The files have been sent."));
		QTimer::singleShot(AutoCloseDelay, this, &QDialog::close);
	}
}



void FileTransferDialog::browse()
{
	const auto files = m_controller->files();
	addFiles(QFileDialog::getOpenFileNames(this, tr("Select files"),
										   files.isEmpty() ? QString() : QFileInfo(files.constFirst()).absolutePath()));
}



void FileTransferDialog::addFiles(const QStringList& files)
{
	if (files.isEmpty() || m_controller->isRunning())
	{
		return;
	}

	auto allFiles = m_controller->files() + files;
	allFiles.removeDuplicates();
	m_controller->setFiles(allFiles);
}



void FileTransferDialog::updateControls()
{
	const auto other = ui->destination->currentData().toString() == otherFolder();
	ui->otherDestination->setVisible(other);
	if (other)
	{
		ui->otherDestination->setFocus();
	}
}



void FileTransferDialog::loadSettings()
{
	const auto settings = createSettings(this);
	ui->destination->setCurrentIndex(qMax(0, ui->destination->findData(settings->value(QStringLiteral("Destination"), QStringLiteral("%DESKTOP%")))));
	ui->otherDestination->setText(settings->value(QStringLiteral("OtherDestination")).toString());
	ui->afterTransfer->setCurrentIndex(qMax(0, ui->afterTransfer->findData(settings->value(QStringLiteral("AfterTransfer"), DoNothing).toInt())));
}



void FileTransferDialog::saveSettings()
{
	const auto settings = createSettings(this);
	settings->setValue(QStringLiteral("Destination"), ui->destination->currentData());
	settings->setValue(QStringLiteral("OtherDestination"), ui->otherDestination->text().trimmed());
	settings->setValue(QStringLiteral("AfterTransfer"), ui->afterTransfer->currentData());
}



void FileTransferDialog::updateProgress(int progress)
{
	ui->progressBar->setValue(progress);
}



void FileTransferDialog::reportError(const QString& message)
{
	m_failed = true;
	QMessageBox::critical(this, tr("File transfer error"), message);
}
