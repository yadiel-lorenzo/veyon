// SPDX-License-Identifier: GPL-2.0-or-later

#include <QMessageBox>
#include <QPushButton>

#include "CloseProgramsFeaturePlugin.h"
#include "VeyonMasterInterface.h"


CloseProgramsFeaturePlugin::CloseProgramsFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_closeProgramsFeature(QStringLiteral("ClosePrograms"),
						   Feature::Flag::Action | Feature::Flag::AllComponents,
						   Feature::Uid("c27f4e90-1d8b-4a36-9f52-e06b8d73a1c4"), Feature::Uid(),
						   tr("Close programs"), {},
						   tr("Close all open programs of the students. Windows and Veyon keep running.")),
	m_features({m_closeProgramsFeature})
{
}



bool CloseProgramsFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
												const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (featureUid != m_closeProgramsFeature.uid() || operation != Operation::Start)
	{
		return false;
	}

	sendFeatureMessage(FeatureMessage{featureUid, FeatureMessage::Command::Default}
						   .addArgument(Argument::Force, arguments.value(argToString(Argument::Force)).toBool()),
					   computerControlInterfaces);

	return true;
}



bool CloseProgramsFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
											  const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() != m_closeProgramsFeature.uid())
	{
		return false;
	}

	// never close the programs of the teacher
	auto computers = computerControlInterfaces;
	computers.removeLocalHostInterfaces();
	computers.erase(std::remove_if(computers.begin(), computers.end(), [](const ComputerControlInterface::Pointer& computer) {
						return computer->state() != ComputerControlInterface::State::Connected;
					}),
					computers.end());

	if (computers.isEmpty())
	{
		QMessageBox::information(master.mainWindow(), tr("Close programs"), tr("No computer of a student is connected."));
		return true;
	}

	QMessageBox messageBox(QMessageBox::Question, tr("Close programs"),
						   tr("Close all open programs on %n computer(s)?", nullptr, int(computers.size())), QMessageBox::Cancel, master.mainWindow());
	messageBox.setInformativeText(tr("Let students save: programs like Word ask before closing.\n"
									 "Close now: work which has not been saved is lost."));
	const auto closeButton = messageBox.addButton(tr("Let students save"), QMessageBox::AcceptRole);
	const auto forceButton = messageBox.addButton(tr("Close now"), QMessageBox::DestructiveRole);
	messageBox.setDefaultButton(closeButton);
	messageBox.exec();

	if (messageBox.clickedButton() != closeButton && messageBox.clickedButton() != forceButton)
	{
		return true;
	}

	return controlFeature(feature.uid(), Operation::Start,
						  {{argToString(Argument::Force), messageBox.clickedButton() == forceButton}}, computers);
}



bool CloseProgramsFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
													  const FeatureMessage& message)
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_closeProgramsFeature.uid())
	{
		return false;
	}

	m_programCloser.closeAll(message.argument(Argument::Force).toBool());

	return true;
}
