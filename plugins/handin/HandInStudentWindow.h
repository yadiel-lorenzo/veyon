// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFile>
#include <QTimer>
#include <QUuid>
#include <QWidget>

class FeatureMessage;
class QLabel;
class QProgressBar;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class VeyonWorkerInterface;

// Window in which students choose files and send them to the teacher
class HandInStudentWindow : public QWidget
{
	Q_OBJECT
public:
	explicit HandInStudentWindow(VeyonWorkerInterface& worker);
	~HandInStudentWindow() override = default;

	void handleMessage(const FeatureMessage& message);

protected:
	void closeEvent(QCloseEvent* event) override;
	void dragEnterEvent(QDragEnterEvent* event) override;
	void dropEvent(QDropEvent* event) override;

private:
	void browse();
	void addFiles(const QStringList& files);
	void send();
	void sendNextFile();
	void sendData();
	void finishFile(bool success, const QString& text);
	void updateControls();

	// the teacher's computer does not answer anymore
	static constexpr int Timeout = 30000;
	// the teacher decides about shared files
	static constexpr int DecisionTimeout = 10 * 60 * 1000;

	VeyonWorkerInterface& m_worker;

	QTreeWidget* m_list;
	QPushButton* m_browseButton;
	QPushButton* m_sendButton;
	QProgressBar* m_progress;
	QLabel* m_status;

	QTreeWidgetItem* m_currentItem{nullptr};
	QFile m_file;
	QUuid m_transferId;
	qint64 m_size{0};
	int m_unacknowledged{0};
	bool m_started{false};
	bool m_shared{false};
	QTimer m_timeoutTimer;
};
