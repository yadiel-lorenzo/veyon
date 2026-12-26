// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>

#include "BrowserPolicy.h"

class QPlainTextEdit;
class QTabWidget;

class WebsiteListDialog : public QDialog
{
	Q_OBJECT
public:
	explicit WebsiteListDialog(QWidget* parent);
	~WebsiteListDialog() override = default;

	static QStringList websites(BrowserPolicy::Mode mode);

	void showList(BrowserPolicy::Mode mode);

private:
	void accept() override;

	QPlainTextEdit* addList(const QString& title, const QString& hint, BrowserPolicy::Mode mode);

	QTabWidget* m_tabs;
	QPlainTextEdit* m_approved;
	QPlainTextEdit* m_restricted;
};
