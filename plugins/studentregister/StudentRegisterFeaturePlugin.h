// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPointer>

#include "FeatureProviderInterface.h"

class RegisterDialog;

// Students enter their names, which are then shown in Veyon Master instead of the computer names
class StudentRegisterFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.StudentRegister")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class Argument {
		Name
	};
	Q_ENUM(Argument)

	explicit StudentRegisterFeaturePlugin(QObject* parent = nullptr);
	~StudentRegisterFeaturePlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("4f1c2f6e-0c39-4f0b-8f5c-3d1f4b7a9e21")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("StudentRegister");
	}

	QString description() const override
	{
		return tr("Show the names of the students instead of the computer names");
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

	// do not write names of students to log files
	QStringList sensitiveArguments(Feature::Uid featureUid) const override
	{
		return featureUid == m_registerFeature.uid() ? sensitiveArgumentKeys({Argument::Name}) : QStringList{};
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	// changing modes in Veyon Master must not sign out anybody
	bool stopFeature(VeyonMasterInterface& master, const Feature& feature,
					 const ComputerControlInterfaceList& computerControlInterfaces) override
	{
		Q_UNUSED(master)
		Q_UNUSED(feature)
		Q_UNUSED(computerControlInterfaces)

		return false;
	}

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
							  const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server, const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool handleFeatureMessageFromWorker(VeyonServerInterface& server, const FeatureMessage& message) override;

	void sendAsyncFeatureMessages(VeyonServerInterface& server, const MessageContext& messageContext) override;

	bool handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message) override;

private:
	enum class Command {
		RequestName,
		SubmitName,
		SignOut,
		NameChanged
	};

	void saveAttendance(VeyonMasterInterface& master, const ComputerControlInterfaceList& computerControlInterfaces);

	void setName(const QString& name);

	static constexpr const char* versionProperty()
	{
		return "studentRegisterVersion";
	}

	static constexpr qint64 MaximumAgeAfterRestart = 2 * 60 * 60;

	const Feature m_registerFeature;
	const Feature m_requestNamesFeature;
	const Feature m_signOutFeature;
	const Feature m_saveAttendanceFeature;
	const FeatureList m_features;

	// server
	QString m_name;
	int m_nameVersion{0};

	// worker
	QPointer<RegisterDialog> m_dialog;
};
