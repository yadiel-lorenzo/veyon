// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "ClientUpdateFeaturePlugin.h"
#include "FeatureMessage.h"
#include "WindowsUpdateDialog.h"

using Argument = ClientUpdateFeaturePlugin::Argument;
using Command = ClientUpdateFeaturePlugin::Command;


WindowsUpdateDialog::WindowsUpdateDialog(const ComputerControlInterfaceList& computers, QWidget* parent) :
	QDialog(parent),
	m_summary(new QLabel(this)),
	m_list(new QTreeWidget(this)),
	m_installButton(new QPushButton(tr("Install updates"), this))
{
	setWindowTitle(tr("Windows Update"));
	resize(620, 560);

	m_summary->setWordWrap(true);

	m_list->setHeaderLabels({tr("Computer"), tr("Status")});
	m_list->setRootIsDecorated(false);
	m_list->setUniformRowHeights(true);
	m_list->setSelectionMode(QAbstractItemView::NoSelection);
	m_list->header()->resizeSection(0, 180);

	for (const auto& computer : computers)
	{
		Entry entry;
		entry.computer = computer;
		entry.item = new QTreeWidgetItem(m_list, {computer->computer().displayName()});
		m_entries.append(entry);
	}
	m_list->sortItems(0, Qt::AscendingOrder);

	connect(m_installButton, &QPushButton::clicked, this, &WindowsUpdateDialog::install);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
	buttonBox->addButton(m_installButton, QDialogButtonBox::ActionRole);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	m_installButton->setDefault(true);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(m_summary);
	layout->addWidget(m_list, 1);
	layout->addWidget(buttonBox);

	connect(&m_queryTimer, &QTimer::timeout, this, &WindowsUpdateDialog::query);
	m_queryTimer.start(QueryInterval);
	query();
}



void WindowsUpdateDialog::updateComputer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message)
{
	static const QColor green(22, 163, 74);
	static const QColor orange(217, 119, 6);
	static const QColor red(220, 38, 38);

	for (auto& entry : m_entries)
	{
		if (entry.computer != computer)
		{
			continue;
		}

		entry.unansweredQueries = 0;
		entry.state = WindowsUpdate::State(message.argument(Argument::State).toInt());

		const auto details = message.argument(Argument::Details).toString().left(200);
		const auto number = details.section(QLatin1Char('/'), 0, 0).toInt();
		const auto count = details.section(QLatin1Char('/'), 1, 1).toInt();

		switch (entry.state)
		{
		case WindowsUpdate::State::Searching:
			setStatus(entry, tr("Looking for updates..."));
			break;
		case WindowsUpdate::State::Found:
			setStatus(entry, details == QStringLiteral("1") ? tr("1 update available") : tr("%1 updates available").arg(details), orange);
			break;
		case WindowsUpdate::State::Downloading:
			setStatus(entry, tr("Downloading %1 of %2").arg(number).arg(count));
			break;
		case WindowsUpdate::State::Installing:
			setStatus(entry, tr("Installing %1 of %2").arg(number).arg(count));
			break;
		case WindowsUpdate::State::UpToDate:
			setStatus(entry, tr("Up to date"), green);
			break;
		case WindowsUpdate::State::RestartRequired:
			setStatus(entry, tr("Restart the computer to finish"), orange);
			break;
		case WindowsUpdate::State::Failed:
			setStatus(entry, tr("Failed: %1").arg(details), red);
			entry.item->setToolTip(1, details);
			break;
		case WindowsUpdate::State::Idle:
			break;
		}
	}

	updateSummary();
}



void WindowsUpdateDialog::query()
{
	for (auto& entry : m_entries)
	{
		if (entry.computer->state() != ComputerControlInterface::State::Connected)
		{
			setStatus(entry, tr("Not connected"));
			entry.state = WindowsUpdate::State::Idle;
			entry.asked = false;
			entry.unansweredQueries = 0;
			continue;
		}

		if (++entry.unansweredQueries > MaximumUnansweredQueries)
		{
			setStatus(entry, tr("Too old: use Update Veyon first"), QColor(217, 119, 6));
		}
		else if (entry.asked == false)
		{
			setStatus(entry, tr("Looking for updates..."));
		}

		// a search or an installation which is already running continues
		const auto command = entry.asked ? Command::QueryState : Command::Check;
		entry.asked = true;
		entry.computer->sendFeatureMessage(FeatureMessage{ClientUpdateFeaturePlugin::windowsUpdateFeatureUid(), command});
	}

	updateSummary();
}



void WindowsUpdateDialog::install()
{
	if (QMessageBox::question(this, windowTitle(),
							  tr("Install the updates now? The computers may be slow meanwhile and it can take a long time. They are not restarted.")) != QMessageBox::Yes)
	{
		return;
	}

	for (auto& entry : m_entries)
	{
		if (entry.computer->state() == ComputerControlInterface::State::Connected && entry.state == WindowsUpdate::State::Found)
		{
			entry.state = WindowsUpdate::State::Searching;
			setStatus(entry, tr("Starting..."));
			entry.computer->sendFeatureMessage(FeatureMessage{ClientUpdateFeaturePlugin::windowsUpdateFeatureUid(), Command::Update});
		}
	}
	updateSummary();
}



void WindowsUpdateDialog::updateSummary()
{
	const auto count = [this](WindowsUpdate::State state) {
		return std::count_if(m_entries.begin(), m_entries.end(), [state](const Entry& entry) { return entry.state == state; });
	};

	const auto found = count(WindowsUpdate::State::Found);
	const auto restart = count(WindowsUpdate::State::RestartRequired);

	m_installButton->setEnabled(found > 0);
	m_installButton->setText(found == 0 ? tr("Install updates") : found == 1 ? tr("Install on 1 PC") : tr("Install on %1 PCs").arg(found));

	if (count(WindowsUpdate::State::Searching) > 0)
	{
		m_summary->setText(tr("Looking for updates of Windows. This can take a few minutes."));
	}
	else if (count(WindowsUpdate::State::Downloading) + count(WindowsUpdate::State::Installing) > 0)
	{
		m_summary->setText(tr("The updates are being installed. You can close this window. Do not turn off the computers or block the Internet until they are done."));
	}
	else if (restart > 0)
	{
		m_summary->setText(tr("Restart the computers which need it when the students are done."));
	}
	else
	{
		m_summary->setText(tr("The computers are never restarted without you."));
	}
}



void WindowsUpdateDialog::setStatus(const Entry& entry, const QString& text, const QColor& color)
{
	entry.item->setText(1, text);
	entry.item->setForeground(1, color.isValid() ? QBrush(color) : palette().brush(QPalette::Text));
}
