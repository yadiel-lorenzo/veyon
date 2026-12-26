// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "FeatureProviderInterface.h"
#include "SoftwareUpdate.h"

class ClientUpdateDialog;

// Updates Veyon on the computers of the students. The teacher's computer only sends the request. The
// computers download the published installer on their own, so nobody can make them run anything else.
class ClientUpdateFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.ClientUpdate")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Version,
		State,
		Details
	};
	Q_ENUM(Argument)

	enum class Command {
		QueryState,
		Update,
		ReportState
	};

	enum class State {
		Idle,
		Checking,
		Downloading,
		Installing,
		UpToDate,
		Failed
	};

	explicit ClientUpdateFeaturePlugin(QObject* parent = nullptr);
	~ClientUpdateFeaturePlugin() override = default;

	static Feature::Uid updateFeatureUid()
	{
		return Feature::Uid("7c1f0a52-6d3e-4b8a-9e47-2b5d8c0f1a63");
	}

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("a4e8c3d7-15b2-4f69-8d0a-6c9e7b2f5d31")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("ClientUpdate");
	}

	QString description() const override
	{
		return tr("Update Veyon on the computers of a class");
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

	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface, const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

private:
	void startUpdate();
	void install(const QString& fileName);
	void setState(State state, const QString& details = {});
	static QString updateDirectory();

	const Feature m_updateFeature;
	const FeatureList m_features;

	QPointer<ClientUpdateDialog> m_dialog;

	// server
	SoftwareUpdate* m_update{nullptr};
	State m_state{State::Idle};
	QString m_details;
};
