// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QStringList>

// Disables and enables the cameras of a computer in the Windows device manager
class CameraControl
{
public:
	static bool isSupported();

	// disables all enabled cameras and returns the IDs of the devices which have been disabled
	static QStringList disableCameras();

	// enables the given devices and returns the IDs of the ones which could not be enabled
	// (e.g. because they are not plugged in at the moment)
	static QStringList enableDevices(const QStringList& deviceIds);
};
