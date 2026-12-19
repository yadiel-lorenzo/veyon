// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "FeatureProviderInterface.h"

// Internet Access Control: lets the teacher block or allow Internet access on
// selected computers or on an entire class. While active, all traffic to public
// (non-private) IP addresses is blocked by the local firewall of each computer,
// while the local network (including Veyon itself) keeps working.
class InternetAccessFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.InternetAccess")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	explicit InternetAccessFeaturePlugin(QObject* parent = nullptr);
	~InternetAccessFeaturePlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("5f780fc4-2336-4e94-b54c-0c6c26671431")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("InternetAccess");
	}

	QString description() const override
	{
		return tr("Control and restrict Internet access for individual workstations or entire classes");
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

	bool handleFeatureMessage(VeyonServerInterface& server,
							  const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const override;

private:
	enum class FeatureCommand {
		BlockInternet,
		AllowInternet
	};

	static bool setInternetBlocked(bool blocked);

	const Feature m_internetAccessFeature;
	const FeatureList m_features;

	bool m_blocked = false;
};
