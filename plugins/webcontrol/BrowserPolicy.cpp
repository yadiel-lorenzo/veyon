// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDateTime>
#include <QRegularExpression>
#include <QSettings>

#include "BrowserPolicy.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <userenv.h>
#endif

namespace {

constexpr int MaximumWebsites = 900;

struct Browser
{
	QString name;
	QString policyKey;
	QString newTabPage;
};

const QList<Browser>& browsers()
{
	static const QList<Browser> list{
		{QStringLiteral("Edge"), QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Policies\\Microsoft\\Edge\\"), QStringLiteral("edge://newtab")},
		{QStringLiteral("Chrome"), QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Policies\\Google\\Chrome\\"), QStringLiteral("chrome://newtab")},
	};
	return list;
}

const QStringList& policies()
{
	static const QStringList list{QStringLiteral("URLBlocklist"), QStringLiteral("URLAllowlist")};
	return list;
}

class StateStore : public QSettings
{
public:
#ifdef Q_OS_WIN
	StateStore() :
		QSettings(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Veyon Solutions\\VeyonWebControl"), QSettings::NativeFormat)
	{
	}
#else
	StateStore() :
		QSettings(QStringLiteral("/var/lib/veyon-web-control.conf"), QSettings::IniFormat)
	{
	}
#endif
};

QString modeKey()
{
	return QStringLiteral("Mode");
}

QString sinceKey()
{
	return QStringLiteral("Since");
}

QString backupKey(const Browser& browser, const QString& policy)
{
	return QStringLiteral("Backup") + browser.name + policy;
}

#ifdef Q_OS_WIN
QStringList readPolicy(const Browser& browser, const QString& policy)
{
	const QSettings settings(browser.policyKey + policy, QSettings::NativeFormat);
	QStringList values;
	const auto keys = settings.childKeys();
	for (const auto& key : keys)
	{
		values.append(settings.value(key).toString());
	}
	return values;
}

bool writePolicy(const Browser& browser, const QString& policy, const QStringList& values)
{
	QSettings settings(browser.policyKey + policy, QSettings::NativeFormat);
	settings.clear();
	for (int i = 0; i < values.size(); ++i)
	{
		settings.setValue(QString::number(i + 1), values[i]);
	}
	settings.sync();
	return settings.status() == QSettings::NoError;
}
#endif

}


QStringList BrowserPolicy::parseWebsites(const QStringList& lines)
{
	static const QRegularExpression schemeRX{QStringLiteral("^[a-z][a-z0-9+.-]*://"), QRegularExpression::CaseInsensitiveOption};
	static const QRegularExpression websiteRX{QStringLiteral("^[a-z0-9]([a-z0-9-]*[a-z0-9])?(\\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)+(:[0-9]{1,5})?(/[^\\s\"<>]*)?$"),
											  QRegularExpression::CaseInsensitiveOption};

	QStringList websites;
	for (const auto& line : lines)
	{
		auto website = line.trimmed().remove(schemeRX);

		// "example.com" includes all of its subdomains, "www.example.com" doesn't
		if (website.startsWith(QStringLiteral("www."), Qt::CaseInsensitive))
		{
			website.remove(0, 4);
		}
		if (website.endsWith(QLatin1Char('/')))
		{
			website.chop(1);
		}

		if (website.size() <= 500 && websiteRX.match(website).hasMatch() && websites.contains(website) == false &&
			websites.size() < MaximumWebsites)
		{
			websites.append(website);
		}
	}
	return websites;
}



BrowserPolicy::Mode BrowserPolicy::currentMode()
{
	const auto mode = StateStore().value(modeKey()).toInt();
	return mode == ApprovedOnly || mode == BlockRestricted ? Mode(mode) : Unrestricted;
}



qint64 BrowserPolicy::activeSince()
{
	return StateStore().value(sinceKey()).toLongLong();
}



bool BrowserPolicy::apply(Mode mode, const QStringList& websites)
{
#ifdef Q_OS_WIN
	StateStore store;
	const auto wasActive = currentMode() != Unrestricted;

	if (mode == Unrestricted && wasActive == false)
	{
		return true;
	}

	auto success = true;

	for (const auto& browser : browsers())
	{
		// remember lists which have been configured by an administrator
		if (wasActive == false)
		{
			for (const auto& policy : policies())
			{
				store.setValue(backupKey(browser, policy), readPolicy(browser, policy));
			}
		}

		QStringList blocked;
		QStringList allowed;

		switch (mode)
		{
		case ApprovedOnly:
			blocked = QStringList{QStringLiteral("*")};
			allowed = websites + QStringList{browser.newTabPage};
			break;
		case BlockRestricted:
			blocked = store.value(backupKey(browser, policies().at(0))).toStringList() + websites;
			allowed = store.value(backupKey(browser, policies().at(1))).toStringList();
			break;
		case Unrestricted:
			blocked = store.value(backupKey(browser, policies().at(0))).toStringList();
			allowed = store.value(backupKey(browser, policies().at(1))).toStringList();
			break;
		}

		success = writePolicy(browser, policies().at(0), blocked) && success;
		success = writePolicy(browser, policies().at(1), allowed) && success;
	}

	if (mode == Unrestricted)
	{
		store.clear();
	}
	else
	{
		store.setValue(modeKey(), int(mode));
		store.setValue(sinceKey(), QDateTime::currentSecsSinceEpoch());
	}
	store.sync();

	// makes running browsers load their policies again
	RefreshPolicyEx(TRUE, RP_FORCE);

	return success;
#else
	Q_UNUSED(mode)
	Q_UNUSED(websites)
	return false;
#endif
}
