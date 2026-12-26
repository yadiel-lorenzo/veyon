// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "FeatureProviderInterface.h"

class ChatMasterWindow;
class ChatStudentWindow;

// Chat between the teacher and the whole class or individual students
class ClassChatFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.ClassChat")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Text,
		Sender,
		Channel,
		GroupChat
	};
	Q_ENUM(Argument)

	enum class Command {
		Join,
		TeacherMessage,
		StudentMessage,
		ClassmateMessage,
		SetGroupChat,
		EndChat
	};

	enum class Channel {
		Private,
		Class
	};

	static constexpr int MaximumTextLength = 1000;

	explicit ClassChatFeaturePlugin(QObject* parent = nullptr);
	~ClassChatFeaturePlugin() override = default;

	static Feature::Uid chatFeatureUid()
	{
		return Feature::Uid("868744e0-be3f-45de-a74c-c08f09e1280d");
	}

	// removes control characters and limits the length; messages are always treated as plain text
	static QString sanitize(const QString& text);

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("ada01d0a-ad3a-40db-8912-f5d3a658dabc")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("ClassChat");
	}

	QString description() const override
	{
		return tr("Chat with the whole class or individual students");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Community");
	}

	QString copyright() const override
	{
		return QStringLiteral("Veyon Community");
	}

	const FeatureList& featureList() const override
	{
		return m_features;
	}

	// never write chat messages to log files
	QStringList sensitiveArguments(Feature::Uid featureUid) const override
	{
		return featureUid == m_chatFeature.uid() ? sensitiveArgumentKeys({Argument::Text, Argument::Sender}) : QStringList{};
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	// Veyon Master stops all features when changing modes, which must not end the chat
	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
							  const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message) override;

private:
	void addContext(const MessageContext& messageContext);

	static constexpr int MaximumPendingMessages = 50;

	const Feature m_chatFeature;
	const FeatureList m_features;

	QPointer<ChatMasterWindow> m_masterWindow;
	QPointer<ChatStudentWindow> m_studentWindow;

	// server: connections of the teachers taking part in the chat
	QList<MessageContext> m_contexts;
	QList<FeatureMessage> m_pendingMessages;
};
