// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "CommandLinePluginInterface.h"
#include "FeatureProviderInterface.h"

class HandInReceiver;
class HandInStudentWindow;
class ReceivedFilesWindow;
class ShareServer;

// The teacher chooses a folder. After that students can hand in files with the menu of the Veyon icon
// in the taskbar. They have to sign in at the student register first. With "Share with Veyon" in
// Windows Explorer they can also send files at any other time, but then the teacher is asked.
class HandInFeaturePlugin : public QObject, CommandLinePluginInterface, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.HandIn")
	Q_INTERFACES(PluginInterface FeatureProviderInterface CommandLinePluginInterface)
public:
	enum class Argument {
		TransferId,
		FileName,
		Size,
		Data,
		Text,
		Enabled,
		Files,
		Shared
	};
	Q_ENUM(Argument)

	enum class Command {
		// server to master when a connection has been established
		Hello,
		// master to server, tells whether files are accepted
		Join,
		// server to worker
		ShowWindow,
		NoTeacher,
		// worker to master
		StartFile,
		SendData,
		FinishFile,
		CancelFile,
		// master to worker
		Acknowledge,
		Stored,
		Reject,
		// the teacher is being asked
		Wait
	};

	static constexpr int ChunkSize = 256 * 1024;
	// number of chunks which are sent without waiting for an acknowledgement
	static constexpr int Window = 4;
	static constexpr qint64 MaximumFileSize = qint64(1024) * 1024 * 1024;

	explicit HandInFeaturePlugin(QObject* parent = nullptr);
	~HandInFeaturePlugin() override = default;

	static Feature::Uid handInFeatureUid()
	{
		return Feature::Uid("2d9b6e41-7f0c-4a83-b5d2-8e1c3f7a9054");
	}

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("c6f3a1b8-0d57-4e92-a7c4-5b8e2d9f1063")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("HandIn");
	}

	QString description() const override
	{
		return tr("Let students send files to the teacher");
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

	QStringList sensitiveArguments(Feature::Uid featureUid) const override
	{
		return featureUid == m_handInFeature.uid() ? sensitiveArgumentKeys({Argument::FileName, Argument::Data}) : QStringList{};
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(featureUid)
		Q_UNUSED(operation)
		Q_UNUSED(arguments)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface, const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message) override;

	void sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext) override;

	bool handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message) override;

	QString commandLineModuleName() const override
	{
		return QStringLiteral("share");
	}

	QString commandLineModuleHelp() const override
	{
		return tr("Commands for sharing files");
	}

	QStringList commands() const override
	{
		return {QStringLiteral("send")};
	}

	QString commandHelp(const QString& command) const override
	{
		return command == QLatin1String("send") ? tr("Share files with the teacher or the students") : QString{};
	}

public Q_SLOTS:
	CommandLinePluginInterface::RunResult handle_send(const QStringList& arguments);

private:
	HandInReceiver* receiver();
	void showStudentWindow(VeyonServerInterface& server);
	static bool isStudentRegistered();

	static Feature::Uid registerFeatureUid()
	{
		return Feature::Uid("9d3f7f0b-5a7e-4f3b-9d53-0b8f6a1c2e47");
	}

	static constexpr const char* enabledProperty()
	{
		return "handInEnabled";
	}

	static constexpr const char* helloProperty()
	{
		return "handInHello";
	}

	const Feature m_handInFeature;
	const Feature m_openFolderFeature;
	const FeatureList m_features;

	// master
	HandInReceiver* m_receiver{nullptr};
	QPointer<ReceivedFilesWindow> m_receivedFilesWindow;

	// server: connections of Veyon Master, the newest one is the last one
	QList<MessageContext> m_contexts;
	bool m_enabled{false};
	bool m_waitingForRegistration{false};
	QStringList m_sharedFiles;
	// the current file is sent although hand in has not been started
	bool m_shared{false};

	// worker
	QPointer<HandInStudentWindow> m_studentWindow;
	ShareServer* m_shareServer{nullptr};
};
