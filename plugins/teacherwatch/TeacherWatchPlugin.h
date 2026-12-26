// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QElapsedTimer>
#include <QPointer>
#include <QTimer>

#include "FeatureProviderInterface.h"

// Makes sure that no computer stays restricted without a teacher. All restrictions are lifted when
// Veyon Master is closed or if it has not been connected for some time, e.g. because the computer of
// the teacher is switched off.
class TeacherWatchPlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.TeacherWatch")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	// same as in the web control plugin
	enum class Argument {
		Mode,
		Websites
	};
	Q_ENUM(Argument)

	enum class Command {
		Alive,
		Leave
	};

	explicit TeacherWatchPlugin(QObject* parent = nullptr);
	~TeacherWatchPlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("d3f85a1c-94e7-4b06-8c2d-71e9b60fa543")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("TeacherWatch");
	}

	QString description() const override
	{
		return tr("Lift restrictions when the teacher is not connected anymore");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Community");
	}

	QString copyright() const override
	{
		return QStringLiteral("Veyon Community");
	}

	const FeatureList& featureList() const override
	{
		return m_features;
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(featureUid)
		Q_UNUSED(operation)
		Q_UNUSED(arguments)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	void sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext) override;

private:
	struct Teacher
	{
		QPointer<QIODevice> device;
		QElapsedTimer lastMessage;
	};

	struct Restriction
	{
		Feature::Uid activeFeature;
		// message which lifts the restriction
		Feature::Uid feature;
		int command;
		bool isExam{false};
	};

	static QList<Restriction> restrictions();

	void initMaster();
	void sendToComputers(Command command);

	void initServer();
	void noteTeacher(QIODevice* device);
	void check();
	void liftRestrictions(bool includeExam);

	static constexpr const char* leftProperty()
	{
		return "teacherHasLeft";
	}

	static constexpr int AliveInterval = 20 * 1000;
	static constexpr int CheckInterval = 5 * 1000;
	// also covers short network problems and a restart of the teacher's computer
	static constexpr qint64 Timeout = 3 * 60 * 1000;
	// ending an exam closes it
	static constexpr qint64 ExamTimeout = 10 * 60 * 1000;
	static constexpr qint64 OtherTeacherTimeout = 60 * 1000;

	const Feature m_feature;
	const FeatureList m_features;

	// master
	QTimer m_aliveTimer;

	// server
	QTimer m_checkTimer;
	QList<Teacher> m_teachers;
	QElapsedTimer m_lastTeacherMessage;
	bool m_teacherHasLeft{false};
};
