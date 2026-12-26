// SPDX-License-Identifier: GPL-2.0-or-later

#include <QMenu>
#include <QToolBar>

#include "Feature.h"
#include "FeatureGroupButton.h"
#include "ThemeIcons.h"
#include "VeyonMaster.h"


FeatureGroupButton::FeatureGroupButton(VeyonMaster& master, const Group& group) :
	ToolButton(group.icon, group.title, {}, group.description),
	m_master(master),
	m_group(group)
{
	setPopupMode(QToolButton::InstantPopup);
	reload();
}



const QList<FeatureGroupButton::Group>& FeatureGroupButton::groups()
{
	const auto icon = [](char16_t glyph, ThemeIcons::Color color, const QString& fallback) {
		return ThemeIcons::isAvailable() ? ThemeIcons::icon(glyph, color) : QIcon(fallback);
	};

	static const QList<Group> groups{
		{tr("Restrict"), tr("Block or allow Internet, camera and printing"),
		 icon(0xEA18, ThemeIcons::Orange, QStringLiteral(":/desktopservices/internet-web-browser.png")),
		 {QStringLiteral("InternetAccessControl"), QStringLiteral("CameraControl"), QStringLiteral("PrintingControl")}, true},
		{tr("Remote"), tr("View or control a computer"),
		 icon(0xE7F4, ThemeIcons::Teal, QStringLiteral(":/remoteaccess/krdc.png")),
		 {QStringLiteral("RemoteView"), QStringLiteral("RemoteControl")}, false},
		{tr("Open"), tr("Open an application or a website on the computers"),
		 icon(0xE8A7, ThemeIcons::Teal, QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png")),
		 {QStringLiteral("StartApp"), QStringLiteral("OpenWebsite")}, false},
		{tr("Files"), tr("Send files to students or collect their files"),
		 icon(0xE8B7, ThemeIcons::Green, QStringLiteral(":/filetransfer/distribute-files.png")),
		 {QStringLiteral("DistributeFiles"), QStringLiteral("FileCollect")}, false},
		{tr("Power"), tr("Power on, restart or power down computers"),
		 icon(0xE7E8, ThemeIcons::Red, QStringLiteral(":/powercontrol/system-shutdown.png")),
		 {QStringLiteral("PowerOn"), QStringLiteral("Reboot"), QStringLiteral("PowerDown")}, false},
		{tr("Users"), tr("Log users in or off"),
		 icon(0xE716, ThemeIcons::Gray, QStringLiteral(":/usersessioncontrol/login-user.png")),
		 {QStringLiteral("UserLogin"), QStringLiteral("UserLogoff")}, false},
	};
	return groups;
}



bool FeatureGroupButton::isGrouped(const Feature& feature)
{
	for (const auto& group : groups())
	{
		if (group.features.contains(feature.name()))
		{
			return true;
		}
	}
	return false;
}



void FeatureGroupButton::addGroups(VeyonMaster& master, QToolBar* toolBar)
{
	toolBar->addSeparator();

	for (const auto& group : groups())
	{
		auto button = new FeatureGroupButton(master, group);
		if (button->menu()->isEmpty())
		{
			// all features are disabled
			delete button;
			continue;
		}
		button->setObjectName(QStringLiteral("FeatureGroup") + group.features.constFirst());
		button->addTo(toolBar);
	}

	toolBar->addSeparator();
}



void FeatureGroupButton::reload()
{
	// this may be called while an action of the menu is being triggered
	if (menu())
	{
		menu()->close();
		menu()->deleteLater();
	}

	auto newMenu = new QMenu(this);
	newMenu->setToolTipsVisible(true);

	for (const auto& name : m_group.features)
	{
		for (const auto& feature : m_master.features())
		{
			if (feature.name() != name)
			{
				continue;
			}

			const auto subFeatures = m_master.subFeatures(feature.uid());
			if (subFeatures.isEmpty())
			{
				addFeature(newMenu, feature);
				continue;
			}

			auto subMenu = newMenu;
			if (m_group.flat == false)
			{
				subMenu = newMenu->addMenu(ThemeIcons::featureIcon(feature), feature.displayName());
				subMenu->setToolTipsVisible(true);
			}
			else if (newMenu->isEmpty() == false)
			{
				newMenu->addSeparator();
			}

			for (const auto& subFeature : subFeatures)
			{
				addFeature(subMenu, subFeature);
			}
		}
	}

	setMenu(newMenu);
}



void FeatureGroupButton::addFeature(QMenu* menu, const Feature& feature)
{
	auto action = menu->addAction(ThemeIcons::featureIcon(feature), feature.displayName());
	action->setShortcut(feature.shortcut());
	action->setToolTip(feature.description());
	connect(action, &QAction::triggered, this, [this, feature]() { m_master.runFeature(feature); });
}
