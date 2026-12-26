// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QTimer>

#include "FeatureProviderInterface.h"

// Lets the teacher block Internet access, cameras and printing on selected computers or an entire
// class. The restrictions are independent of each other and of modes such as the screen lock.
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
		return QVersionNumber(2, 0);
	}

	QString name() const override
	{
		return QStringLiteral("InternetAccess");
	}

	QString description() const override
	{
		return tr("Block Internet access, cameras and printing for individual computers or entire classes");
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

	// Veyon Master stops all features whenever a mode (e.g. screen lock) is started or stopped.
	// Restrictions have to stay active until the teacher lifts them explicitly.
	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(VeyonServerInterface& server,
							  const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const override;

private:
	enum class FeatureCommand {
		Block,
		Allow
	};

	enum class Type {
		Internet,
		Camera,
		Printing
	};

	struct Restriction
	{
		Type type;
		QString key;
		Feature parent;
		Feature block;
		Feature allow;
		bool active = false;
	};

	static QList<Restriction> createRestrictions();

	void initService();
	void initServer();
	void enforce();

	void apply(Restriction& restriction, bool block);

	static bool blockInternet();
	static void allowInternet();
	static bool blockCamera();
	static void allowCamera();
	static bool blockPrinting();
	static void allowPrinting();

	static constexpr int EnforceInterval = 10000;
	static constexpr qint64 MaximumAgeAfterRestart = 2 * 60 * 60;

	QList<Restriction> m_restrictions;
	FeatureList m_features;
	QTimer m_enforceTimer;
};
