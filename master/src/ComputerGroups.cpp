// SPDX-License-Identifier: GPL-2.0-or-later

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "ComputerGroups.h"
#include "UserConfig.h"

namespace {

QString key()
{
	return QStringLiteral("ComputerGroups");
}

QString parentKey()
{
	return QStringLiteral("UI");
}

}


ComputerGroups::List ComputerGroups::load(const UserConfig& config)
{
	List groups;

	const auto array = QJsonDocument::fromJson(config.value(key(), parentKey(), QString{}).toString().toUtf8()).array();
	for (const auto& value : array)
	{
		Group group;
		group.name = value.toObject()[QStringLiteral("name")].toString();
		const auto computers = value.toObject()[QStringLiteral("computers")].toArray();
		for (const auto& computer : computers)
		{
			group.computers.insert(QUuid(computer.toString()));
		}
		if (group.name.isEmpty() == false)
		{
			groups.append(group);
		}
	}

	return groups;
}



void ComputerGroups::save(UserConfig& config, const List& groups)
{
	QJsonArray array;
	for (const auto& group : groups)
	{
		QJsonArray computers;
		for (const auto& computer : group.computers)
		{
			computers.append(computer.toString());
		}
		array.append(QJsonObject{{QStringLiteral("name"), group.name}, {QStringLiteral("computers"), computers}});
	}

	config.setValue(key(), QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact)), parentKey());
	config.flushStore();
}
