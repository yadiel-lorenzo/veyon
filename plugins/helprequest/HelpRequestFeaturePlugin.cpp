// SPDX-License-Identifier: GPL-2.0-or-later

#include "BuiltinFeatures.h"
#include "Configuration/Object.h"
#include "HelpRequest.h"
#include "HelpRequestFeaturePlugin.h"
#include "HelpSound.h"
#include "StudentName.h"
#include "SystemTrayIcon.h"
#include "Toast.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


HelpRequestFeaturePlugin::HelpRequestFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_helpRequestFeature(QStringLiteral("HelpRequest"),
						 Feature::Flag::Action | Feature::Flag::AllComponents,
						 Feature::Uid("b70c5e13-8f4d-4a26-9e7b-1c3d6a92f058"), Feature::Uid(),
						 tr("Help"), {},
						 tr("Students ask for help with the Veyon icon next to the clock.")),
	m_finishFeature(QStringLiteral("FinishHelpRequest"),
					Feature::Flag::Action | Feature::Flag::Master,
					Feature::Uid("6e2f9a47-d1b8-4035-8c6a-f4e7029b5d81"), m_helpRequestFeature.uid(),
					tr("Mark as helped"), {},
					tr("Remove the red color from the selected computers.")),
	m_clearFeature(QStringLiteral("ClearHelpRequests"),
				   Feature::Flag::Action | Feature::Flag::Master,
				   Feature::Uid("27d5b9e0-4c86-4f1a-93be-5a0e8c7f6d12"), m_helpRequestFeature.uid(),
				   tr("Clear all requests"), {},
				   tr("Remove the red color from all computers.")),
	m_soundFeature(QStringLiteral("HelpSound"),
				   Feature::Flag::Action | Feature::Flag::Master,
				   Feature::Uid("f3a86d05-27ce-4b91-a5f0-90e1b7c4d263"), m_helpRequestFeature.uid(),
				   tr("Help sound"), {},
				   tr("Play a sound when a student asks for help. Click to turn it on or off.")),
	m_features({m_helpRequestFeature, m_finishFeature, m_clearFeature, m_soundFeature})
{
}



bool HelpRequestFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
											  const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if ((featureUid == m_finishFeature.uid() || featureUid == m_clearFeature.uid()) && operation == Operation::Start)
	{
		sendFeatureMessage(FeatureMessage{m_helpRequestFeature.uid(), Command::Finish}, computerControlInterfaces);
		return true;
	}

	return false;
}



bool HelpRequestFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
											const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() == m_soundFeature.uid())
	{
		const auto enabled = isSoundEnabled(master) == false;
		setSoundEnabled(master, enabled);
		if (enabled)
		{
			HelpSound::play();
		}
		return true;
	}

	// also reaches computers which are not selected or not shown at the moment
	return controlFeature(feature.uid(), Operation::Start, {},
						  feature.uid() == m_clearFeature.uid() ? master.allComputerControlInterfaces() : computerControlInterfaces);
}



bool HelpRequestFeaturePlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
													const FeatureMessage& message)
{
	if (message.featureUid() != m_helpRequestFeature.uid())
	{
		return false;
	}

	if (message.command<Command>() == Command::StateChanged && computerControlInterface)
	{
		handleStateChange(computerControlInterface, message.argument(Argument::Requested).toBool());
	}

	return true;
}



void HelpRequestFeaturePlugin::handleStateChange(const ComputerControlInterface::Pointer& computerControlInterface, bool requested)
{
	const auto wasRequested = computerControlInterface->queryProperty(HelpRequest::propertyId()).toBool();
	if (requested == wasRequested)
	{
		return;
	}
	computerControlInterface->setProperty(HelpRequest::propertyId(), requested);

	// other programs than Veyon Master do not show anything, and windows such as the one for remote
	// control have a connection of their own
	const auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (requested == false || master == nullptr ||
		master->allComputerControlInterfaces().contains(computerControlInterface) == false)
	{
		return;
	}

	if (isSoundEnabled(*master))
	{
		HelpSound::play();
	}

	const auto computer = computerControlInterface->computer().displayName();
	const auto student = StudentName::get(computerControlInterface);

	auto toast = new Toast(master->mainWindow());
	toast->setTitle(tr("Help needed"));
	toast->setText((student.isEmpty() ? computer : QStringLiteral("%1 (%2)").arg(student, computer)).toHtmlEscaped());
	toast->applyPreset(Toast::Preset::Error);
	toast->setDuration(8000);
	toast->show();
}



bool HelpRequestFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
													const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_helpRequestFeature.uid())
	{
		return false;
	}

	if (message.command<Command>() == Command::Finish)
	{
		setRequested(server, false);
	}

	return true;
}



bool HelpRequestFeaturePlugin::handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message)
{
	if (message.featureUid() == VeyonCore::builtinFeatures().systemTrayIcon().featureList().constFirst().uid() &&
		message.command<SystemTrayIcon::Notification>() == SystemTrayIcon::Notification::HelpRequested)
	{
		// the second click takes the request back
		setRequested(server, m_requested == false);
		return true;
	}

	return false;
}



// also tells the state to masters which connect later
void HelpRequestFeaturePlugin::sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext)
{
	if (messageContext.ioDevice() == nullptr ||
		messageContext.ioDevice()->property(versionProperty()).toInt() == m_version)
	{
		return;
	}

	server.sendFeatureMessageReply(messageContext, FeatureMessage{m_helpRequestFeature.uid(), Command::StateChanged}
													   .addArgument(Argument::Requested, m_requested));
	messageContext.ioDevice()->setProperty(versionProperty(), m_version);
}



void HelpRequestFeaturePlugin::setRequested(VeyonServerInterface& server, bool requested)
{
	if (requested == m_requested)
	{
		return;
	}

	m_requested = requested;
	++m_version;

	VeyonCore::builtinFeatures().systemTrayIcon().setHelpRequested(m_requested, server.featureWorkerManager());
}



bool HelpRequestFeaturePlugin::isSoundEnabled(VeyonMasterInterface& master)
{
	return master.userConfigurationObject()->value(QStringLiteral("HelpSound"), QStringLiteral("UI"), true).toBool();
}



void HelpRequestFeaturePlugin::setSoundEnabled(VeyonMasterInterface& master, bool enabled)
{
	master.userConfigurationObject()->setValue(QStringLiteral("HelpSound"), enabled, QStringLiteral("UI"));
	master.userConfigurationObject()->flushStore();
}
