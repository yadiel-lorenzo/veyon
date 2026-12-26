// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDateTime>
#include <QProcess>
#include <QSettings>

#include "CameraControl.h"
#include "ComputerControlInterface.h"
#include "InternetAccessFeaturePlugin.h"
#include "PlatformServiceFunctions.h"
#include "VeyonCore.h"
#include "VeyonServerInterface.h"

namespace {

// The state is stored persistently since Veyon Server is restarted whenever a user logs on or off
class StateStore : public QSettings
{
public:
#ifdef Q_OS_WIN
	StateStore() :
		QSettings(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Veyon Solutions\\VeyonRestrictions"), QSettings::NativeFormat)
	{
	}
#else
	StateStore() :
		QSettings(QStringLiteral("/var/lib/veyon-restrictions.conf"), QSettings::IniFormat)
	{
	}
#endif
};

QString disabledCamerasKey()
{
	return QStringLiteral("DisabledCameras");
}

QString spoolerStoppedKey()
{
	return QStringLiteral("SpoolerStopped");
}

QString spoolerService()
{
	return QStringLiteral("Spooler");
}

int runCommand(const QString& program, const QStringList& arguments)
{
	return QProcess::execute(program, arguments);
}

}


InternetAccessFeaturePlugin::InternetAccessFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_restrictions(createRestrictions())
{
	for (const auto& restriction : std::as_const(m_restrictions))
	{
		m_features.append(restriction.parent);
		m_features.append(restriction.block);
		m_features.append(restriction.allow);
	}

	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, &InternetAccessFeaturePlugin::initService);
	}
	else if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, &InternetAccessFeaturePlugin::initServer);
	}
}



QList<InternetAccessFeaturePlugin::Restriction> InternetAccessFeaturePlugin::createRestrictions()
{
	const auto flags = Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service;

	const Feature internet(QStringLiteral("InternetAccessControl"), flags,
						   Feature::Uid("3c44749d-abb3-4f46-b5c7-314ab847d7fa"), Feature::Uid(),
						   tr("Internet"), {},
						   tr("Block or allow Internet access. The local network keeps working."),
						   QStringLiteral(":/desktopservices/internet-web-browser.png"));
	const Feature camera(QStringLiteral("CameraControl"), flags,
						 Feature::Uid("b25bef40-e9f5-4fda-b6cb-7a226bee4a67"), Feature::Uid(),
						 tr("Camera"), {},
						 tr("Turn the cameras of the computers off or on."),
						 QStringLiteral(":/remoteaccess/camera-photo.png"));
	const Feature printing(QStringLiteral("PrintingControl"), flags,
						   Feature::Uid("0afa0b1b-40dd-4d1f-a3dd-5716effcb7aa"), Feature::Uid(),
						   tr("Printing"), {},
						   tr("Block or allow printing."),
						   QStringLiteral(":/core/document-edit.png"));

	return {
		{Type::Internet, QStringLiteral("InternetBlockedSince"), internet,
		 Feature(QStringLiteral("BlockInternet"), flags, Feature::Uid("1c2c8857-7973-416f-b874-7eff785a0b8e"),
				 internet.uid(), tr("Block Internet"), {}, {}, internet.iconUrl()),
		 Feature(QStringLiteral("AllowInternet"), flags, Feature::Uid("49d1e55c-62da-4707-8df4-9b9e8b484c45"),
				 internet.uid(), tr("Allow Internet"), {}, {}, internet.iconUrl())},
		{Type::Camera, QStringLiteral("CameraBlockedSince"), camera,
		 Feature(QStringLiteral("BlockCamera"), flags, Feature::Uid("0ba75a7e-d82f-418e-adeb-9d9ba86411a7"),
				 camera.uid(), tr("Turn off camera"), {}, {}, camera.iconUrl()),
		 Feature(QStringLiteral("AllowCamera"), flags, Feature::Uid("c33f0858-7d51-42de-bfab-68f0b1cf6d65"),
				 camera.uid(), tr("Turn on camera"), {}, {}, camera.iconUrl())},
		{Type::Printing, QStringLiteral("PrintingBlockedSince"), printing,
		 Feature(QStringLiteral("BlockPrinting"), flags, Feature::Uid("53979ceb-72af-4b29-8b3b-b977b12cebf0"),
				 printing.uid(), tr("Block printing"), {}, {}, printing.iconUrl()),
		 Feature(QStringLiteral("AllowPrinting"), flags, Feature::Uid("625800ac-7f76-4958-bdb1-a1441422b411"),
				 printing.uid(), tr("Allow printing"), {}, {}, printing.iconUrl())}
	};
}



