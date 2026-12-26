// SPDX-License-Identifier: GPL-2.0-or-later

#include <functional>

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#endif

#include "SoundControl.h"

#ifdef Q_OS_WIN
namespace {

template<class T>
class ComPointer
{
public:
	ComPointer() = default;
	~ComPointer()
	{
		if (m_pointer)
		{
			m_pointer->Release();
		}
	}
	Q_DISABLE_COPY_MOVE(ComPointer)

	T* operator->() const
	{
		return m_pointer;
	}
	T** address()
	{
		return &m_pointer;
	}

private:
	T* m_pointer{nullptr};
};


class ComInitializer
{
public:
	ComInitializer() :
		m_result(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))
	{
	}
	~ComInitializer()
	{
		// COM may have been initialized in another mode already which is fine
		if (SUCCEEDED(m_result))
		{
			CoUninitialize();
		}
	}
	Q_DISABLE_COPY_MOVE(ComInitializer)

private:
	const HRESULT m_result;
};


void forEachDevice(const std::function<void(const QString&, IAudioEndpointVolume*)>& function)
{
	const ComInitializer comInitializer;

	ComPointer<IMMDeviceEnumerator> enumerator;
	ComPointer<IMMDeviceCollection> devices;
	UINT count = 0;
	if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
								reinterpret_cast<void**>(enumerator.address()))) ||
		FAILED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.address())) ||
		FAILED(devices->GetCount(&count)))
	{
		return;
	}

	for (UINT i = 0; i < count; ++i)
	{
		ComPointer<IMMDevice> device;
		ComPointer<IAudioEndpointVolume> volume;
		LPWSTR id = nullptr;
		if (FAILED(devices->Item(i, device.address())) || FAILED(device->GetId(&id)))
		{
			continue;
		}
		const auto deviceId = QString::fromWCharArray(id);
		CoTaskMemFree(id);

		if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(volume.address()))))
		{
			function(deviceId, volume.operator->());
		}
	}
}

}
#endif



bool SoundControl::isSupported()
{
#ifdef Q_OS_WIN
	return true;
#else
	return false;
#endif
}



QStringList SoundControl::muteDevices()
{
	QStringList mutedDevices;
#ifdef Q_OS_WIN
	forEachDevice([&mutedDevices](const QString& id, IAudioEndpointVolume* volume) {
		BOOL muted = FALSE;
		if (SUCCEEDED(volume->GetMute(&muted)) && muted == FALSE && SUCCEEDED(volume->SetMute(TRUE, nullptr)))
		{
			mutedDevices.append(id);
		}
	});
#endif
	return mutedDevices;
}



QStringList SoundControl::unmuteDevices(const QStringList& deviceIds)
{
	auto remainingDevices = deviceIds;
#ifdef Q_OS_WIN
	forEachDevice([&remainingDevices](const QString& id, IAudioEndpointVolume* volume) {
		if (remainingDevices.contains(id) && SUCCEEDED(volume->SetMute(FALSE, nullptr)))
		{
			remainingDevices.removeAll(id);
		}
	});
#endif
	return remainingDevices;
}
