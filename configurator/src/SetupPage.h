// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ConfigurationPage.h"

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QVBoxLayout;

// The few settings which almost everybody needs
class SetupPage : public ConfigurationPage
{
	Q_OBJECT
public:
	explicit SetupPage(QWidget* parent = nullptr);

	void resetWidgets() override;
	void connectWidgetsToProperties() override;

	void applyConfiguration() override
	{
	}

Q_SIGNALS:
	// class name of the page
	void pageRequested(const QString& page);
	void allSettingsRequested();

private:
	QVBoxLayout* addCard(const QString& title, const QString& description);
	void renameComputer();
	static QString currentComputerName();
	static bool isValidComputerName(const QString& name);

	QVBoxLayout* m_layout;
	QLineEdit* m_computerName;
	QPushButton* m_renameButton;
	QRadioButton* m_windowsLogin;
	QRadioButton* m_keyFile;
	QCheckBox* m_openRoom;
	QCheckBox* m_hideOwnComputer;
	QCheckBox* m_confirm;
	QComboBox* m_quality;
};
