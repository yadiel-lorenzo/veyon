// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>
#include <QMessageBox>

#include "ExamFeaturePlugin.h"
#include "ExamSession.h"
#include "FeatureWorkerManager.h"
#include "StartExamDialog.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


ExamFeaturePlugin::ExamFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_examFeature(QStringLiteral("ExamMode"),
				  Feature::Flag::Action | Feature::Flag::AllComponents,
				  Feature::Uid("7ee33445-4ccb-4bde-86b8-f1ef70f86de0"), Feature::Uid(),
				  tr("Exam"), {},
				  tr("Open an exam in a secure browser."),
				  QStringLiteral(":/core/document-edit.png")),
	m_startExamFeature(QStringLiteral("StartExam"),
					   Feature::Flag::Action | Feature::Flag::AllComponents,
					   Feature::Uid("734f546b-1384-4c1b-87ed-c65fcffbdac7"), m_examFeature.uid(),
					   tr("Start exam..."), {}, {}),
	m_endExamFeature(QStringLiteral("EndExam"),
					 Feature::Flag::Action | Feature::Flag::AllComponents,
					 Feature::Uid("10150a02-89e6-4316-afac-b2eb1a091dea"), m_examFeature.uid(),
					 tr("End exam"), {}, {}),
	m_features({m_examFeature, m_startExamFeature, m_endExamFeature})
{
}



bool ExamFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
									   const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (hasFeature(featureUid) == false)
	{
		return false;
	}

	auto controlInterfaces = computerControlInterfaces;
	controlInterfaces.removeLocalHostInterfaces();

	if (operation == Operation::Stop || (operation == Operation::Start && featureUid == m_endExamFeature.uid()))
	{
		sendFeatureMessage(FeatureMessage{m_examFeature.uid(), Command::EndExam}, controlInterfaces);
		return true;
	}

	if (operation == Operation::Start)
	{
		const auto url = ExamSession::parseUrl(arguments.value(argToString(Argument::Url)).toString());
		if (url.isValid() == false)
		{
			return false;
		}

		sendFeatureMessage(FeatureMessage{m_examFeature.uid(), Command::StartExam}
							   .addArgument(Argument::Url, url.toString())
							   .addArgument(Argument::Browser, arguments.value(argToString(Argument::Browser)).toInt()),
						   controlInterfaces);
		return true;
	}

	return false;
}



bool ExamFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
									 const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_startExamFeature || feature == m_examFeature)
	{
		StartExamDialog dialog(master.mainWindow());
		if (dialog.exec() == QDialog::Accepted)
		{
			controlFeature(m_startExamFeature.uid(), Operation::Start,
						   {{argToString(Argument::Url), dialog.url().toString()},
							{argToString(Argument::Browser), dialog.browser()}},
						   computerControlInterfaces);
		}
		return true;
	}

	if (feature == m_endExamFeature)
	{
		if (QMessageBox::question(master.mainWindow(), tr("End exam"),
								  tr("Close the exam on the computers? Answers which have not been submitted may be lost.")) == QMessageBox::Yes)
		{
			controlFeature(m_endExamFeature.uid(), Operation::Start, {}, computerControlInterfaces);
		}
		return true;
	}

	return false;
}



bool ExamFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
											 const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (message.featureUid() != m_examFeature.uid())
	{
		return false;
	}

	if (message.command<Command>() == Command::StartExam ||
		server.featureWorkerManager().isWorkerRunning(m_examFeature.uid()))
	{
		server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(message);
	}
	else
	{
		// nobody has logged on yet, so the exam has not been opened
		server.featureWorkerManager().discardPendingSessionWorkerMessages(m_examFeature.uid());
	}

	return true;
}



bool ExamFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	Q_UNUSED(worker)

	if (message.featureUid() != m_examFeature.uid())
	{
		return false;
	}

	if (m_session)
	{
		m_session->end();
		delete m_session;
	}

	if (message.command<Command>() == Command::StartExam)
	{
		m_session = new ExamSession(this);
		m_session->start(ExamSession::parseUrl(message.argument(Argument::Url).toString()),
						 ExamSession::Browser(message.argument(Argument::Browser).toInt()));
	}
	else
	{
		QCoreApplication::quit();
	}

	return true;
}
