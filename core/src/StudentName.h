// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ComputerControlInterface.h"

// Name which a student has entered in the student register. It's stored as a property of the control
// interface of the computer.
class StudentName
{
public:
	static constexpr int MaximumLength = 60;

	static QUuid propertyId()
	{
		return QUuid{QStringLiteral("b5dfba7c-6b0a-4a0c-9f0e-6b6df8f7e1a4")};
	}

	// returns an empty string if nobody is registered at the computer
	static QString get(const ComputerControlInterface::Pointer& controlInterface)
	{
		if (controlInterface.isNull() || controlInterface->state() != ComputerControlInterface::State::Connected)
		{
			return {};
		}
		return controlInterface->queryProperty(propertyId()).toString();
	}

	static QString sanitize(const QString& name)
	{
		return name.simplified().remove(QLatin1Char('<')).remove(QLatin1Char('>')).left(MaximumLength);
	}
};
