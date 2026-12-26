// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QUuid>

class UserConfig;

// Groups of computers created by the teacher. They are independent of the locations.
class ComputerGroups
{
public:
	struct Group
	{
		QString name;
		QSet<QUuid> computers;
	};

	using List = QList<Group>;

	static List load(const UserConfig& config);
	static void save(UserConfig& config, const List& groups);
};
