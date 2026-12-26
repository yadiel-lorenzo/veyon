// SPDX-License-Identifier: GPL-2.0-or-later

#include <QProcess>

#include "PlatformCoreFunctions.h"
#include "PlatformUserFunctions.h"
#include "VeyonCore.h"
#include "WindowsUpdate.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>

namespace {

// services which have been disabled cannot be started by Windows Update
void enableService(const wchar_t* name)
{
	const auto manager = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
	if (manager == nullptr)
	{
		return;
	}

	const auto service = OpenServiceW(manager, name, SERVICE_QUERY_CONFIG | SERVICE_CHANGE_CONFIG);
	if (service)
	{
		DWORD size = 0;
		QueryServiceConfigW(service, nullptr, 0, &size);
		QByteArray buffer(qsizetype(size), 0);
		const auto config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
		if (size > 0 && QueryServiceConfigW(service, config, size, &size) && config->dwStartType == SERVICE_DISABLED &&
			ChangeServiceConfigW(service, SERVICE_NO_CHANGE, SERVICE_DEMAND_START, SERVICE_NO_CHANGE,
								 nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr) == FALSE)
		{
			vWarning() << "could not enable" << QString::fromWCharArray(name) << GetLastError();
		}
		CloseServiceHandle(service);
	}
	CloseServiceHandle(manager);
}

}
#endif


void WindowsUpdate::checkNow()
{
#ifdef Q_OS_WIN
	for (const auto* name : {L"wuauserv", L"UsoSvc", L"BITS", L"DoSvc", L"CryptSvc"})
	{
		enableService(name);
	}
#endif

	const QString windows = qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows"));

	if (QProcess::startDetached(windows + QStringLiteral("\\System32\\UsoClient.exe"), {QStringLiteral("StartInteractiveScan")}) == false)
	{
		vWarning() << "could not start the search for updates of Windows";
	}

	// shows the page with the button and clicks it
	auto& platform = VeyonCore::platform();
	const auto user = platform.userFunctions().queryCurrentUserProperty(PlatformUserFunctions::UserProperty::LoginName);
	if (user.isEmpty() == false &&
		platform.coreFunctions().runProgramAsUser(windows + QStringLiteral("\\explorer.exe"), {QStringLiteral("ms-settings:windowsupdate-action")}, user,
												  platform.coreFunctions().activeDesktopName()) == false)
	{
		vWarning() << "could not open the settings of Windows Update";
	}
}
