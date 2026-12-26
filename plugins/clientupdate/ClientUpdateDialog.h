// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QTimer>
#include <QUuid>

#include "ComputerControlInterface.h"
#include "SoftwareUpdate.h"

class FeatureMessage;
class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// Shows the versions of all computers and the progress of the update
class ClientUpdateDialog : public QDialog
{
	Q_OBJECT
public:
	ClientUpdateDialog(const ComputerControlInterfaceList& computers, QWidget* parent);

	void updateComputer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message);

private:
	struct Entry
	{
		ComputerControlInterface::Pointer computer;
		QTreeWidgetItem* item;
		QVersionNumber version;
		bool requested{false};
		int unansweredQueries{0};
	};

	void query();
	void startUpdate();
	void updateSummary();
	void setStatus(const Entry& entry, const QString& text, const QColor& color = {});
	bool needsUpdate(const Entry& entry) const;

	static constexpr int QueryInterval = 2000;
	static constexpr int MaximumUnansweredQueries = 4;

	QList<Entry> m_entries;
	SoftwareUpdate m_update;
	QVersionNumber m_newestVersion;
	QLabel* m_summary;
	QTreeWidget* m_list;
	QPushButton* m_updateButton;
	QTimer m_queryTimer;
};
