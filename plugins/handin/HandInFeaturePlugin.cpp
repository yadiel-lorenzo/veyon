// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QTimer>
#include <QUrl>

#include "BuiltinFeatures.h"
#include "FeatureManager.h"
#include "FeatureWorkerManager.h"
#include "HandInFeaturePlugin.h"
#include "HandInReceiver.h"
#include "HandInStudentWindow.h"
#include "ReceivedFilesWindow.h"
#include "ShareServer.h"
#include "SystemTrayIcon.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "VeyonWorkerInterface.h"

// see StudentRegisterFeaturePlugin
static constexpr auto RequestNameCommand = FeatureMessage::Command(0);


HandInFeaturePlugin::HandInFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_handInFeature(QStringLiteral("HandIn"),
					Feature::Flag::Action | Feature::Flag::AllComponents,
					handInFeatureUid(), Feature::Uid(),
					tr("Hand in"), {},
					tr("Choose a folder and let students send you their files."),
					QStringLiteral(":/filetransfer/collect-files.png")),
	m_openFolderFeature(QStringLiteral("OpenHandInFolder"),
						Feature::Flag::Action | Feature::Flag::Master,
						Feature::Uid("c91e7a3d-60b4-4d28-8f5c-e3a2017d4b96"), Feature::Uid(),
						tr("Open hand-in folder"), {},
						tr("Open the folder with the files which students have handed in."),
						QStringLiteral(":/filetransfer/collect-files.png")),
	m_features({m_handInFeature, m_openFolderFeature})
{
}



HandInReceiver* HandInFeaturePlugin::receiver()
{
	if (m_receiver == nullptr)
	{
		const auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
		if (master)
		{
			m_receiver = new HandInReceiver(*master, this);
		}
	}
	return m_receiver;
}



bool HandInFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
									   const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() == m_openFolderFeature.uid() && receiver())
	{
		if (QDir(receiver()->folder()).exists() == false)
		{
			QMessageBox::information(master.mainWindow(), tr("Hand in"), tr("There is no folder yet. Click \"Hand in\" to choose one."));
		}
		else
		{
			QDesktopServices::openUrl(QUrl::fromLocalFile(receiver()->folder()));
		}
		return true;
	}

	if (feature.uid() != m_handInFeature.uid() || receiver() == nullptr)
	{
		return false;
	}

	if (receiver()->isActive() == false)
	{
		const auto folder = QFileDialog::getExistingDirectory(master.mainWindow(), tr("Choose the folder for the files of the students"), receiver()->folder());
		if (folder.isEmpty())
		{
			return true;
		}

		auto computers = computerControlInterfaces;
		computers.removeLocalHostInterfaces();
		receiver()->start(folder, computers);
	}

	if (m_receivedFilesWindow == nullptr)
	{
		m_receivedFilesWindow = new ReceivedFilesWindow(receiver(), master.mainWindow());
		m_receivedFilesWindow->setAttribute(Qt::WA_DeleteOnClose);
	}

	m_receivedFilesWindow->show();
	m_receivedFilesWindow->raise();
	m_receivedFilesWindow->activateWindow();

	return true;
}



bool HandInFeaturePlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
											   const FeatureMessage& message)
{
	if (message.featureUid() != m_handInFeature.uid())
	{
		return false;
	}

	// other programs than Veyon Master do not receive files
	if (computerControlInterface.isNull() || receiver() == nullptr)
	{
		return true;
	}

	if (message.command<Command>() == Command::Hello)
	{
		receiver()->sendState(computerControlInterface);
	}
	else
	{
		receiver()->handleMessage(computerControlInterface, message);
	}

	return true;
}



void HandInFeaturePlugin::sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext)
{
	if (messageContext.ioDevice() && messageContext.ioDevice()->property(helloProperty()).toBool() == false)
	{
		messageContext.ioDevice()->setProperty(helloProperty(), true);
		server.sendFeatureMessageReply(messageContext, FeatureMessage{m_handInFeature.uid(), Command::Hello});
	}
}



bool HandInFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
											   const FeatureMessage& message)
{
	if (message.featureUid() != m_handInFeature.uid())
	{
		return false;
	}

	switch (message.command<Command>())
	{
	case Command::Join:
		m_contexts.removeIf([&messageContext](const MessageContext& context) {
			return context.ioDevice() == nullptr || context.ioDevice() == messageContext.ioDevice();
		});
		messageContext.ioDevice()->setProperty(enabledProperty(), message.argument(Argument::Enabled).toBool());
		m_contexts.append(messageContext);
		// another teacher may be connected as well
		if (const auto enabled = std::any_of(m_contexts.constBegin(), m_contexts.constEnd(), [](const MessageContext& context) {
				return context.ioDevice() && context.ioDevice()->property(enabledProperty()).toBool();
			});
			m_enabled != enabled)
		{
			m_enabled = enabled;
			m_waitingForRegistration = false;

			auto& systemTrayIcon = VeyonCore::builtinFeatures().systemTrayIcon();
			systemTrayIcon.setHandInEnabled(m_enabled, server.featureWorkerManager());
			if (m_enabled && systemTrayIcon.isHidden())
			{
				showStudentWindow(server);
			}
		}
		return true;

	case Command::Acknowledge:
	case Command::Stored:
	case Command::Reject:
	case Command::Wait:
		if (server.featureWorkerManager().isWorkerRunning(m_handInFeature.uid()))
		{
			server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(message);
		}
		return true;

	default:
		break;
	}

	return false;
}



