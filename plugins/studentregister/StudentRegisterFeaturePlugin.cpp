// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>

#include "FeatureWorkerManager.h"
#include "PlatformCoreFunctions.h"
#include "RegisterDialog.h"
#include "StudentName.h"
#include "StudentRegisterFeaturePlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "VeyonWorkerInterface.h"

namespace {

// Veyon Server is restarted whenever a user logs on or off, so the name has to be stored
class StateStore : public QSettings
{
public:
#ifdef Q_OS_WIN
	StateStore() :
		QSettings(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Veyon Solutions\\VeyonStudentRegister"), QSettings::NativeFormat)
	{
	}
#else
	StateStore() :
		QSettings(QStringLiteral("/var/lib/veyon-student-register.conf"), QSettings::IniFormat)
	{
	}
#endif
};

QString nameKey()
{
	return QStringLiteral("Name");
}

QString sinceKey()
{
	return QStringLiteral("Since");
}

QString csvField(QString value)
{
	// spreadsheet programs must not treat names as formulas
	if (value.isEmpty() == false && QStringLiteral("=+-@").contains(value.at(0)))
	{
		value.prepend(QLatin1Char('\''));
	}
	return QLatin1Char('"') + value.replace(QLatin1Char('"'), QStringLiteral("\"\"")) + QLatin1Char('"');
}

}


StudentRegisterFeaturePlugin::StudentRegisterFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_registerFeature(QStringLiteral("StudentRegister"),
					  Feature::Flag::Action | Feature::Flag::AllComponents,
					  Feature::Uid("9d3f7f0b-5a7e-4f3b-9d53-0b8f6a1c2e47"), Feature::Uid(),
					  tr("Register"), {},
					  tr("Let students enter their names and show them instead of the computer names."),
					  QStringLiteral(":/core/identify-user.png")),
	m_requestNamesFeature(QStringLiteral("RequestStudentNames"),
						  Feature::Flag::Action | Feature::Flag::Master,
						  Feature::Uid("0c6f1a0e-2f6d-4c1c-8a53-7e2b9d4f6a18"), m_registerFeature.uid(),
						  tr("Ask students for their names"), {}, {}),
	m_signOutFeature(QStringLiteral("SignOutStudents"),
					 Feature::Flag::Action | Feature::Flag::Master,
					 Feature::Uid("5b2e8d74-91c6-4b7e-a0d8-3f5c7e9a1b62"), m_registerFeature.uid(),
					 tr("Sign out students"), {}, {}),
	m_saveAttendanceFeature(QStringLiteral("SaveAttendance"),
							Feature::Flag::Action | Feature::Flag::Master,
							Feature::Uid("e8a4c5d1-37f2-4e96-b1c3-6d0a8f2b5c79"), m_registerFeature.uid(),
							tr("Save attendance list..."), {}, {}),
	m_features({m_registerFeature, m_requestNamesFeature, m_signOutFeature, m_saveAttendanceFeature})
{
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		// forget names of previous lessons, but keep them if a computer is restarted during a lesson
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, []() {
			StateStore store;
			const auto age = QDateTime::currentSecsSinceEpoch() - store.value(sinceKey()).toLongLong();
			if (age < 0 || age > MaximumAgeAfterRestart)
			{
				store.remove(nameKey());
				store.remove(sinceKey());
			}
		});
	}
	else if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		m_name = StudentName::sanitize(StateStore().value(nameKey()).toString());
		m_nameVersion = m_name.isEmpty() ? 0 : 1;
	}
}



bool StudentRegisterFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
												  const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (hasFeature(featureUid) == false || featureUid == m_saveAttendanceFeature.uid())
	{
		return false;
	}

	auto controlInterfaces = computerControlInterfaces;
	controlInterfaces.removeLocalHostInterfaces();

	if (operation == Operation::Stop || (operation == Operation::Start && featureUid == m_signOutFeature.uid()))
	{
		sendFeatureMessage(FeatureMessage{m_registerFeature.uid(), Command::SignOut}, controlInterfaces);
		return true;
	}

	if (operation == Operation::Start)
	{
		sendFeatureMessage(FeatureMessage{m_registerFeature.uid(), Command::RequestName}, controlInterfaces);
		return true;
	}

	return false;
}



bool StudentRegisterFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
												const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_saveAttendanceFeature)
	{
		saveAttendance(master, computerControlInterfaces);
		return true;
	}

	return controlFeature(feature.uid(), Operation::Start, {}, computerControlInterfaces);
}



bool StudentRegisterFeaturePlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
														const FeatureMessage& message)
{
	if (message.featureUid() == m_registerFeature.uid() &&
		message.command<Command>() == Command::NameChanged && computerControlInterface)
	{
		computerControlInterface->setProperty(StudentName::propertyId(),
											  StudentName::sanitize(message.argument(Argument::Name).toString()));
		return true;
	}

	return false;
}



bool StudentRegisterFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
														const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_registerFeature.uid())
	{
		return false;
	}

	auto& workerManager = server.featureWorkerManager();

	switch (message.command<Command>())
	{
	case Command::RequestName:
		// do not bother students who are signed in already
		if (m_name.isEmpty())
		{
			workerManager.sendMessageToUnmanagedSessionWorker(message);
		}
		return true;

	case Command::SignOut:
		workerManager.discardPendingSessionWorkerMessages(m_registerFeature.uid());
		workerManager.stopWorker(m_registerFeature.uid());
		setName({});
		return true;

	default:
		break;
	}

	return false;
}



bool StudentRegisterFeaturePlugin::handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message)
{
	if (message.featureUid() != m_registerFeature.uid() || message.command<Command>() != Command::SubmitName)
	{
		return false;
	}

	server.featureWorkerManager().stopWorker(m_registerFeature.uid());

	setName(StudentName::sanitize(message.argument(Argument::Name).toString()));

	return true;
}



// also tells the name to masters which connect later
void StudentRegisterFeaturePlugin::sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext)
{
	if (messageContext.ioDevice() == nullptr ||
		messageContext.ioDevice()->property(versionProperty()).toInt() == m_nameVersion)
	{
		return;
	}

	server.sendFeatureMessageReply(messageContext,
								   FeatureMessage{m_registerFeature.uid(), Command::NameChanged}.addArgument(Argument::Name, m_name));
	messageContext.ioDevice()->setProperty(versionProperty(), m_nameVersion);
}



bool StudentRegisterFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	if (message.featureUid() != m_registerFeature.uid())
	{
		return false;
	}

	if (message.command<Command>() == Command::RequestName && m_dialog == nullptr)
	{
		qApp->setQuitOnLastWindowClosed(false);

		m_dialog = new RegisterDialog;
		m_dialog->setAttribute(Qt::WA_DeleteOnClose);
		connect(m_dialog, &QDialog::accepted, this, [this, &worker]() {
			worker.sendFeatureMessageReply(FeatureMessage{m_registerFeature.uid(), Command::SubmitName}
											   .addArgument(Argument::Name, m_dialog->name()));
		});
		m_dialog->show();
		VeyonCore::platform().coreFunctions().raiseWindow(m_dialog, true);
	}

	return true;
}



void StudentRegisterFeaturePlugin::saveAttendance(VeyonMasterInterface& master,
												  const ComputerControlInterfaceList& computerControlInterfaces)
{
	auto contents = QStringLiteral("%1,%2\r\n").arg(csvField(tr("Student")), csvField(tr("Computer")));
	auto count = 0;
	for (const auto& controlInterface : computerControlInterfaces)
	{
		const auto name = StudentName::get(controlInterface);
		if (name.isEmpty() == false)
		{
			contents += QStringLiteral("%1,%2\r\n").arg(csvField(name), csvField(controlInterface->computer().displayName()));
			++count;
		}
	}

	if (count == 0)
	{
		QMessageBox::information(master.mainWindow(), tr("Attendance list"), tr("No students are signed in."));
		return;
	}

	const auto fileName = QFileDialog::getSaveFileName(
		master.mainWindow(), tr("Save attendance list"),
		tr("Attendance %1.csv").arg(QDate::currentDate().toString(Qt::ISODate)), tr("Excel/CSV files (*.csv)"));
	if (fileName.isEmpty())
	{
		return;
	}

	QFile file(fileName);
	// Excel needs the byte order mark to show accents correctly
	if (file.open(QFile::WriteOnly | QFile::Truncate) == false ||
		file.write(QByteArrayLiteral("\xEF\xBB\xBF") + contents.toUtf8()) < 0)
	{
		QMessageBox::critical(master.mainWindow(), tr("Attendance list"), tr("Could not save the file."));
	}
}



void StudentRegisterFeaturePlugin::setName(const QString& name)
{
	if (name == m_name)
	{
		return;
	}

	m_name = name;
	++m_nameVersion;

	StateStore store;
	if (m_name.isEmpty())
	{
		store.remove(nameKey());
		store.remove(sinceKey());
	}
	else
	{
		store.setValue(nameKey(), m_name);
		store.setValue(sinceKey(), QDateTime::currentSecsSinceEpoch());
	}
}
