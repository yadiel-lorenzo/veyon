// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSet>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "ReceivedFilesWindow.h"


ReceivedFilesWindow::ReceivedFilesWindow(HandInReceiver* receiver, QWidget* parent) :
	QDialog(parent),
	m_receiver(receiver),
	m_folder(new QLineEdit(QDir::toNativeSeparators(receiver->folder()), this)),
	m_list(new QTreeWidget(this)),
	m_summary(new QLabel(this))
{
	setWindowTitle(tr("Hand in"));
	resize(720, 500);

	m_folder->setReadOnly(true);

	auto hint = new QLabel(tr("Students click the Veyon icon next to the clock and choose \"Hand in files\". Their names are added to the file names."), this);
	hint->setWordWrap(true);

	auto browseButton = new QPushButton(tr("Change..."), this);
	auto openButton = new QPushButton(tr("Open folder"), this);
	connect(browseButton, &QPushButton::clicked, this, &ReceivedFilesWindow::browse);
	connect(openButton, &QPushButton::clicked, this, &ReceivedFilesWindow::openFolder);

	auto folderLayout = new QHBoxLayout;
	folderLayout->addWidget(new QLabel(tr("Save in:"), this));
	folderLayout->addWidget(m_folder, 1);
	folderLayout->addWidget(browseButton);
	folderLayout->addWidget(openButton);

	m_list->setHeaderLabels({tr("Student"), tr("File"), tr("Size"), tr("Time")});
	m_list->setRootIsDecorated(false);
	m_list->setUniformRowHeights(true);
	m_list->header()->resizeSection(0, 200);
	m_list->header()->resizeSection(1, 270);
	m_list->header()->resizeSection(2, 90);
	m_list->setSortingEnabled(true);
	m_list->sortByColumn(0, Qt::AscendingOrder);
	m_list->setToolTip(tr("Double-click a file to show its folder"));
	connect(m_list, &QTreeWidget::itemDoubleClicked, this, [](QTreeWidgetItem* item) {
		// do not open files of students directly
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(item->data(0, Qt::UserRole).toString()).absolutePath()));
	});

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
	auto stopButton = buttonBox->addButton(tr("Stop hand in"), QDialogButtonBox::ActionRole);
	connect(stopButton, &QPushButton::clicked, m_receiver, &HandInReceiver::stop);
	connect(m_receiver, &HandInReceiver::activeChanged, this, [this, stopButton]() {
		stopButton->setEnabled(m_receiver->isActive());
		m_folder->setText(QDir::toNativeSeparators(m_receiver->folder()));
		m_list->clear();
		for (const auto& file : m_receiver->files())
		{
			addFile(file);
		}
		updateSummary();
	});
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(hint);
	layout->addLayout(folderLayout);
	layout->addWidget(m_list, 1);
	layout->addWidget(m_summary);
	layout->addWidget(buttonBox);

	for (const auto& file : m_receiver->files())
	{
		addFile(file);
	}
	updateSummary();

	connect(m_receiver, &HandInReceiver::fileReceived, this, [this](const HandInReceiver::ReceivedFile& file) {
		addFile(file);
		updateSummary();
	});
}



void ReceivedFilesWindow::addFile(const HandInReceiver::ReceivedFile& file)
{
	auto item = new QTreeWidgetItem(m_list, {file.student, file.fileName, QLocale().formattedDataSize(file.size),
											 file.time.toString(QStringLiteral("HH:mm:ss"))});
	item->setData(0, Qt::UserRole, file.path);
}



void ReceivedFilesWindow::browse()
{
	const auto folder = QFileDialog::getExistingDirectory(this, tr("Folder for the files of students"), m_receiver->folder());
	if (folder.isEmpty() == false)
	{
		m_receiver->setFolder(folder);
		m_folder->setText(QDir::toNativeSeparators(folder));
	}
}



void ReceivedFilesWindow::openFolder()
{
	QDir().mkpath(m_receiver->folder());
	QDesktopServices::openUrl(QUrl::fromLocalFile(m_receiver->folder()));
}



void ReceivedFilesWindow::updateSummary()
{
	QSet<QUuid> computers;
	for (const auto& file : m_receiver->files())
	{
		computers.insert(file.computer);
	}
	const auto summary = tr("%1 of %2 computers have handed in files (%3 files)").arg(computers.size()).arg(m_receiver->computerCount()).arg(m_receiver->files().size());
	m_summary->setText(m_receiver->isActive() ? summary : tr("Hand in is closed. %1").arg(summary));
}
