// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QStringList>

// Mutes speakers and headphones
class SoundControl
{
public:
	static bool isSupported();

	// mutes all devices and returns the IDs of those which were not muted before
	static QStringList muteDevices();

	// returns the IDs of the devices which are not available at the moment
	static QStringList unmuteDevices(const QStringList& deviceIds);
};