bool InternetAccessFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation,
												 const QVariantMap& arguments,
												 const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (operation != Operation::Start && operation != Operation::Stop)
	{
		return false;
	}

	for (const auto& restriction : std::as_const(m_restrictions))
	{
		if (featureUid == restriction.parent.uid() || featureUid == restriction.block.uid() ||
			featureUid == restriction.allow.uid())
		{
			const auto block = operation == Operation::Start && featureUid != restriction.allow.uid();

			auto controlInterfaces = computerControlInterfaces;
			if (block)
			{
				// never restrict the teacher's own computer
				controlInterfaces.removeLocalHostInterfaces();
			}

			sendFeatureMessage(FeatureMessage{restriction.parent.uid(),
											  block ? FeatureCommand::Block : FeatureCommand::Allow},
							   controlInterfaces);
			return true;
		}
	}

	return false;
}



bool InternetAccessFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
													   const MessageContext& messageContext,
													   const FeatureMessage& message)
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	for (auto& restriction : m_restrictions)
	{
		if (message.featureUid() == restriction.parent.uid())
		{
			switch (message.command<FeatureCommand>())
			{
			case FeatureCommand::Block:
				apply(restriction, true);
				return true;
			case FeatureCommand::Allow:
				apply(restriction, false);
				return true;
			}
		}
	}

	return false;
}



bool InternetAccessFeaturePlugin::isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const
{
	Q_UNUSED(server)

	for (const auto& restriction : m_restrictions)
	{
		if (featureUid == restriction.block.uid())
		{
			return restriction.active;
		}
	}

	return false;
}



// Restarting a computer must not be a way around a restriction. On the other hand restrictions which
// have been forgotten must not last forever, so lift them if they are older than a few hours.
void InternetAccessFeaturePlugin::initService()
{
	const auto now = QDateTime::currentSecsSinceEpoch();

	for (auto& restriction : m_restrictions)
	{
		const auto since = StateStore().value(restriction.key).toLongLong();
		if (since <= 0 || since > now || now - since > MaximumAgeAfterRestart)
		{
			apply(restriction, false);
		}
	}
}



void InternetAccessFeaturePlugin::initServer()
{
	for (auto& restriction : m_restrictions)
	{
		restriction.active = StateStore().value(restriction.key).toLongLong() > 0;
	}

	connect(&m_enforceTimer, &QTimer::timeout, this, &InternetAccessFeaturePlugin::enforce);
	m_enforceTimer.start(EnforceInterval);
}



// handles cameras which are plugged in later and the print spooler being started after a reboot
void InternetAccessFeaturePlugin::enforce()
{
	for (const auto& restriction : std::as_const(m_restrictions))
	{
		if (restriction.type == Type::Camera)
		{
			if (restriction.active)
			{
				blockCamera();
			}
			else
			{
				allowCamera();
			}
		}
		else if (restriction.type == Type::Printing && restriction.active)
		{
			blockPrinting();
		}
	}
}



