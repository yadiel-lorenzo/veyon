// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "BrowserPolicy.h"
#include "FeatureProviderInterface.h"

// Restricts web browsers to approved websites or blocks individual websites
class WebControlFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.WebControl")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Mode,
		Websites
	};
	Q_ENUM(Argument)

	explicit WebControlFeaturePlugin(QObject* parent = nullptr);
	~WebControlFeaturePlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("c7a1e5b9-6d42-4f8a-9e03-1b5d7f2c8a36")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("WebControl");
	}

	QString description() const override
	{
		return tr("Allow approved websites only or block restricted websites");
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

	// restrictions stay active when changing modes in Veyon Master
	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const override;

private:
	enum class Command {
		Apply
	};

	static constexpr qint64 MaximumAgeAfterRestart = 2 * 60 * 60;

	const Feature m_webControlFeature;
	const Feature m_approvedOnlyFeature;
	const Feature m_blockRestrictedFeature;
	const Feature m_unrestrictedFeature;
	const Feature m_editListsFeature;
	const FeatureList m_features;

	BrowserPolicy::Mode m_mode{BrowserPolicy::Unrestricted};
};
