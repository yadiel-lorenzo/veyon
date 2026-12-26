// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ComputerControlInterface.h"

// Tells whether a student has asked for help. It's stored as a property of the control interface of
// the computer.
class HelpRequest
{
public:
	static QUuid propertyId()
	{
		return QUuid{QStringLiteral("4f0a7d92-5c1b-4e38-9b6e-d27a80c3e5f1")};
	}

	static bool isActive(const ComputerControlInterface::Pointer& controlInterface)
	{
		return controlInterface.isNull() == false &&
			controlInterface->state() == ComputerControlInterface::State::Connected &&
			controlInterface->queryProperty(propertyId()).toBool();
	}
};