void InternetAccessFeaturePlugin::apply(Restriction& restriction, bool block)
{
	auto success = true;

	switch (restriction.type)
	{
	case Type::Internet:
		if (block)
		{
			success = blockInternet();
		}
		else
		{
			allowInternet();
		}
		break;
	case Type::Camera:
		if (block)
		{
			success = blockCamera();
		}
		else
		{
			allowCamera();
		}
		break;
	case Type::Printing:
		if (block)
		{
			success = blockPrinting();
		}
		else
		{
			allowPrinting();
		}
		break;
	}

	restriction.active = block && success;

	StateStore store;
	if (restriction.active)
	{
		store.setValue(restriction.key, QDateTime::currentSecsSinceEpoch());
	}
	else
	{
		store.remove(restriction.key);
	}

	if (block && success == false)
	{
		vWarning() << "failed to activate restriction" << restriction.block.name();
	}
}



#ifdef Q_OS_WIN
bool InternetAccessFeaturePlugin::blockInternet()
{
	// make sure the rule never exists more than once
	allowInternet();

	// all addresses except private, loopback, link-local and multicast ones
	static const auto remoteIps = QStringLiteral(
		"1.0.0.0-9.255.255.255,11.0.0.0-126.255.255.255,128.0.0.0-169.253.255.255,"
		"169.255.0.0-172.15.255.255,172.32.0.0-192.167.255.255,192.169.0.0-223.255.255.255,2000::/3");

	return runCommand(QStringLiteral("netsh"),
					  {QStringLiteral("advfirewall"), QStringLiteral("firewall"),
					   QStringLiteral("add"), QStringLiteral("rule"),
					   QStringLiteral("name=Veyon Internet Access Control"),
					   QStringLiteral("dir=out"), QStringLiteral("action=block"),
					   QStringLiteral("enable=yes"), QStringLiteral("profile=any"),
					   QStringLiteral("protocol=any"),
					   QStringLiteral("remoteip=%1").arg(remoteIps)}) == 0;
}



void InternetAccessFeaturePlugin::allowInternet()
{
	runCommand(QStringLiteral("netsh"),
			   {QStringLiteral("advfirewall"), QStringLiteral("firewall"),
				QStringLiteral("delete"), QStringLiteral("rule"),
				QStringLiteral("name=Veyon Internet Access Control")});
}
#else
bool InternetAccessFeaturePlugin::blockInternet()
{
	return false;
}



void InternetAccessFeaturePlugin::allowInternet()
{
}
#endif



bool InternetAccessFeaturePlugin::blockCamera()
{
	if (CameraControl::isSupported() == false)
	{
		return false;
	}

	const auto newlyDisabled = CameraControl::disableCameras();
	if (newlyDisabled.isEmpty() == false)
	{
		StateStore store;
		auto devices = store.value(disabledCamerasKey()).toStringList();
		devices.append(newlyDisabled);
		devices.removeDuplicates();
		store.setValue(disabledCamerasKey(), devices);
	}

	// computers without a camera are fine as well
	return true;
}



void InternetAccessFeaturePlugin::allowCamera()
{
	StateStore store;
	const auto devices = store.value(disabledCamerasKey()).toStringList();
	if (devices.isEmpty())
	{
		return;
	}

	const auto remainingDevices = CameraControl::enableDevices(devices);
	if (remainingDevices.isEmpty())
	{
		store.remove(disabledCamerasKey());
	}
	else if (remainingDevices != devices)
	{
		store.setValue(disabledCamerasKey(), remainingDevices);
	}
}



bool InternetAccessFeaturePlugin::blockPrinting()
{
#ifdef Q_OS_WIN
	auto& services = VeyonCore::platform().serviceFunctions();
	if (services.isRunning(spoolerService()) == false)
	{
		return true;
	}

	if (services.stop(spoolerService()))
	{
		StateStore().setValue(spoolerStoppedKey(), true);
		return true;
	}
#endif

	return false;
}



void InternetAccessFeaturePlugin::allowPrinting()
{
	// do not start the spooler if it was not stopped by us
	StateStore store;
	if (store.value(spoolerStoppedKey()).toBool())
	{
		auto& services = VeyonCore::platform().serviceFunctions();
		if (services.isRunning(spoolerService()) || services.start(spoolerService()))
		{
			store.remove(spoolerStoppedKey());
		}
	}
}
