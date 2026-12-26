// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

// Closes the programs which have an open window on the desktop of the user. Windows itself,
// services, background programs and Veyon are not touched.
class ProgramCloser : public QObject
{
	Q_OBJECT
public:
	explicit ProgramCloser(QObject* parent = nullptr);

	// without force, programs can ask the user to save open documents and may stay open
	void closeAll(bool force);

private:
	static constexpr int ForceDelay = 3000;
};
