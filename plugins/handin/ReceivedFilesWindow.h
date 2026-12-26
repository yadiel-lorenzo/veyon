// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>

#include "HandInReceiver.h"

class QLabel;
class QLineEdit;
class QTreeWidget;

// Shows the teacher who has sent which files
class ReceivedFilesWindow : public QDialog
{
	Q_OBJECT
public:
	ReceivedFilesWindow(HandInReceiver* receiver, QWidget* parent);

private:
	void addFile(const HandInReceiver::ReceivedFile& file);
	void browse();
	void openFolder();
	void updateSummary();

	HandInReceiver* m_receiver;
	QLineEdit* m_folder;
	QTreeWidget* m_list;
	QLabel* m_summary;
};
