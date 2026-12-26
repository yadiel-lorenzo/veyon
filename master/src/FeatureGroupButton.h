// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ToolButton.h"

class Feature;
class VeyonMaster;

// Button in the main toolbar which provides several related features in a menu
class FeatureGroupButton : public ToolButton
{
	Q_OBJECT
public:
	struct Group
	{
		QString title;
		QString description;
		QIcon icon;
		QStringList features;
		// show sub features directly in the menu instead of in sub menus
		bool flat;
	};

	FeatureGroupButton(VeyonMaster& master, const Group& group);
	~FeatureGroupButton() override = default;

	static bool isGrouped(const Feature& feature);
	static void addGroups(VeyonMaster& master, QToolBar* toolBar);

	void reload();

private:
	static const QList<Group>& groups();

	void addFeature(QMenu* menu, const Feature& feature);

	VeyonMaster& m_master;
	const Group m_group;
};
