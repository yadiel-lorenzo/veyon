// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QTimer>
#include <QWidget>

#include "ComputerGroups.h"
#include "Feature.h"

class QScrollArea;
class QStackedWidget;
class QTabBar;
class QToolButton;
class ToolButton;
class VeyonMaster;

// All functions of Veyon Master sorted by task. The first tab can be customized. The functions are
// applied to the chosen group of computers.
class Ribbon : public QWidget
{
	Q_OBJECT
public:
	explicit Ribbon(VeyonMaster& master, QWidget* parent);

	// has to be called whenever functions with sub functions have changed
	void reloadMenus();

	struct Page
	{
		QString title;
		// names of features, an empty name is a separator
		QStringList commands;
	};

	// all functions by category, also used by the context menu of the computers
	static QList<Page> pages(const VeyonMaster& master);
	// features which are switched off by another feature
	static bool isSetting(const QString& command);
	static QHash<QString, QString> switches();
	static Feature findFeature(const VeyonMaster& master, const QString& name);
	// short name for buttons and menus
	static QString title(const Feature& feature);
	static QIcon icon(const VeyonMaster& master, const Feature& feature);

Q_SIGNALS:
	void refreshRequested();

protected:
	void resizeEvent(QResizeEvent* event) override;

private:
	struct Button
	{
		ToolButton* button;
		QString command;
		Feature feature;
		// switches the feature off again if the button is a switch
		Feature offFeature;
	};

	static QStringList defaultHomeCommands();
	QStringList homeCommands() const;
	void setHomeCommands(const QStringList& commands);

	Feature findFeature(const QString& name) const
	{
		return findFeature(m_master, name);
	}
	QString commandTitle(const QString& command) const;

	QWidget* createPage(const QStringList& commands, bool home);
	void rebuildHome();
	ToolButton* createButton(const QString& command, bool home);
	void run(const QString& command);
	void runSubFeature(const Feature& parent, const Feature& feature);
	void updateMenu(const Button& button);

	bool isWhiteboardShared() const;
	void showWhiteboardMenu();
	void shareWhiteboard(const QString& demoFeature);
	static void openWhiteboard();

	void updateStates();
	void updateHeight();
	void showButtonMenu(ToolButton* button, const QString& command, bool home, QPoint position);
	void customizeHome();

	void createGroupButton();
	void updateGroupMenu();
	void setGroup(int index);
	void editGroups(bool fromSelection);

	static constexpr int StateUpdateInterval = 1000;

	VeyonMaster& m_master;
	QList<Page> m_pages;
	QList<Button> m_buttons;
	QTabBar* m_tabs;
	QStackedWidget* m_stack;
	QToolButton* m_groupButton;
	QTimer m_stateTimer;

	ComputerGroups::List m_groups;
	// -1: all computers
	int m_currentGroup{-1};

	bool m_whiteboardShared{false};
};
