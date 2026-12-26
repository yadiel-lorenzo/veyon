// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QTimer>
#include <QUuid>

#include "ComputerControlInterface.h"

class FeatureMessage;
class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class VeyonMasterInterface;

class ChatMasterWindow : public QDialog
{
	Q_OBJECT
public:
	ChatMasterWindow(VeyonMasterInterface& master, QWidget* parent);
	~ChatMasterWindow() override = default;

	void open(const ComputerControlInterfaceList& participants);
	void receive(const ComputerControlInterface::Pointer& sender, const FeatureMessage& message);

private:
	// the conversation with the whole class has a null UID
	using ConversationId = QUuid;

	ComputerControlInterfaceList controlInterfaces(const QList<QUuid>& computers) const;
	QList<QUuid> allComputers() const;
	QListWidgetItem* conversation(ConversationId id);
	ConversationId currentConversation() const;

	void send();
	void sendJoin();
	void setGroupChat(bool enabled);
	void endChat();
	void save();

	void append(ConversationId id, const QString& sender, const QString& text);
	void showConversation();
	void updateItem(QListWidgetItem* item);

	static QString displayName(const ComputerControlInterface& controlInterface);

	static constexpr int JoinInterval = 5000;

	VeyonMasterInterface& m_master;

	QList<QUuid> m_class;
	QHash<ConversationId, QString> m_names;
	QHash<ConversationId, QStringList> m_messages;
	QHash<ConversationId, int> m_unread;

	QListWidget* m_conversations;
	QLabel* m_title;
	QPlainTextEdit* m_history;
	QLineEdit* m_input;
	QCheckBox* m_groupChat;
	QTimer m_joinTimer;
};
