// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class QLabel;
class QPushButton;

// Message for students in the corner of the screen with a button. Unlike the notifications of Windows
// it's also shown if notifications have been turned off, and it does not take the keyboard focus.
class StudentNotice : public QWidget
{
	Q_OBJECT
public:
	StudentNotice(const QIcon& icon, const QString& title, const QString& text, const QString& buttonText);

	void showInCorner();

Q_SIGNALS:
	void accepted();

protected:
	void paintEvent(QPaintEvent* event) override;

private:
	static constexpr int Shadow = 14;
	static constexpr int IconSize = 44;
	static constexpr int DisplayTime = 60 * 1000;
};
