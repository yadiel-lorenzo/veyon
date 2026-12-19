// SPDX-License-Identifier: GPL-2.0-or-later

#include <QProcess>

#include "ComputerControlInterface.h"
#include "InternetAccessFeaturePlugin.h"
#include "VeyonCore.h"
#include "VeyonServerInterface.h"

namespace {

const auto FirewallRuleName = QStringLiteral("Veyon Internet Access Control");

// All IPv4 address ranges except private/loopback/link-local/multicast ones
const auto BlockedIPv4Ranges = QStringList{
	QStringLiteral("1.0.0.0-9.255.255.255"),
	QStringLiteral("11.0.0.0-126.255.255.255"),
	QStringLiteral("128.0.0.0-169.253.255.255"),
	QStringLiteral("169.255.0.0-172.15.255.255"),
	QStringLiteral("172.32.0.0-192.167.255.255"),
	QStringLiteral("192.169.0.0-223.255.255.255")
};

// IPv6 global unicast space
const auto BlockedIPv6Ranges = QStringList{ QStringLiteral("2000::/3") };

int runCommand(const QString& program, const QStringList& arguments)
{
	return QProcess::execute(program, arguments);
}

}


InternetAccessFeaturePlugin::InternetAccessFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_internetAccessFeature(QStringLiteral("InternetAccessControl"),
							Feature::Flag::Mode | Feature::Flag::Master | Feature::Flag::Service,
							Feature::Uid("3c44749d-abb3-4f46-b5c7-314ab847d7fa"),
							Feature::Uid(),
							tr("Block Internet"), tr("Allow Internet"),
							tr("Control and restrict Internet access for individual workstations or entire classes. "
							   "While Internet access is blocked, computers can still reach the local network "
							   "(including Veyon Master) but no websites on the Internet."),
							QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_features({m_internetAccessFeature})
{
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		// never keep Internet blocked across a restart of the service/computer
		connect(VeyonCore::instance(), &VeyonCore::initialized,
				this, []() { setInternetBlocked(false); });
	}
}



bool InternetAccessFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation,
												 const QVariantMap& arguments,
												 const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (hasFeature(featureUid) == false)
	{
		return false;
	}

	if (operation == Operation::Start)
	{
		// do not cut off the teacher's own computer
		auto controlInterfaces = computerControlInterfaces;
		controlInterfaces.removeLocalHostInterfaces();

		sendFeatureMessage(FeatureMessage{featureUid, FeatureCommand::BlockInternet}, controlInterfaces);

		return true;
	}

	if (operation == Operation::Stop)
	{
		sendFeatureMessage(FeatureMessage{featureUid, FeatureCommand::AllowInternet}, computerControlInterfaces);

		return true;
	}

	return false;
}



bool InternetAccessFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
													   const MessageContext& messageContext,
													   const FeatureMessage& message)
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_internetAccessFeature.uid())
	{
		return false;
	}

	switch (message.command<FeatureCommand>())
	{
	case FeatureCommand::BlockInternet:
		m_blocked = setInternetBlocked(true);
		return true;

	case FeatureCommand::AllowInternet:
		setInternetBlocked(false);
		m_blocked = false;
		return true;
	}

	return false;
}



bool InternetAccessFeaturePlugin::isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const
{
	Q_UNUSED(server)

	return featureUid == m_internetAccessFeature.uid() && m_blocked;
}



bool InternetAccessFeaturePlugin::setInternetBlocked(bool blocked)
{
#ifdef Q_OS_WIN
	const auto netsh = QStringLiteral("netsh");
	const auto deleteArgs = QStringList{ QStringLiteral("advfirewall"), QStringLiteral("firewall"),
										 QStringLiteral("delete"), QStringLiteral("rule"),
										 QStringLiteral("name=%1").arg(FirewallRuleName) };

	// always remove a possibly existing rule first (also makes blocking idempotent)
	runCommand(netsh, deleteArgs);

	if (blocked == false)
	{
		return false;
	}

	const auto remoteIps = (BlockedIPv4Ranges + BlockedIPv6Ranges).join(QLatin1Char(','));

	const auto result = runCommand(netsh, { QStringLiteral("advfirewall"), QStringLiteral("firewall"),
											QStringLiteral("add"), QStringLiteral("rule"),
											QStringLiteral("name=%1").arg(FirewallRuleName),
											QStringLiteral("dir=out"), QStringLiteral("action=block"),
											QStringLiteral("enable=yes"), QStringLiteral("profile=any"),
											QStringLiteral("protocol=any"),
											QStringLiteral("remoteip=%1").arg(remoteIps) });
	if (result != 0)
	{
		vWarning() << "failed to add firewall rule for Internet blocking, exit code" << result;
		return false;
	}

	return true;
#else
	// Linux: dedicated iptables chain which is jumped to from OUTPUT
	const auto chain = QStringLiteral("VEYON_NO_INTERNET");

	const auto setup = [&](const QString& tool, const QStringList& allowed)
	{
		runCommand(tool, { QStringLiteral("-D"), QStringLiteral("OUTPUT"), QStringLiteral("-j"), chain });
		runCommand(tool, { QStringLiteral("-F"), chain });
		runCommand(tool, { QStringLiteral("-X"), chain });

		if (blocked == false)
		{
			return true;
		}

		if (runCommand(tool, { QStringLiteral("-N"), chain }) != 0)
		{
			return false;
		}

		for (const auto& range : allowed)
		{
			runCommand(tool, { QStringLiteral("-A"), chain, QStringLiteral("-d"), range, QStringLiteral("-j"), QStringLiteral("RETURN") });
		}

		runCommand(tool, { QStringLiteral("-A"), chain, QStringLiteral("-j"), QStringLiteral("REJECT") });

		return runCommand(tool, { QStringLiteral("-I"), QStringLiteral("OUTPUT"), QStringLiteral("-j"), chain }) == 0;
	};

	const auto ok4 = setup(QStringLiteral("iptables"),
						   { QStringLiteral("10.0.0.0/8"), QStringLiteral("127.0.0.0/8"),
							 QStringLiteral("169.254.0.0/16"), QStringLiteral("172.16.0.0/12"),
							 QStringLiteral("192.168.0.0/16"), QStringLiteral("224.0.0.0/4"),
							 QStringLiteral("255.255.255.255/32") });
	setup(QStringLiteral("ip6tables"),
		  { QStringLiteral("::1/128"), QStringLiteral("fc00::/7"), QStringLiteral("fe80::/10"), QStringLiteral("ff00::/8") });

	return blocked && ok4;
#endif
}
