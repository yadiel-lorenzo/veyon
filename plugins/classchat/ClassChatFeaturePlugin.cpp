// SPDX-License-Identifier: GPL-2.0-or-later

#include "ChatMasterWindow.h"
#include "ChatStudentWindow.h"
#include "ClassChatFeaturePlugin.h"
#include "FeatureWorkerManager.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "VeyonWorkerInterface.h"


ClassChatFeaturePlugin::ClassChatFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_chatFeature(QStringLiteral("ClassChat"),
				  Feature::Flag::Action | Feature::Flag::AllComponents,
				  chatFeatureUid(), Feature::Uid(),
				  tr("Chat"), {},
				  tr("Chat with the whole class or with individual students."),
				  QStringLiteral(":/textmessage/dialog-information.png")),
	m_features({m_chatFeature})
{
}



QString ClassChatFeaturePlugin::sanitize(const QString& text)
{
	QString result;
	result.reserve(text.size());
	for (const auto character : text)
	{
		result.append(character.category() == QChar::Other_Control ? QLatin1Char(' ') : character);
	}
	return result.trimmed().left(MaximumTextLength);
}



bool ClassChatFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
											const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (featureUid != m_chatFeature.uid())
	{
		return false;
	}

	if (operation == Operation::Start)
	{
		const auto text = sanitize(arguments.value(argToString(Argument::Text)).toString());
		if (text.isEmpty())
		{
			return false;
		}

		sendFeatureMessage(FeatureMessage{featureUid, Command::TeacherMessage}
							   .addArgument(Argument::Text, text)
							   .addArgument(Argument::Channel, int(Channel::Class))
							   .addArgument(Argument::GroupChat, false),
						   computerControlInterfaces);
		return true;
	}

	if (operation == Operation::Stop)
	{
		sendFeatureMessage(FeatureMessage{featureUid, Command::EndChat}, computerControlInterfaces);
		return true;
	}

	return false;
}



bool ClassChatFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
										  const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() != m_chatFeature.uid())
	{
		return false;
	}

	if (m_masterWindow == nullptr)
	{
		m_masterWindow = new ChatMasterWindow(master, master.mainWindow());
	}

	auto participants = computerControlInterfaces;
	participants.removeLocalHostInterfaces();

	m_masterWindow->open(participants);

	return true;
}



bool ClassChatFeaturePlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
												  const FeatureMessage& message)
{
	if (message.featureUid() == m_chatFeature.uid() &&
		message.command<Command>() == Command::StudentMessage)
	{
		if (m_masterWindow)
		{
			m_masterWindow->receive(computerControlInterface, message);
		}
		return true;
	}

	return false;
}



bool ClassChatFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
												  const FeatureMessage& message)
{
	if (message.featureUid() != m_chatFeature.uid())
	{
		return false;
	}

	auto& workerManager = server.featureWorkerManager();

	switch (message.command<Command>())
	{
	case Command::Join:
		addContext(messageContext);
		for (const auto& pendingMessage : std::as_const(m_pendingMessages))
		{
			server.sendFeatureMessageReply(messageContext, pendingMessage);
		}
		m_pendingMessages.clear();
		return true;

	case Command::TeacherMessage:
		addContext(messageContext);
		workerManager.sendMessageToUnmanagedSessionWorker(message);
		return true;

	case Command::ClassmateMessage:
	case Command::SetGroupChat:
		// only the teacher opens the chat window on a computer
		if (workerManager.isWorkerRunning(m_chatFeature.uid()))
		{
			workerManager.sendMessageToUnmanagedSessionWorker(message);
		}
		return true;

	case Command::EndChat:
		workerManager.discardPendingSessionWorkerMessages(m_chatFeature.uid());
		workerManager.stopWorker(m_chatFeature.uid());
		m_pendingMessages.clear();
		return true;

	default:
		break;
	}

	return false;
}



bool ClassChatFeaturePlugin::handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message)
{
	if (message.featureUid() != m_chatFeature.uid() ||
		message.command<Command>() != Command::StudentMessage)
	{
		return false;
	}

	auto delivered = false;
	for (const auto& context : std::as_const(m_contexts))
	{
		// closed connections have ioDevice=nullptr
		if (context.ioDevice() && context.ioDevice()->isOpen())
		{
			delivered |= server.sendFeatureMessageReply(context, message);
		}
	}

	// keep messages until the teacher's computer is connected again
	if (delivered == false)
	{
		if (m_pendingMessages.size() >= MaximumPendingMessages)
		{
			m_pendingMessages.removeFirst();
		}
		m_pendingMessages.append(message);
	}

	return true;
}



bool ClassChatFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	if (message.featureUid() != m_chatFeature.uid())
	{
		return false;
	}

	if (m_studentWindow == nullptr)
	{
		m_studentWindow = new ChatStudentWindow(worker);
	}

	m_studentWindow->receive(message);

	return true;
}



void ClassChatFeaturePlugin::addContext(const MessageContext& messageContext)
{
	for (auto it = m_contexts.begin(); it != m_contexts.end();)
	{
		if (it->ioDevice() == nullptr || it->ioDevice() == messageContext.ioDevice())
		{
			it = m_contexts.erase(it);
		}
		else
		{
			++it;
		}
	}

	m_contexts.append(messageContext);
}
