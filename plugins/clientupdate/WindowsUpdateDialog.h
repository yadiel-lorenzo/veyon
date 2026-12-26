// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QTimer>

#include "ComputerControlInterface.h"
#include "WindowsUpdate.h"

class FeatureMessage;
class QLabel;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// Shows which computers need updates of Windows and the progress of the installation
class WindowsUpdateDialog : public QDialog
{
	Q_OBJECT
public:
	WindowsUpdateDialog(const ComputerControlInterfaceList& computers, QWidget* parent);

	void updateComputer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message);

private:
	struct Entry
	{
		ComputerControlInterface::Pointer computer;
		QTreeWidgetItem* item;
		WindowsUpdate::State state{WindowsUpdate::State::Idle};
		bool asked{false};
		int unansweredQueries{0};
	};

	void query();
	void install();
	void updateSummary();
	void setStatus(const Entry& entry, const QString& text, const QColor& color = {});

	static constexpr int QueryInterval = 2000;
	static constexpr int MaximumUnansweredQueries = 4;

	QList<Entry> m_entries;
	QLabel* m_summary;
	QTreeWidget* m_list;
	QPushButton* m_installButton;
	QTimer m_queryTimer;
};
