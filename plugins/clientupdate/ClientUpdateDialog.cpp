// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "ClientUpdateDialog.h"
#include "ClientUpdateFeaturePlugin.h"
#include "FeatureMessage.h"

using Argument = ClientUpdateFeaturePlugin::Argument;
using Command = ClientUpdateFeaturePlugin::Command;
using State = ClientUpdateFeaturePlugin::State;


ClientUpdateDialog::ClientUpdateDialog(const ComputerControlInterfaceList& computers, QWidget* parent) :
	QDialog(parent),
	m_summary(new QLabel(tr("Looking for the newest version..."), this)),
	m_list(new QTreeWidget(this)),
	m_updateButton(new QPushButton(tr("Update"), this))
{
	setWindowTitle(tr("Update PCs"));
	resize(620, 560);

	m_summary->setWordWrap(true);

	m_list->setHeaderLabels({tr("Computer"), tr("Version"), tr("Status")});
	m_list->setRootIsDecorated(false);
	m_list->setUniformRowHeights(true);
	m_list->setSelectionMode(QAbstractItemView::NoSelection);
	m_list->header()->resizeSection(0, 160);
	m_list->header()->resizeSection(1, 120);

	for (const auto& computer : computers)
	{
		Entry entry;
		entry.computer = computer;
		entry.item = new QTreeWidgetItem(m_list, {computer->computer().displayName()});
		m_entries.append(entry);
	}
	m_list->sortItems(0, Qt::AscendingOrder);

	m_updateButton->setEnabled(false);
	connect(m_updateButton, &QPushButton::clicked, this, &ClientUpdateDialog::startUpdate);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
	buttonBox->addButton(m_updateButton, QDialogButtonBox::ActionRole);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	m_updateButton->setDefault(true);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(m_summary);
	layout->addWidget(m_list, 1);
	layout->addWidget(buttonBox);

	connect(&m_update, &SoftwareUpdate::checked, this, [this](const SoftwareUpdate::Info& info, const QString& error) {
		if (error.isEmpty())
		{
			m_newestVersion = info.version;
			updateSummary();
		}
		else
		{
			m_summary->setText(tr("Could not look for the newest version: %1").arg(error));
		}
	});
	m_update.check();

	connect(&m_queryTimer, &QTimer::timeout, this, &ClientUpdateDialog::query);
	m_queryTimer.start(QueryInterval);
	query();
}



void ClientUpdateDialog::updateComputer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message)
{
	for (auto& entry : m_entries)
	{
		if (entry.computer != computer)
		{
			continue;
		}

		entry.unansweredQueries = 0;
		entry.version = QVersionNumber::fromString(message.argument(Argument::Version).toString());
		entry.item->setText(1, entry.version.toString());

		const auto details = message.argument(Argument::Details).toString().left(200);
		switch (State(message.argument(Argument::State).toInt()))
		{
		case State::Checking:
			setStatus(entry, tr("Starting..."));
			break;
		case State::Downloading:
			setStatus(entry, tr("Downloading (%1%)").arg(details.toInt()));
			break;
		case State::Installing:
			setStatus(entry, tr("Installing..."));
			break;
		case State::Failed:
			setStatus(entry, tr("Failed: %1").arg(details), QColor(220, 38, 38));
			break;
		default:
			if (m_newestVersion.isNull() || needsUpdate(entry))
			{
				setStatus(entry, m_newestVersion.isNull() ? QString{} : tr("Update available"));
			}
			else
			{
				setStatus(entry, entry.requested ? tr("Updated") : tr("Up to date"), QColor(22, 163, 74));
			}
			break;
		}
	}

	updateSummary();
}



void ClientUpdateDialog::query()
{
	for (auto& entry : m_entries)
	{
		if (entry.computer->state() != ComputerControlInterface::State::Connected)
		{
			// the computer cannot be reached for a while when the new version is being installed
			setStatus(entry, entry.requested ? tr("Installing...") : tr("Not connected"));
			entry.unansweredQueries = 0;
			continue;
		}

		if (++entry.unansweredQueries > MaximumUnansweredQueries)
		{
			setStatus(entry, tr("Too old: install the new version by hand once"), QColor(217, 119, 6));
		}
		entry.computer->sendFeatureMessage(FeatureMessage{ClientUpdateFeaturePlugin::updateFeatureUid(), Command::QueryState});
	}

	updateSummary();
}



void ClientUpdateDialog::startUpdate()
{
	if (QMessageBox::question(this, windowTitle(),
							  tr("Update these computers now? You cannot see or control them for a minute or two. Do not start this during an exam.")) != QMessageBox::Yes)
	{
		return;
	}

	for (auto& entry : m_entries)
	{
		if (entry.computer->state() == ComputerControlInterface::State::Connected && needsUpdate(entry))
		{
			entry.requested = true;
			setStatus(entry, tr("Starting..."));
			entry.computer->sendFeatureMessage(FeatureMessage{ClientUpdateFeaturePlugin::updateFeatureUid(), Command::Update});
		}
	}
}



void ClientUpdateDialog::updateSummary()
{
	if (m_newestVersion.isNull())
	{
		return;
	}

	auto count = 0;
	for (const auto& entry : std::as_const(m_entries))
	{
		count += entry.computer->state() == ComputerControlInterface::State::Connected && needsUpdate(entry) ? 1 : 0;
	}

	m_updateButton->setEnabled(count > 0);
	m_updateButton->setText(count > 0 ? tr("Update %1 PCs").arg(count) : tr("Update"));
	m_summary->setText(tr("Newest version: %1. Each computer downloads it from the Internet, so the Internet must not be blocked.").arg(m_newestVersion.toString()));
}



void ClientUpdateDialog::setStatus(const Entry& entry, const QString& text, const QColor& color)
{
	entry.item->setText(2, text);
	entry.item->setForeground(2, color.isValid() ? QBrush(color) : palette().brush(QPalette::Text));
}



bool ClientUpdateDialog::needsUpdate(const Entry& entry) const
{
	return entry.version.isNull() == false && m_newestVersion > entry.version;
}