void HandInFeaturePlugin::showStudentWindow(VeyonServerInterface& server)
{
	if (isStudentRegistered())
	{
		server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(FeatureMessage{m_handInFeature.uid(), Command::ShowWindow}
																	   .addArgument(Argument::Files, m_sharedFiles));
		m_sharedFiles.clear();
		return;
	}

	// ask for the name with the student register first
	m_waitingForRegistration = true;
	VeyonCore::featureManager().handleFeatureMessage(server, MessageContext{}, FeatureMessage{registerFeatureUid(), RequestNameCommand});
}



bool HandInFeaturePlugin::isStudentRegistered()
{
#ifdef Q_OS_WIN
	const QSettings store(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Veyon Solutions\\VeyonStudentRegister"), QSettings::NativeFormat);
#else
	const QSettings store(QStringLiteral("/var/lib/veyon-student-register.conf"), QSettings::IniFormat);
#endif
	return store.value(QStringLiteral("Name")).toString().isEmpty() == false;
}



bool HandInFeaturePlugin::handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message)
{
	if (message.featureUid() == VeyonCore::builtinFeatures().systemTrayIcon().featureList().constFirst().uid() &&
		message.command<SystemTrayIcon::Notification>() == SystemTrayIcon::Notification::HandInRequested)
	{
		if (m_enabled)
		{
			showStudentWindow(server);
		}
		return true;
	}

	if (message.featureUid() == VeyonCore::builtinFeatures().systemTrayIcon().featureList().constFirst().uid() &&
		message.command<SystemTrayIcon::Notification>() == SystemTrayIcon::Notification::FilesShared)
	{
		m_sharedFiles = message.argument(Argument::Files).toStringList();
		showStudentWindow(server);
		return true;
	}

	// the student has signed in
	if (message.featureUid() == registerFeatureUid() && m_waitingForRegistration)
	{
		m_waitingForRegistration = false;
		// the name is stored by another plugin which may handle this message later
		QTimer::singleShot(0, this, [this, &server]() {
			if ((m_enabled || m_sharedFiles.isEmpty() == false) && isStudentRegistered())
			{
				showStudentWindow(server);
			}
		});
		return false;
	}

	if (message.featureUid() != m_handInFeature.uid())
	{
		return false;
	}

	// shared files are sent to any teacher
	const auto anyTeacher = message.argument(Argument::Shared).toBool() && m_enabled == false;
	if (message.command<Command>() == Command::StartFile)
	{
		m_shared = anyTeacher;
	}

	for (auto it = m_contexts.crbegin(); it != m_contexts.crend(); ++it)
	{
		// closed connections have ioDevice=nullptr
		if (it->ioDevice() && it->ioDevice()->isOpen() && (m_shared || it->ioDevice()->property(enabledProperty()).toBool()) &&
			server.sendFeatureMessageReply(*it, message))
		{
			return true;
		}
	}

	server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(
		FeatureMessage{m_handInFeature.uid(), Command::NoTeacher}
			.addArgument(Argument::TransferId, message.argument(Argument::TransferId)));

	return true;
}



bool HandInFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	// the program with the icon in the taskbar is always running
	const auto trayIconUid = VeyonCore::builtinFeatures().systemTrayIcon().featureList().constFirst().uid();
	if (message.featureUid() == trayIconUid && m_shareServer == nullptr)
	{
		m_shareServer = new ShareServer(ShareServer::Role::Student, this);
		connect(m_shareServer, &ShareServer::filesShared, this, [&worker, trayIconUid](const QStringList& files) {
			worker.sendFeatureMessageReply(FeatureMessage{trayIconUid, SystemTrayIcon::Notification::FilesShared}.addArgument(Argument::Files, files));
		});
		return false;
	}

	if (message.featureUid() != m_handInFeature.uid())
	{
		return false;
	}

	if (m_studentWindow == nullptr)
	{
		m_studentWindow = new HandInStudentWindow(worker);
	}

	m_studentWindow->handleMessage(message);

	return true;
}



CommandLinePluginInterface::RunResult HandInFeaturePlugin::handle_send(const QStringList& arguments)
{
	QStringList files;
	for (const auto& argument : arguments)
	{
		if (QFileInfo(argument).isFile() || QFileInfo(argument).isDir())
		{
			files.append(QFileInfo(argument).absoluteFilePath());
		}
	}

	if (files.isEmpty())
	{
		return NotEnoughArguments;
	}

	// Veyon Master is only running on the teacher's computer
	if (ShareServer::send(ShareServer::Role::Teacher, files) == false &&
		ShareServer::send(ShareServer::Role::Student, files) == false)
	{
		QMessageBox::information(nullptr, tr("Share with Veyon"),
								 tr("Veyon is not ready. If this is the teacher's computer, please open Veyon Master first."));
		return Failed;
	}

	return NoResult;
}
