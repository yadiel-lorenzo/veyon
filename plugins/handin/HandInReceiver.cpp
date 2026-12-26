// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>

#include "Configuration/Object.h"
#include "Filesystem.h"
#include "HandInFeaturePlugin.h"
#include "HandInReceiver.h"
#include "StudentName.h"
#include "Toast.h"
#include "VeyonMasterInterface.h"

using Argument = HandInFeaturePlugin::Argument;
using Command = HandInFeaturePlugin::Command;

namespace {

QString configurationGroup()
{
	return QStringLiteral("HandIn");
}

}


HandInReceiver::HandInReceiver(VeyonMasterInterface& master, QObject* parent) :
	QObject(parent),
	m_master(master)
{
	connect(&m_cleanupTimer, &QTimer::timeout, this, &HandInReceiver::removeStaleTransfers);
	m_cleanupTimer.start(StaleTransferTimeout * 1000 / 4);
}



QString HandInReceiver::folder() const
{
	const auto defaultFolder = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(tr("Received files"));
	const auto folder = m_master.userConfigurationObject()->value(QStringLiteral("Folder"), configurationGroup(), defaultFolder).toString();
	return folder.isEmpty() ? defaultFolder : folder;
}



void HandInReceiver::setFolder(const QString& folder)
{
	m_master.userConfigurationObject()->setValue(QStringLiteral("Folder"), folder, configurationGroup());
	m_master.userConfigurationObject()->flushStore();
}



void HandInReceiver::start(const QString& folder, const ComputerControlInterfaceList& computers)
{
	setFolder(folder);

	m_active = true;
	m_files.clear();
	m_computers.clear();
	for (const auto& computer : computers)
	{
		m_computers.insert(computer->computer().networkObjectUid());
		sendState(computer);
	}

	Q_EMIT activeChanged();
}



void HandInReceiver::stop()
{
	m_active = false;
	for (const auto& computer : m_master.allComputerControlInterfaces())
	{
		if (m_computers.contains(computer->computer().networkObjectUid()))
		{
			sendState(computer);
		}
	}

	Q_EMIT activeChanged();
}



void HandInReceiver::sendState(const ComputerControlInterface::Pointer& computer) const
{
	computer->sendFeatureMessage(FeatureMessage{HandInFeaturePlugin::handInFeatureUid(), Command::Join}
									 .addArgument(Argument::Enabled, m_active && m_computers.contains(computer->computer().networkObjectUid())));
}



void HandInReceiver::handleMessage(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message)
{
	const auto id = message.argument(Argument::TransferId).toUuid();

	if (message.command<Command>() == Command::StartFile)
	{
		startFile(computer, message);
		return;
	}

	// a computer can continue its own transfers only
	const auto it = m_transfers.constFind(id);
	if (it == m_transfers.constEnd() || it->computer != computer)
	{
		return;
	}

	switch (message.command<Command>())
	{
	case Command::SendData:
		append(message);
		break;
	case Command::FinishFile:
		finish(message);
		break;
	case Command::CancelFile:
		abort(id, {});
		break;
	default:
		break;
	}
}



void HandInReceiver::startFile(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message)
{
	const auto id = message.argument(Argument::TransferId).toUuid();

	if (m_active == false || m_computers.contains(computer->computer().networkObjectUid()) == false)
	{
		if (message.argument(Argument::Shared).toBool())
		{
			askTeacher(computer, message);
			return;
		}
		reply(computer, int(Command::Reject), id, tr("Your teacher is not accepting files at the moment."));
		return;
	}

	startTransfer(computer, message, folder());
}



