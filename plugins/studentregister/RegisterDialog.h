// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>

class QLineEdit;

// Asks a student for the name. Can't be closed without entering one.
class RegisterDialog : public QDialog
{
	Q_OBJECT
public:
	RegisterDialog();
	~RegisterDialog() override = default;

	QString name() const;

protected:
	void closeEvent(QCloseEvent* event) override;

private:
	void accept() override;
	void reject() override;

	QLineEdit* m_name;
};
