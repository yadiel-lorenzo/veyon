// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QMimeData>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "HandInFeaturePlugin.h"
#include "HandInStudentWindow.h"
#include "PlatformCoreFunctions.h"
#include "VeyonWorkerInterface.h"

using Argument = HandInFeaturePlugin::Argument;
using Command = HandInFeaturePlugin::Command;

namespace {

enum ItemState {
	Ready,
	Sent,
	Failed
};

constexpr int StateRole = Qt::UserRole + 1;

}


HandInStudentWindow::HandInStudentWindow(VeyonWorkerInterface& worker) :
	m_worker(worker),
	m_list(new QTreeWidget(this)),
	m_browseButton(new QPushButton(tr("Choose files..."), this)),
	m_sendButton(new QPushButton(tr("Hand in"), this)),
	m_progress(new QProgressBar(this)),
	m_status(new QLabel(this))
{
	qApp->setQuitOnLastWindowClosed(false);

	setWindowTitle(tr("Hand in files"));
	resize(520, 380);
	setAcceptDrops(true);

	auto title = new QLabel(tr("Choose the files you want to hand in."), this);
	auto font = title->font();
	font.setPointSize(font.pointSize() + 2);
	font.setBold(true);
	title->setFont(font);
	title->setWordWrap(true);

	m_list->setHeaderLabels({tr("File"), tr("Status")});
	m_list->setRootIsDecorated(false);
	m_list->setUniformRowHeights(true);
	m_list->setSelectionMode(QAbstractItemView::NoSelection);
	m_list->header()->resizeSection(0, 270);

	m_status->setWordWrap(true);
	m_sendButton->setDefault(true);

	auto buttonLayout = new QHBoxLayout;
	buttonLayout->addWidget(m_browseButton);
	buttonLayout->addStretch(1);
	buttonLayout->addWidget(m_sendButton);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(18, 18, 18, 18);
	layout->setSpacing(10);
	layout->addWidget(title);
	layout->addWidget(m_list, 1);
	layout->addWidget(m_progress);
	layout->addWidget(m_status);
	layout->addLayout(buttonLayout);

	connect(m_browseButton, &QPushButton::clicked, this, &HandInStudentWindow::browse);
	connect(m_sendButton, &QPushButton::clicked, this, &HandInStudentWindow::send);

	m_timeoutTimer.setSingleShot(true);
	connect(&m_timeoutTimer, &QTimer::timeout, this, [this]() {
		finishFile(false, tr("Your teacher's computer does not answer"));
	});

	updateControls();
}



void HandInStudentWindow::handleMessage(const FeatureMessage& message)
{
	if (message.command<Command>() == Command::ShowWindow)
	{
		showNormal();
		VeyonCore::platform().coreFunctions().raiseWindow(this, false);

		// files chosen in Windows Explorer are sent right away
		auto files = message.argument(Argument::Files).toStringList();
		files.removeIf([](const QString& file) { return QFileInfo(file).isFile() == false; });
		if (files.isEmpty() == false)
		{
			m_shared = true;
			addFiles(files);
			if (m_currentItem == nullptr)
			{
				send();
			}
		}
		return;
	}

	if (m_currentItem == nullptr || message.argument(Argument::TransferId).toUuid() != m_transferId)
	{
		return;
	}

	switch (message.command<Command>())
	{
	case Command::Acknowledge:
		if (m_started)
		{
			--m_unacknowledged;
		}
		m_started = true;
		sendData();
		break;
	case Command::Wait:
		m_currentItem->setText(1, tr("Waiting for your teacher..."));
		m_timeoutTimer.start(DecisionTimeout);
		break;
	case Command::Stored:
		finishFile(true, tr("Sent"));
		break;
	case Command::Reject:
		finishFile(false, message.argument(Argument::Text).toString().left(200));
		break;
	case Command::NoTeacher:
		finishFile(false, tr("Your teacher is not connected"));
		break;
	default:
		break;
	}
}



void HandInStudentWindow::closeEvent(QCloseEvent* event)
{
	// keep sending in the background
	if (m_currentItem)
	{
		event->ignore();
		showMinimized();
		return;
	}

	event->accept();
	QCoreApplication::quit();
}



void HandInStudentWindow::dragEnterEvent(QDragEnterEvent* event)
{
	if (event->mimeData()->hasUrls())
	{
		event->acceptProposedAction();
	}
}



void HandInStudentWindow::dropEvent(QDropEvent* event)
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
}



void HandInStudentWindow::browse()
{
	addFiles(QFileDialog::getOpenFileNames(this, tr("Choose files"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)));
}



