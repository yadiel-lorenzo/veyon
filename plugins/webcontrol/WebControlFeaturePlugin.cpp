// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDateTime>

#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "WebControlFeaturePlugin.h"
#include "WebsiteListDialog.h"


WebControlFeaturePlugin::WebControlFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_webControlFeature(QStringLiteral("WebControl"),
						Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
						Feature::Uid("2a9d4c7f-8e15-4b63-b7f0-5c3e1a6d9b84"), Feature::Uid(),
						tr("Websites"), {},
						tr("Allow approved websites only or block restricted websites."),
						QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_approvedOnlyFeature(QStringLiteral("ApprovedWebsitesOnly"),
						  Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
						  Feature::Uid("6e1b8f3a-4c72-4d95-a8e6-9f0d2b5c7a13"), m_webControlFeature.uid(),
						  tr("Approved websites only"), {}, {}, m_webControlFeature.iconUrl()),
	m_blockRestrictedFeature(QStringLiteral("BlockRestrictedWebsites"),
							 Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
							 Feature::Uid("b3f5a7c9-1d28-4e60-8b4f-7a2c6e9d0f51"), m_webControlFeature.uid(),
							 tr("Block restricted websites"), {}, {}, m_webControlFeature.iconUrl()),
	m_unrestrictedFeature(QStringLiteral("AllWebsites"),
						  Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
						  Feature::Uid("d8c0e2f4-5a37-4b19-9c6d-0e8f3a1b7d25"), m_webControlFeature.uid(),
						  tr("All websites (unrestricted)"), {}, {}, m_webControlFeature.iconUrl()),
	m_editListsFeature(QStringLiteral("EditWebsiteLists"),
					   Feature::Flag::Action | Feature::Flag::Master,
					   Feature::Uid("f4a6b8d0-7c59-4e31-a2f8-3b1d5e7c9a60"), m_webControlFeature.uid(),
					   tr("Edit website lists..."), {}, {}),
	m_features({m_webControlFeature, m_approvedOnlyFeature, m_blockRestrictedFeature, m_unrestrictedFeature, m_editListsFeature})
{
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		// a restart must not be a way around the restriction, but it must not last forever either
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, []() {
			const auto age = QDateTime::currentSecsSinceEpoch() - BrowserPolicy::activeSince();
			if (age < 0 || age > MaximumAgeAfterRestart)
			{
				BrowserPolicy::apply(BrowserPolicy::Unrestricted, {});
			}
		});
	}
	else if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		m_mode = BrowserPolicy::currentMode();
	}
}



bool WebControlFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
											 const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (hasFeature(featureUid) == false || featureUid == m_editListsFeature.uid() ||
		(operation != Operation::Start && operation != Operation::Stop))
	{
		return false;
	}

	auto mode = BrowserPolicy::Unrestricted;
	if (operation == Operation::Start)
	{
		if (featureUid == m_approvedOnlyFeature.uid())
		{
			mode = BrowserPolicy::ApprovedOnly;
		}
		else if (featureUid == m_blockRestrictedFeature.uid())
		{
			mode = BrowserPolicy::BlockRestricted;
		}
	}

	const auto websites = BrowserPolicy::parseWebsites(arguments.value(argToString(Argument::Websites)).toStringList());
	if (mode != BrowserPolicy::Unrestricted && websites.isEmpty())
	{
		return false;
	}

	auto controlInterfaces = computerControlInterfaces;
	if (mode != BrowserPolicy::Unrestricted)
	{
		controlInterfaces.removeLocalHostInterfaces();
	}

	sendFeatureMessage(FeatureMessage{m_webControlFeature.uid(), Command::Apply}
						   .addArgument(Argument::Mode, int(mode))
						   .addArgument(Argument::Websites, websites),
					   controlInterfaces);

	return true;
}



bool WebControlFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
										   const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_editListsFeature)
	{
		WebsiteListDialog(master.mainWindow()).exec();
		return true;
	}

	if (feature == m_approvedOnlyFeature || feature == m_blockRestrictedFeature)
	{
		const auto mode = feature == m_approvedOnlyFeature ? BrowserPolicy::ApprovedOnly : BrowserPolicy::BlockRestricted;
		if (WebsiteListDialog::websites(mode).isEmpty())
		{
			WebsiteListDialog dialog(master.mainWindow());
			dialog.showList(mode);
			if (dialog.exec() != QDialog::Accepted)
			{
				return true;
			}
		}

		controlFeature(feature.uid(), Operation::Start,
					   {{argToString(Argument::Websites), WebsiteListDialog::websites(mode)}},
					   computerControlInterfaces);
		return true;
	}

	return controlFeature(feature.uid(), Operation::Start, {}, computerControlInterfaces);
}



bool WebControlFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
												   const FeatureMessage& message)
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_webControlFeature.uid() || message.command<Command>() != Command::Apply)
	{
		return false;
	}

	const auto mode = BrowserPolicy::Mode(message.argument(Argument::Mode).toInt());
	const auto websites = BrowserPolicy::parseWebsites(message.argument(Argument::Websites).toStringList());

	if (BrowserPolicy::apply(mode, websites) == false)
	{
		vWarning() << "could not change the policies of the web browsers";
	}
	m_mode = BrowserPolicy::currentMode();

	return true;
}



bool WebControlFeaturePlugin::isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const
{
	Q_UNUSED(server)

	return (featureUid == m_approvedOnlyFeature.uid() && m_mode == BrowserPolicy::ApprovedOnly) ||
		(featureUid == m_blockRestrictedFeature.uid() && m_mode == BrowserPolicy::BlockRestricted);
}
