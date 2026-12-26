// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "FeatureProviderInterface.h"

// Students can ask for help with the menu of the Veyon icon in the taskbar. The picture of the computer
// turns red in Veyon Master and a sound is played.
class HelpRequestFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.HelpRequest")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Requested
	};
	Q_ENUM(Argument)

	enum class Command {
		// server to master
		StateChanged,
		// master to server
		Finish
	};

	explicit HelpRequestFeaturePlugin(QObject* parent = nullptr);
	~HelpRequestFeaturePlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("81d4e6f2-3a90-4c57-b8e1-6f2c0d9a7b34")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("HelpRequest");
	}

	QString description() const override
	{
		return tr("Let students ask the teacher for help");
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

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface, const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message) override;

	void sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext) override;

private:
	void handleStateChange(const ComputerControlInterface::Pointer& computerControlInterface, bool requested);
	void setRequested(VeyonServerInterface& server, bool requested);

	static bool isSoundEnabled(VeyonMasterInterface& master);
	static void setSoundEnabled(VeyonMasterInterface& master, bool enabled);

	static constexpr const char* versionProperty()
	{
		return "helpRequestVersion";
	}

	const Feature m_helpRequestFeature;
	const Feature m_finishFeature;
	const Feature m_clearFeature;
	const Feature m_soundFeature;
	const FeatureList m_features;

	// server
	bool m_requested{false};
	int m_version{1};
};
