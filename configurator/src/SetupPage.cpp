// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSysInfo>
#include <QVBoxLayout>

#include "PlatformCoreFunctions.h"
#include "SetupPage.h"
#include "VeyonConfiguration.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#endif


SetupPage::SetupPage(QWidget* parent) :
	ConfigurationPage(parent),
	m_layout(new QVBoxLayout(this)),
	m_computerName(new QLineEdit),
	m_renameButton(new QPushButton(tr("Change name"))),
	m_windowsLogin(new QRadioButton(tr("Windows user name and password"))),
	m_keyFile(new QRadioButton(tr("Key file (no password when opening Veyon Master)"))),
	m_openRoom(new QCheckBox(tr("Show the room of this computer when Veyon Master starts"))),
	m_hideOwnComputer(new QCheckBox(tr("Do not show this computer in the list"))),
	m_confirm(new QCheckBox(tr("Ask before shutting down, restarting or logging off computers"))),
	m_quality(new QComboBox)
{
	setWindowTitle(tr("Start"));
	setWindowIcon(QIcon(QStringLiteral(":/core/icon64.png")));

	m_layout->setSpacing(14);

	auto nameCard = addCard(tr("Name of this computer"), tr("For example 237-01. Windows has to be restarted afterwards."));
	auto nameRow = new QHBoxLayout;
	m_computerName->setMaxLength(15);
	nameRow->addWidget(m_computerName, 1);
	nameRow->addWidget(m_renameButton);
	nameCard->addLayout(nameRow);
	connect(m_computerName, &QLineEdit::textChanged, this, [this]() {
		const auto name = m_computerName->text().trimmed();
		m_renameButton->setEnabled(isValidComputerName(name) && name.compare(currentComputerName(), Qt::CaseInsensitive) != 0);
	});
	connect(m_renameButton, &QPushButton::clicked, this, &SetupPage::renameComputer);

	auto loginCard = addCard(tr("How do you log in?"), tr("Choose the same on the computers of the students and on your own."));
	loginCard->addWidget(m_windowsLogin);
	loginCard->addWidget(m_keyFile);
	auto keysButton = new QPushButton(tr("Create or import keys..."));
	connect(keysButton, &QPushButton::clicked, this, [this]() { Q_EMIT pageRequested(QStringLiteral("AuthKeysConfigurationPage")); });
	connect(m_keyFile, &QRadioButton::toggled, keysButton, &QWidget::setVisible);
	keysButton->setVisible(false);
	loginCard->addWidget(keysButton, 0, Qt::AlignLeft);

	auto roomsCard = addCard(tr("Rooms and computers"), tr("Only needed on the computer of the teacher."));
	auto roomsButton = new QPushButton(tr("Add rooms and computers..."));
	connect(roomsButton, &QPushButton::clicked, this, [this]() { Q_EMIT pageRequested(QStringLiteral("BuiltinDirectoryConfigurationPage")); });
	roomsCard->addWidget(roomsButton, 0, Qt::AlignLeft);

	auto masterCard = addCard(tr("Veyon Master"), {});
	masterCard->addWidget(m_openRoom);
	masterCard->addWidget(m_hideOwnComputer);
	masterCard->addWidget(m_confirm);
	auto qualityRow = new QHBoxLayout;
	qualityRow->addWidget(new QLabel(tr("Small pictures of the computers:")));
	using Quality = VncConnectionConfiguration::Quality;
	m_quality->addItem(tr("Best quality"), QVariant::fromValue(Quality::Highest));
	m_quality->addItem(tr("High quality (recommended)"), QVariant::fromValue(Quality::High));
	m_quality->addItem(tr("Medium quality"), QVariant::fromValue(Quality::Medium));
	m_quality->addItem(tr("Slow network"), QVariant::fromValue(Quality::Low));
	qualityRow->addWidget(m_quality);
	qualityRow->addStretch();
	masterCard->addLayout(qualityRow);

	auto allButton = new QPushButton(tr("Show all settings"));
	allButton->setFlat(true);
	connect(allButton, &QPushButton::clicked, this, &SetupPage::allSettingsRequested);
	m_layout->addWidget(allButton, 0, Qt::AlignLeft);
	m_layout->addStretch();
}



