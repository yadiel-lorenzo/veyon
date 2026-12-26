// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDateTime>
#include <QFile>
#include <QHash>
#include <QSet>
#include <QSharedPointer>
#include <QTimer>
#include <QUuid>

#include "ComputerControlInterface.h"

class FeatureMessage;
class VeyonMasterInterface;

// Stores the files sent by students in the folder chosen by the teacher
class HandInReceiver : public QObject
{
	Q_OBJECT
public:
	struct ReceivedFile
	{
		QUuid computer;
		QString student;
		QString fileName;
		QString path;
		qint64 size;
		QDateTime time;
	};

	HandInReceiver(VeyonMasterInterface& master, QObject* parent);

	QString folder() const;
	void setFolder(const QString& folder);

	bool isActive() const
	{
		return m_active;
	}

	int computerCount() const
	{
		return int(m_computers.size());
	}

	void start(const QString& folder, const ComputerControlInterfaceList& computers);
	void stop();

	// tells a computer whether files are accepted
	void sendState(const ComputerControlInterface::Pointer& computer) const;

	const QList<ReceivedFile>& files() const
	{
		return m_files;
	}

	void handleMessage(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message);

Q_SIGNALS:
	void activeChanged();
	void fileReceived(const HandInReceiver::ReceivedFile& file);

private:
	struct Transfer
	{
		ComputerControlInterface::Pointer computer;
		QString student;
		QString fileName;
		qint64 size{0};
		QSharedPointer<QFile> file;
		QDateTime lastActivity;
	};

	// the answer also applies to the next files which are sent together
	struct Decision
	{
		QString folder;
		QDateTime time;
	};

	void startFile(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message);
	void startTransfer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message, const QString& directory);
	void askTeacher(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message);
	void answer(const ComputerControlInterface::Pointer& computer, const FeatureMessage& message, const QString& directory);
	void append(const FeatureMessage& message);
	void finish(const FeatureMessage& message);
	void abort(const QUuid& id, const QString& reason);
	void removeStaleTransfers();
	void notify(const ReceivedFile& file);

	static QString studentName(const ComputerControlInterface::Pointer& computer);
	static QString fileName(const QString& path);
	static QString safeName(const QString& name);
	static QString uniquePath(const QString& directory, const QString& fileName);
	static void reply(const ComputerControlInterface::Pointer& computer, int command, const QUuid& id, const QString& text = {});

	static constexpr int MaximumTransfersPerComputer = 2;
	static constexpr int StaleTransferTimeout = 60;
	static constexpr int DecisionTimeout = 10;

	VeyonMasterInterface& m_master;
	bool m_active{false};
	QSet<QUuid> m_computers;
	QHash<QUuid, Transfer> m_transfers;
	QHash<QUuid, Decision> m_decisions;
	QSet<QUuid> m_pendingQuestions;
	QList<ReceivedFile> m_files;
	QTimer m_cleanupTimer;
};