void HandInReceiver::askTeacher(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message)
{
	const auto computerId = computer->computer().networkObjectUid();
	const auto id = message.argument(Argument::TransferId).toUuid();

	const auto decision = m_decisions.constFind(computerId);
	if (decision != m_decisions.constEnd() && decision->time.secsTo(QDateTime::currentDateTime()) < DecisionTimeout)
	{
		answer(computer, message, decision->folder);
		return;
	}

	// one question per computer is enough
	if (m_pendingQuestions.contains(computerId))
	{
		reply(computer, int(Command::Reject), id, tr("This file cannot be sent."));
		return;
	}
	m_pendingQuestions.insert(computerId);
	reply(computer, int(Command::Wait), id);

	const auto name = fileName(message.argument(Argument::FileName).toString()).left(150);
	auto question = new QMessageBox(QMessageBox::Question, tr("Shared file"), tr("%1 wants to send you a file:").arg(studentName(computer)), QMessageBox::NoButton,
									m_master.mainWindow());
	question->setTextFormat(Qt::PlainText);
	question->setInformativeText(QStringLiteral("%1 (%2)").arg(name, QLocale().formattedDataSize(message.argument(Argument::Size).toLongLong())));
	question->setAttribute(Qt::WA_DeleteOnClose);
	const auto saveButton = question->addButton(tr("Choose where to save..."), QMessageBox::AcceptRole);
	const auto declineButton = question->addButton(tr("Decline"), QMessageBox::RejectRole);
	question->setEscapeButton(static_cast<QAbstractButton*>(declineButton));
	question->setDefaultButton(saveButton);

	connect(question, &QMessageBox::finished, this, [this, question, saveButton, computer, message, computerId]() {
		QString directory;
		if (question->clickedButton() == static_cast<QAbstractButton*>(saveButton))
		{
			directory = QFileDialog::getExistingDirectory(m_master.mainWindow(), tr("Where do you want to save the file?"), folder());
			if (directory.isEmpty() == false)
			{
				setFolder(directory);
			}
		}
		m_pendingQuestions.remove(computerId);
		answer(computer, message, directory);
	});

	question->setWindowModality(Qt::NonModal);
	question->show();
	question->raise();
	QApplication::alert(question);
}



void HandInReceiver::answer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message, const QString& directory)
{
	m_decisions[computer->computer().networkObjectUid()] = {directory, QDateTime::currentDateTime()};

	if (directory.isEmpty())
	{
		reply(computer, int(Command::Reject), message.argument(Argument::TransferId).toUuid(), tr("Your teacher did not accept the file."));
	}
	else
	{
		startTransfer(computer, message, directory);
	}
}



void HandInReceiver::startTransfer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message, const QString& directory)
{
	const auto id = message.argument(Argument::TransferId).toUuid();
	const auto size = message.argument(Argument::Size).toLongLong();

	const auto runningTransfers = std::count_if(m_transfers.begin(), m_transfers.end(), [&computer](const Transfer& transfer) {
		return transfer.computer == computer;
	});

	if (id.isNull() || m_transfers.contains(id) || size < 0 || size > HandInFeaturePlugin::MaximumFileSize || runningTransfers >= MaximumTransfersPerComputer)
	{
		reply(computer, int(Command::Reject), id, tr("This file cannot be sent."));
		return;
	}

	Transfer transfer;
	transfer.computer = computer;
	transfer.student = studentName(computer);
	// e.g. "Maria Rivera - essay.docx"
	transfer.fileName = safeName(QStringLiteral("%1 - %2").arg(transfer.student, fileName(message.argument(Argument::FileName).toString())));
	transfer.size = size;
	transfer.lastActivity = QDateTime::currentDateTime();

	if (QDir().mkpath(directory))
	{
		transfer.file = QSharedPointer<QFile>::create(QDir(directory).filePath(QStringLiteral("%1.part").arg(id.toString(QUuid::WithoutBraces))));
	}
	if (transfer.file.isNull() || transfer.file->open(QFile::WriteOnly | QFile::Truncate) == false)
	{
		vWarning() << "could not write to" << directory;
		reply(computer, int(Command::Reject), id, tr("Your teacher's computer could not save the file."));
		return;
	}

	m_transfers[id] = transfer;
	reply(computer, int(Command::Acknowledge), id);
}



void HandInReceiver::append(const FeatureMessage& message)
{
	const auto id = message.argument(Argument::TransferId).toUuid();
	const auto data = message.argument(Argument::Data).toByteArray();

	auto& transfer = m_transfers[id];
	transfer.lastActivity = QDateTime::currentDateTime();

	if (transfer.file->pos() + data.size() > transfer.size)
	{
		abort(id, tr("The file has been changed while it was being sent."));
	}
	else if (transfer.file->write(data) != data.size())
	{
		abort(id, tr("Your teacher's computer could not save the file."));
	}
	else
	{
		reply(transfer.computer, int(Command::Acknowledge), id);
	}
}



