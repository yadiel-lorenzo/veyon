// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QUrl>

class QComboBox;
class QLineEdit;

class StartExamDialog : public QDialog
{
	Q_OBJECT
public:
	explicit StartExamDialog(QWidget* parent);
	~StartExamDialog() override = default;

	QUrl url() const;
	int browser() const;

private:
	void accept() override;

	QLineEdit* m_url;
	QComboBox* m_browser;
};