void HandInStudentWindow::addFiles(const QStringList& files)
{
	for (const auto& file : files)
	{
		auto item = new QTreeWidgetItem(m_list, {QFileInfo(file).fileName(), tr("Ready")});
		item->setToolTip(0, file);
		item->setData(0, Qt::UserRole, file);
		item->setData(0, StateRole, Ready);
	}
	updateControls();
}



void HandInStudentWindow::send()
{
	// try again to send files which could not be sent before
	for (int i = 0; i < m_list->topLevelItemCount(); ++i)
	{
		const auto item = m_list->topLevelItem(i);
		if (item->data(0, StateRole).toInt() == Failed)
		{
			item->setData(0, StateRole, Ready);
			item->setText(1, tr("Ready"));
			item->setForeground(1, palette().brush(QPalette::Text));
		}
	}
	m_status->clear();
	sendNextFile();
}



void HandInStudentWindow::sendNextFile()
{
	m_currentItem = nullptr;
	for (int i = 0; i < m_list->topLevelItemCount() && m_currentItem == nullptr; ++i)
	{
		if (m_list->topLevelItem(i)->data(0, StateRole).toInt() == Ready)
		{
			m_currentItem = m_list->topLevelItem(i);
		}
	}

	updateControls();

	if (m_currentItem == nullptr)
	{
		return;
	}

	m_transferId = QUuid::createUuid();
	m_unacknowledged = 0;
	m_started = false;
	m_file.setFileName(m_currentItem->data(0, Qt::UserRole).toString());

	if (m_file.open(QFile::ReadOnly) == false)
	{
		finishFile(false, tr("Close the file and try again"));
		return;
	}

	m_size = m_file.size();
	if (m_size > HandInFeaturePlugin::MaximumFileSize)
	{
		finishFile(false, tr("The file is too big"));
		return;
	}

	m_currentItem->setText(1, tr("Sending..."));
	m_progress->setValue(0);
	m_timeoutTimer.start(Timeout);
	m_worker.sendFeatureMessageReply(FeatureMessage{HandInFeaturePlugin::handInFeatureUid(), Command::StartFile}
										 .addArgument(Argument::TransferId, m_transferId)
										 .addArgument(Argument::FileName, QFileInfo(m_file).fileName())
										 .addArgument(Argument::Size, m_size)
										 .addArgument(Argument::Shared, m_shared));
}



void HandInStudentWindow::sendData()
{
	m_currentItem->setText(1, tr("Sending..."));
	m_timeoutTimer.start(Timeout);

	while (m_unacknowledged < HandInFeaturePlugin::Window && m_file.pos() < m_size)
	{
		const auto data = m_file.read(qMin<qint64>(HandInFeaturePlugin::ChunkSize, m_size - m_file.pos()));
		if (data.isEmpty())
		{
			m_worker.sendFeatureMessageReply(FeatureMessage{HandInFeaturePlugin::handInFeatureUid(), Command::CancelFile}
												 .addArgument(Argument::TransferId, m_transferId));
			finishFile(false, tr("The file could not be read"));
			return;
		}
		m_worker.sendFeatureMessageReply(FeatureMessage{HandInFeaturePlugin::handInFeatureUid(), Command::SendData}
											 .addArgument(Argument::TransferId, m_transferId)
											 .addArgument(Argument::Data, data));
		++m_unacknowledged;
	}

	m_progress->setValue(m_size > 0 ? int(m_file.pos() * 100 / m_size) : 100);

	if (m_unacknowledged == 0)
	{
		m_worker.sendFeatureMessageReply(FeatureMessage{HandInFeaturePlugin::handInFeatureUid(), Command::FinishFile}
											 .addArgument(Argument::TransferId, m_transferId));
	}
}



void HandInStudentWindow::finishFile(bool success, const QString& text)
{
	m_timeoutTimer.stop();
	m_file.close();

	m_currentItem->setData(0, StateRole, success ? Sent : Failed);
	m_currentItem->setText(1, success ? QStringLiteral("\u2713 ") + text : text);
	m_currentItem->setToolTip(1, text);
	m_currentItem->setForeground(1, success ? QColor(22, 163, 74) : QColor(220, 38, 38));

	if (success)
	{
		m_status->setText(tr("Your teacher received your files."));
	}
	else
	{
		m_status->setText(text);
	}

	QTimer::singleShot(0, this, &HandInStudentWindow::sendNextFile);
}



void HandInStudentWindow::updateControls()
{
	auto unsent = 0;
	for (int i = 0; i < m_list->topLevelItemCount(); ++i)
	{
		unsent += m_list->topLevelItem(i)->data(0, StateRole).toInt() != Sent ? 1 : 0;
	}

	m_browseButton->setEnabled(m_currentItem == nullptr);
	m_sendButton->setEnabled(m_currentItem == nullptr && unsent > 0);
	m_progress->setVisible(m_currentItem != nullptr);
}
