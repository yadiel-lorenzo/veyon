// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>

#include "ComputerControlInterface.h"
#include "ComputerGroups.h"

class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;

class GroupDialog : public QDialog
{
	Q_OBJECT
public:
	GroupDialog(const ComputerGroups::List& groups, const ComputerControlInterfaceList& computers, QWidget* parent);

	// creates a group with the given computers right away
	void addGroup(const QSet<QUuid>& computers);

	void setCurrentGroup(int index);
	int currentGroup() const;

	const ComputerGroups::List& groups() const
	{
		return m_groups;
	}

private:
	QString askForName(const QString& title, const QString& name);
	void renameGroup();
	void removeGroup();
	void setAllChecked(bool checked);
	void showGroup();
	void updateComputer(QListWidgetItem* item);
	void updateGroupItem(int index);
	QListWidgetItem* createItem(QListWidget* list, const QString& text) const;

	ComputerGroups::List m_groups;
	QListWidget* m_groupList;
	QListWidget* m_computerList;
	QLabel* m_hint;
	QList<QPushButton*> m_groupButtons;
	bool m_updating{false};
};
