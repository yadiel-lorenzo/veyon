// SPDX-License-Identifier: GPL-2.0-or-later

#include "CameraControl.h"

#ifdef Q_OS_WIN

#include <winsock2.h>
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>

#include <array>
#include <functional>

namespace {

// device setup class "Camera"
constexpr GUID CameraClassGuid = {0xca3e7ab9, 0xb4c3, 0x4ae6, {0x82, 0x51, 0x57, 0x9e, 0xf9, 0x33, 0x89, 0x0f}};

constexpr ULONG ProblemDisabled = 22;

QString deviceId(HDEVINFO devices, SP_DEVINFO_DATA* device)
{
	std::array<wchar_t, 512> buffer{};
	if (SetupDiGetDeviceInstanceIdW(devices, device, buffer.data(), DWORD(buffer.size()), nullptr))
	{
		return QString::fromWCharArray(buffer.data());
	}
	return {};
}

bool isCamera(HDEVINFO devices, SP_DEVINFO_DATA* device)
{
	if (IsEqualGUID(device->ClassGuid, CameraClassGuid))
	{
		return true;
	}

	// older drivers register webcams as imaging devices (like scanners), so check for the USB video driver
	std::array<wchar_t, 256> service{};
	return SetupDiGetDeviceRegistryPropertyW(devices, device, SPDRP_SERVICE, nullptr,
											 reinterpret_cast<PBYTE>(service.data()),
											 DWORD((service.size() - 1) * sizeof(wchar_t)), nullptr) &&
		QString::fromWCharArray(service.data()).compare(QStringLiteral("usbvideo"), Qt::CaseInsensitive) == 0;
}

bool isDisabled(const SP_DEVINFO_DATA& device)
{
	ULONG status = 0;
	ULONG problem = 0;
	return CM_Get_DevNode_Status(&status, &problem, device.DevInst, 0) == CR_SUCCESS &&
		(status & DN_HAS_PROBLEM) && problem == ProblemDisabled;
}

bool changeState(HDEVINFO devices, SP_DEVINFO_DATA* device, DWORD state)
{
	SP_PROPCHANGE_PARAMS params{};
	params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
	params.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
	params.StateChange = state;
	params.Scope = DICS_FLAG_GLOBAL;

	return SetupDiSetClassInstallParamsW(devices, device, &params.ClassInstallHeader, sizeof(params)) &&
		SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, devices, device);
}

void forEachDevice(const std::function<void(HDEVINFO, SP_DEVINFO_DATA*)>& functor)
{
	const auto devices = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
	if (devices == INVALID_HANDLE_VALUE)
	{
		return;
	}

	SP_DEVINFO_DATA device{};
	device.cbSize = sizeof(device);
	for (DWORD i = 0; SetupDiEnumDeviceInfo(devices, i, &device); ++i)
	{
		functor(devices, &device);
	}

	SetupDiDestroyDeviceInfoList(devices);
}

}

bool CameraControl::isSupported()
{
	return true;
}



QStringList CameraControl::disableCameras()
{
	QStringList disabledDevices;

	forEachDevice([&](HDEVINFO devices, SP_DEVINFO_DATA* device) {
		if (isCamera(devices, device) && isDisabled(*device) == false &&
			changeState(devices, device, DICS_DISABLE))
		{
			disabledDevices.append(deviceId(devices, device));
		}
	});

	return disabledDevices;
}



QStringList CameraControl::enableDevices(const QStringList& deviceIds)
{
	auto remainingDevices = deviceIds;

	if (remainingDevices.isEmpty() == false)
	{
		forEachDevice([&](HDEVINFO devices, SP_DEVINFO_DATA* device) {
			const auto id = deviceId(devices, device);
			if (remainingDevices.contains(id) && changeState(devices, device, DICS_ENABLE))
			{
				remainingDevices.removeAll(id);
			}
		});
	}

	return remainingDevices;
}

#else

bool CameraControl::isSupported()
{
	return false;
}



QStringList CameraControl::disableCameras()
{
	return {};
}



QStringList CameraControl::enableDevices(const QStringList& deviceIds)
{
	return deviceIds;
}

#endif