void HandInReceiver::finish(const FeatureMessage& message)
{
	const auto id = message.argument(Argument::TransferId).toUuid();
	const auto transfer = m_transfers[id];

	if (transfer.file->pos() != transfer.size || transfer.file->flush() == false)
	{
		abort(id, tr("The file is incomplete. Please send it again."));
		return;
	}
	transfer.file->close();

	const auto path = uniquePath(QFileInfo(transfer.file->fileName()).absolutePath(), transfer.fileName);
	if (transfer.file->rename(path) == false)
	{
		abort(id, tr("Your teacher's computer could not save the file."));
		return;
	}

	m_transfers.remove(id);
	reply(transfer.computer, int(Command::Stored), id);

	const auto decision = m_decisions.find(transfer.computer->computer().networkObjectUid());
	if (decision != m_decisions.end())
	{
		decision->time = QDateTime::currentDateTime();
	}

	const ReceivedFile file{transfer.computer->computer().networkObjectUid(), transfer.student, QFileInfo(path).fileName(), path, transfer.size, QDateTime::currentDateTime()};
	m_files.append(file);
	Q_EMIT fileReceived(file);
	notify(file);
}



void HandInReceiver::abort(const QUuid& id, const QString& reason)
{
	const auto transfer = m_transfers.take(id);
	transfer.file->close();
	transfer.file->remove();

	if (reason.isEmpty() == false)
	{
		reply(transfer.computer, int(Command::Reject), id, reason);
	}
}



// e.g. of computers which have been switched off
void HandInReceiver::removeStaleTransfers()
{
	const auto now = QDateTime::currentDateTime();
	const auto ids = m_transfers.keys();
	for (const auto& id : ids)
	{
		if (m_transfers[id].lastActivity.secsTo(now) > StaleTransferTimeout)
		{
			abort(id, tr("The connection was interrupted. Please send the file again."));
		}
	}
}



void HandInReceiver::notify(const ReceivedFile& file)
{
	auto toast = new Toast(m_master.mainWindow());
	toast->setTitle(tr("File received"));
	toast->setText(tr("%1 sent %2").arg(file.student, file.fileName).toHtmlEscaped());
	toast->applyPreset(Toast::Preset::Success);
	toast->setDuration(5000);
	toast->show();
}



QString HandInReceiver::studentName(const ComputerControlInterface::Pointer& computer)
{
	const auto student = StudentName::get(computer);
	return student.isEmpty() ? computer->computer().displayName() : student;
}



// removes everything but the name of the file
QString HandInReceiver::fileName(const QString& path)
{
	return path.section(QLatin1Char('/'), -1).section(QLatin1Char('\\'), -1);
}



// never trust names which come from other computers
QString HandInReceiver::safeName(const QString& name)
{
	static const QRegularExpression unsafeCharacters{QStringLiteral("[<>:\"/\\\\|?*\\x{0000}-\\x{001f}\\x{007f}-\\x{009f}\\p{Cf}]")};

	auto result = name;
	result.replace(unsafeCharacters, QStringLiteral("_"));
	if (result.size() > 180)
	{
		const auto suffix = QFileInfo(result).suffix().left(20);
		result = result.left(150) + (suffix.isEmpty() ? QString{} : QLatin1Char('.') + suffix);
	}
	while (result.endsWith(QLatin1Char('.')) || result.endsWith(QLatin1Char(' ')))
	{
		result.chop(1);
	}
	result = result.trimmed();

	return Filesystem::isSafePathComponent(result) ? result : QLatin1Char('_') + result;
}



// existing files are never replaced
QString HandInReceiver::uniquePath(const QString& directory, const QString& fileName)
{
	const QDir dir(directory);
	auto path = dir.filePath(fileName);

	const QFileInfo info(fileName);
	const auto suffix = info.suffix().isEmpty() ? QString{} : QLatin1Char('.') + info.suffix();
	for (int i = 2; QFileInfo::exists(path); ++i)
	{
		path = dir.filePath(QStringLiteral("%1 (%2)%3").arg(info.completeBaseName()).arg(i).arg(suffix));
	}
	return path;
}



void HandInReceiver::reply(const ComputerControlInterface::Pointer& computer, int command, const QUuid& id, const QString& text)
{
	FeatureMessage message{HandInFeaturePlugin::handInFeatureUid(), Command(command)};
	message.addArgument(Argument::TransferId, id);
	if (text.isEmpty() == false)
	{
		message.addArgument(Argument::Text, text);
	}
	computer->sendFeatureMessage(message);
}