QVBoxLayout* SetupPage::addCard(const QString& title, const QString& description)
{
	auto card = new QFrame;
	card->setFrameShape(QFrame::StyledPanel);

	auto layout = new QVBoxLayout(card);
	layout->setContentsMargins(18, 14, 18, 16);
	layout->setSpacing(8);

	auto titleLabel = new QLabel(title);
	auto font = titleLabel->font();
	font.setPointSizeF(font.pointSizeF() * 1.2);
	font.setBold(true);
	titleLabel->setFont(font);
	layout->addWidget(titleLabel);

	if (description.isEmpty() == false)
	{
		auto descriptionLabel = new QLabel(description);
		descriptionLabel->setWordWrap(true);
		layout->addWidget(descriptionLabel);
	}

	m_layout->addWidget(card);

	return layout;
}



void SetupPage::resetWidgets()
{
	const auto& config = VeyonCore::config();

	m_computerName->setText(currentComputerName());
	m_keyFile->setChecked(config.authenticationMethod() == VeyonCore::AuthenticationMethod::KeyFileAuthentication);
	m_windowsLogin->setChecked(m_keyFile->isChecked() == false);
	m_openRoom->setChecked(config.autoSelectCurrentLocation());
	m_hideOwnComputer->setChecked(config.hideLocalComputer());
	m_confirm->setChecked(config.confirmUnsafeActions());
	m_quality->setCurrentIndex(std::min(int(config.computerMonitoringImageQuality()), m_quality->count() - 1));
}



void SetupPage::connectWidgetsToProperties()
{
	auto& config = VeyonCore::config();

	connect(m_keyFile, &QRadioButton::toggled, this, [&config](bool on) {
		config.setAuthenticationMethod(on ? VeyonCore::AuthenticationMethod::KeyFileAuthentication : VeyonCore::AuthenticationMethod::LogonAuthentication);
	});
	connect(m_openRoom, &QCheckBox::toggled, this, [&config](bool on) { config.setAutoSelectCurrentLocation(on); });
	connect(m_hideOwnComputer, &QCheckBox::toggled, this, [&config](bool on) { config.setHideLocalComputer(on); });
	connect(m_confirm, &QCheckBox::toggled, this, [&config](bool on) { config.setConfirmUnsafeActions(on); });
	connect(m_quality, qOverload<int>(&QComboBox::activated), this, [this, &config](int index) {
		config.setComputerMonitoringImageQuality(m_quality->itemData(index).value<VncConnectionConfiguration::Quality>());
	});
}



QString SetupPage::currentComputerName()
{
#ifdef Q_OS_WIN
	// also known if Windows has not been restarted since the last change
	const QSettings settings(QStringLiteral("HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\ComputerName\\ComputerName"), QSettings::NativeFormat);
	const auto name = settings.value(QStringLiteral("ComputerName")).toString();
	if (name.isEmpty() == false)
	{
		return name;
	}
#endif
	return QSysInfo::machineHostName();
}



bool SetupPage::isValidComputerName(const QString& name)
{
	static const QRegularExpression validRX{QStringLiteral("^(?![0-9]+$)[A-Za-z0-9]([A-Za-z0-9-]{0,13}[A-Za-z0-9])?$")};
	return validRX.match(name).hasMatch();
}



void SetupPage::renameComputer()
{
	const auto name = m_computerName->text().trimmed();

#ifdef Q_OS_WIN
	wchar_t domain[256] = {};
	DWORD size = 256;
	if (GetComputerNameExW(ComputerNamePhysicalDnsDomain, domain, &size) && size > 0)
	{
		QMessageBox::information(this, windowTitle(), tr("This computer belongs to a domain of the school. Its name can only be changed by the administrator of the network."));
		return;
	}
#endif

	if (QMessageBox::question(this, tr("Change name"), tr("Change the name of this computer from %1 to %2?\n\n"
														  "If it is in the list of Veyon Master with the old name, change it there as well.").arg(currentComputerName(), name)) != QMessageBox::Yes)
	{
		return;
	}

#ifdef Q_OS_WIN
	if (SetComputerNameExW(ComputerNamePhysicalDnsHostname, reinterpret_cast<const wchar_t*>(name.utf16())) == FALSE)
	{
		QMessageBox::critical(this, tr("Change name"), tr("The name could not be changed (error %1).").arg(GetLastError()));
		return;
	}
#endif

	m_renameButton->setEnabled(false);

	if (QMessageBox::question(this, tr("Change name"), tr("The new name is used after a restart. Restart this computer now? Save your work first."),
							  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
	{
		VeyonCore::platform().coreFunctions().reboot();
	}
}
