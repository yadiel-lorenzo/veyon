// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "FeatureProviderInterface.h"

class ExamSession;

// Opens an exam in a secure browser on the computers of the students
class ExamFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.Exam")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Url,
		Browser
	};
	Q_ENUM(Argument)

	explicit ExamFeaturePlugin(QObject* parent = nullptr);
	~ExamFeaturePlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("38acaa02-1b13-42ef-9043-2d1e49d76e1f")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("Exam");
	}

	QString description() const override
	{
		return tr("Open an exam in a secure browser");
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
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	// changing modes in Veyon Master must not end an exam
	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message) override;

private:
	enum class Command {
		StartExam,
		EndExam
	};

	const Feature m_examFeature;
	const Feature m_startExamFeature;
	const Feature m_endExamFeature;
	const FeatureList m_features;

	QPointer<ExamSession> m_session;
};
