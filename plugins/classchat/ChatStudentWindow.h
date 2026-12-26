// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class FeatureMessage;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class VeyonWorkerInterface;

class ChatStudentWindow : public QWidget
{
	Q_OBJECT
public:
	explicit ChatStudentWindow(VeyonWorkerInterface& worker);
	~ChatStudentWindow() override = default;

	void receive(const FeatureMessage& message);

protected:
	void closeEvent(QCloseEvent* event) override;

private:
	void send();
	void append(QPlainTextEdit* history, const QString& sender, const QString& text);
	void updateHint();

	static constexpr int SendInterval = 1000;

	VeyonWorkerInterface& m_worker;
	bool m_groupChat{false};

	QTabWidget* m_tabs;
	QPlainTextEdit* m_privateHistory;
	QPlainTextEdit* m_classHistory;
	QLabel* m_hint;
	QLineEdit* m_input;
	QPushButton* m_sendButton;
};
