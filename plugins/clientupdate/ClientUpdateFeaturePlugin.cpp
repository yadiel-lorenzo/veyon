// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>
#include <QDir>
#include <QProcess>

#include "ClientUpdateDialog.h"
#include "ClientUpdateFeaturePlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


ClientUpdateFeaturePlugin::ClientUpdateFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_updateFeature(QStringLiteral("UpdateComputers"),
					Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
					updateFeatureUid(), Feature::Uid(),
					tr("Update PCs"), {},
					tr("Install the newest version of Veyon on the computers."),
					QStringLiteral(":/powercontrol/system-reboot.png")),
	m_features({m_updateFeature})
{
	if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		// installers of finished updates
		QDir(updateDirectory()).removeRecursively();
	}
}



bool ClientUpdateFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
											   const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (featureUid != m_updateFeature.uid() || operation != Operation::Start)
	{
		return false;
	}

	sendFeatureMessage(FeatureMessage{featureUid, Command::Update}, computerControlInterfaces);

	return true;
}



bool ClientUpdateFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
											 const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() != m_updateFeature.uid())
	{
		return false;
	}

	// Veyon Master updates the teacher's own computer
	auto computers = computerControlInterfaces;
	computers.removeLocalHostInterfaces();

	delete m_dialog;
	m_dialog = new ClientUpdateDialog(computers, master.mainWindow());
	m_dialog->setAttribute(Qt::WA_DeleteOnClose);
	m_dialog->show();

	return true;
}



bool ClientUpdateFeaturePlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
													 const FeatureMessage& message)
{
	if (message.featureUid() == m_updateFeature.uid() && message.command<Command>() == Command::ReportState)
	{
		if (m_dialog)
		{
			m_dialog->updateComputer(computerControlInterface, message);
		}
		return true;
	}

	return false;
}



bool ClientUpdateFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
													 const FeatureMessage& message)
{
	if (message.featureUid() != m_updateFeature.uid())
	{
		return false;
	}

	switch (message.command<Command>())
	{
	case Command::Update:
		startUpdate();
		break;
	case Command::QueryState:
		break;
	default:
		return false;
	}

	FeatureMessage reply{m_updateFeature.uid(), Command::ReportState};
	reply.addArgument(Argument::Version, SoftwareUpdate::currentVersion().toString())
		.addArgument(Argument::State, int(m_state))
		.addArgument(Argument::Details, m_details);
	server.sendFeatureMessageReply(messageContext, reply);

	return true;
}



void ClientUpdateFeaturePlugin::startUpdate()
{
	if (m_state == State::Checking || m_state == State::Downloading || m_state == State::Installing)
	{
		return;
	}

	if (m_update == nullptr)
	{
		m_update = new SoftwareUpdate(this);

		connect(m_update, &SoftwareUpdate::checked, this, [this](const SoftwareUpdate::Info& info, const QString& error) {
			if (error.isEmpty() == false)
			{
				setState(State::Failed, error);
			}
			else if (info.isNewer() == false)
			{
				setState(State::UpToDate);
			}
			else
			{
				setState(State::Downloading, QStringLiteral("0"));
				m_update->download(info, updateDirectory());
			}
		});
		connect(m_update, &SoftwareUpdate::progressChanged, this, [this](int percent) { m_details = QString::number(percent); });
		connect(m_update, &SoftwareUpdate::failed, this, [this](const QString& error) { setState(State::Failed, error); });
		connect(m_update, &SoftwareUpdate::downloaded, this, &ClientUpdateFeaturePlugin::install);
	}

	setState(State::Checking);
	m_update->check();
}



// The installer replaces the running service including this process, keeps the settings and starts
// the new version.
void ClientUpdateFeaturePlugin::install(const QString& fileName)
{
	QStringList arguments{QStringLiteral("/S")};
	if (QFile::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/veyon-master.exe")) == false)
	{
		arguments.append(QStringLiteral("/NoMaster"));
	}

	if (QProcess::startDetached(fileName, arguments, QFileInfo(fileName).absolutePath()))
	{
		setState(State::Installing);
	}
	else
	{
		setState(State::Failed, tr("The installer could not be started."));
	}
}



void ClientUpdateFeaturePlugin::setState(State state, const QString& details)
{
	m_state = state;
	m_details = details;

	if (state == State::Failed)
	{
		vWarning() << "update failed:" << details;
	}
}



// next to the program directory since only administrators may write there
QString ClientUpdateFeaturePlugin::updateDirectory()
{
#ifdef Q_OS_WIN
	return QDir::cleanPath(QCoreApplication::applicationDirPath() + QStringLiteral("/../VeyonUpdate"));
#else
	return QStringLiteral("/var/lib/veyon-update");
#endif
}
