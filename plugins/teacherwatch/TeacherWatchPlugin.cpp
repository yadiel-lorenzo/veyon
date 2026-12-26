// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>
#include <QIODevice>

#include "FeatureManager.h"
#include "TeacherWatchPlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


TeacherWatchPlugin::TeacherWatchPlugin(QObject* parent) :
	QObject(parent),
	m_feature(QStringLiteral("TeacherWatch"),
			  Feature::Flag::Session | Feature::Flag::Service | Feature::Flag::Builtin,
			  Feature::Uid("5ac0f7e2-1b9d-4836-a4e5-c20d8f63b719"), Feature::Uid(),
			  tr("Lift restrictions without a teacher"), {}, {}),
	m_features({m_feature})
{
	if (VeyonCore::component() == VeyonCore::Component::Master)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, &TeacherWatchPlugin::initMaster);
	}
	else if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized, this, &TeacherWatchPlugin::initServer);
	}
}



QList<TeacherWatchPlugin::Restriction> TeacherWatchPlugin::restrictions()
{
	static const auto uid = [](const char* string) { return Feature::Uid(QLatin1String(string)); };

	return {
		// Internet, camera, printing and sound
		{uid("1c2c8857-7973-416f-b874-7eff785a0b8e"), uid("3c44749d-abb3-4f46-b5c7-314ab847d7fa"), 1},
		{uid("0ba75a7e-d82f-418e-adeb-9d9ba86411a7"), uid("b25bef40-e9f5-4fda-b6cb-7a226bee4a67"), 1},
		{uid("53979ceb-72af-4b29-8b3b-b977b12cebf0"), uid("0afa0b1b-40dd-4d1f-a3dd-5716effcb7aa"), 1},
		{uid("e15a9d36-7c42-4b80-a6fd-2038c5e7b94f"), uid("7be4c1f8-03da-4e67-95b2-d8a60f4e2c71"), 1},
		// websites
		{uid("6e1b8f3a-4c72-4d95-a8e6-9f0d2b5c7a13"), uid("2a9d4c7f-8e15-4b63-b7f0-5c3e1a6d9b84"), 0},
		{uid("b3f5a7c9-1d28-4e60-8b4f-7a2c6e9d0f51"), uid("2a9d4c7f-8e15-4b63-b7f0-5c3e1a6d9b84"), 0},
		// locked screens and input devices
		{uid("ccb535a2-1d24-4cc1-a709-8b47d2b2ac79"), uid("ccb535a2-1d24-4cc1-a709-8b47d2b2ac79"), 1},
		{uid("e4a77879-e544-4fec-bc18-e534f33b934c"), uid("e4a77879-e544-4fec-bc18-e534f33b934c"), 1},
		// screen of the teacher
		{uid("7b6231bd-eb89-45d3-af32-f70663b2f878"), uid("7b6231bd-eb89-45d3-af32-f70663b2f878"), 3},
		{uid("ae45c3db-dc2e-4204-ae8b-374cdab8c62c"), uid("ae45c3db-dc2e-4204-ae8b-374cdab8c62c"), 3},
		{uid("7ee33445-4ccb-4bde-86b8-f1ef70f86de0"), uid("7ee33445-4ccb-4bde-86b8-f1ef70f86de0"), 1, true},
	};
}



void TeacherWatchPlugin::initMaster()
{
	connect(&m_aliveTimer, &QTimer::timeout, this, [this]() { sendToComputers(Command::Alive); });
	m_aliveTimer.start(AliveInterval);

	// Veyon Master waits until all messages have been sent
	connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
		m_aliveTimer.stop();
		sendToComputers(Command::Leave);
	});
}



void TeacherWatchPlugin::initServer()
{
	// the server is also restarted if a user logs on or off
	m_lastTeacherMessage.start();

	connect(&m_checkTimer, &QTimer::timeout, this, &TeacherWatchPlugin::check);
	m_checkTimer.start(CheckInterval);
}



void TeacherWatchPlugin::sendToComputers(Command command)
{
	const auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (master)
	{
		for (const auto& computer : master->allComputerControlInterfaces())
		{
			if (computer->state() == ComputerControlInterface::State::Connected)
			{
				computer->sendFeatureMessage(FeatureMessage{m_feature.uid(), command});
			}
		}
	}
}



bool TeacherWatchPlugin::handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
											  const FeatureMessage& message)
{
	Q_UNUSED(server)

	if (message.featureUid() == m_feature.uid() && message.command<Command>() == Command::Leave)
	{
		m_teachers.removeIf([&messageContext](const Teacher& teacher) { return teacher.device == messageContext.ioDevice(); });
		if (messageContext.ioDevice())
		{
			messageContext.ioDevice()->setProperty(leftProperty(), true);
		}
		m_teacherHasLeft = true;
		return true;
	}

	// all other messages show that a teacher is connected as well
	noteTeacher(messageContext.ioDevice());

	return message.featureUid() == m_feature.uid();
}



void TeacherWatchPlugin::sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext)
{
	Q_UNUSED(server)

	noteTeacher(messageContext.ioDevice());
}



void TeacherWatchPlugin::noteTeacher(QIODevice* device)
{
	// messages of this class do not have a device
	if (device == nullptr || device->property(leftProperty()).toBool())
	{
		return;
	}

	m_lastTeacherMessage.start();

	for (auto& teacher : m_teachers)
	{
		if (teacher.device == device)
		{
			teacher.lastMessage.start();
			return;
		}
	}

	Teacher teacher;
	teacher.device = device;
	teacher.lastMessage.start();
	m_teachers.append(teacher);
}



void TeacherWatchPlugin::check()
{
	m_teachers.removeIf([](const Teacher& teacher) { return teacher.device.isNull() || teacher.device->isOpen() == false; });

	if (m_teacherHasLeft)
	{
		m_teacherHasLeft = false;

		// another teacher may still be there
		for (const auto& teacher : std::as_const(m_teachers))
		{
			if (teacher.lastMessage.elapsed() < OtherTeacherTimeout)
			{
				return;
			}
		}
		liftRestrictions(true);
	}
	else if (m_lastTeacherMessage.elapsed() > Timeout)
	{
		liftRestrictions(m_lastTeacherMessage.elapsed() > ExamTimeout);
	}
}



void TeacherWatchPlugin::liftRestrictions(bool includeExam)
{
	const auto server = VeyonCore::instance()->findChild<VeyonServerInterface*>();
	if (server == nullptr)
	{
		return;
	}

	const auto activeFeatures = VeyonCore::featureManager().activeFeatures(*server);
	for (const auto& restriction : restrictions())
	{
		if (activeFeatures.contains(restriction.activeFeature) && (restriction.isExam == false || includeExam))
		{
			vInfo() << "no teacher connected, lifting restriction" << restriction.activeFeature;

			FeatureMessage message{restriction.feature, FeatureMessage::Command(restriction.command)};
			// used by the web control plugin only
			message.addArgument(Argument::Mode, 0);
			VeyonCore::featureManager().handleFeatureMessage(*server, MessageContext{}, message);
		}
	}
}
