// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QList>
#include <QUuid>

class QCheckBox;
class QLabel;
class QListView;
class QStackedWidget;
class QStandardItemModel;
class QToolButton;
class QTreeView;

// Shows all saved applications and websites so that they can be opened on the computers of the students
class LaunchDialog : public QDialog
{
	Q_OBJECT
public:
	struct Item
	{
		QUuid uid;
		QString name;
		QString path;
		bool isWebsite;
		// the ones of Veyon Configurator can only be removed there
		bool isRemovable;
	};

	LaunchDialog(const QString& target, QWidget* parent);

	void setItems(const QList<Item>& items);
	void setView(bool largeIcons);
	void setStatus(const QString& text);

Q_SIGNALS:
	void addApplicationRequested();
	void addWebsiteRequested();
	void sendRequested(const QList<QUuid>& items);
	void removeRequested(const QList<QUuid>& items);
	void viewChanged(bool largeIcons);

private:
	void updateList();
	void updateButtons();
	QList<QUuid> selectedItems() const;
	void send();
	void removeItems();

	static constexpr int UidRole = Qt::UserRole;
	static constexpr int RemovableRole = Qt::UserRole + 1;
	static constexpr int LargeIconSize = 48;

	QList<Item> m_items;
	QStandardItemModel* m_model;
	QStackedWidget* m_views;
	QTreeView* m_details;
	QListView* m_icons;
	QToolButton* m_sendButton;
	QToolButton* m_removeButton;
	QToolButton* m_detailsButton;
	QToolButton* m_iconsButton;
	QCheckBox* m_showApplications;
	QCheckBox* m_showWebsites;
	QLabel* m_status;
};
