// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// Same as a click on "Check for updates" in the settings of Windows. Windows downloads and installs
// the updates by itself afterwards.
class WindowsUpdate
{
public:
	static void checkNow();
};
