// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTime>
#include <QVBoxLayout>

#include "ChatMasterWindow.h"
#include "ClassChatFeaturePlugin.h"
#include "VeyonMasterInterface.h"

using Argument = ClassChatFeaturePlugin::Argument;
using Channel = ClassChatFeaturePlugin::Channel;
using Command = ClassChatFeaturePlugin::Command;


ChatMasterWindow::ChatMasterWindow(VeyonMasterInterface& master, QWidget* parent) :
	QDialog(parent, Qt::Window),
	m_master(master),
	m_conversations(new QListWidget(this)),
	m_title(new QLabel(this)),
	m_history(new QPlainTextEdit(this)),
	m_input(new QLineEdit(this)),
	m_groupChat(new QCheckBox(tr("Students can see each other's class messages"), this))
{
	setWindowTitle(tr("Class chat"));
	resize(820, 520);

	auto titleFont = m_title->font();
	titleFont.setPointSize(titleFont.pointSize() + 3);
	titleFont.setBold(true);
	m_title->setFont(titleFont);
	m_title->setTextFormat(Qt::PlainText);

	m_conversations->setFixedWidth(230);
	m_history->setReadOnly(true);
	m_input->setMaxLength(ClassChatFeaturePlugin::MaximumTextLength);
	m_input->setPlaceholderText(tr("Write a message and press Enter"));

	auto sendButton = new QPushButton(tr("Send"), this);
	auto saveButton = new QPushButton(tr("Save chat..."), this);
	auto endButton = new QPushButton(tr("End chat"), this);
	sendButton->setDefault(true);
	saveButton->setAutoDefault(false);
	endButton->setAutoDefault(false);

	auto inputLayout = new QHBoxLayout;
	inputLayout->addWidget(m_input, 1);
	inputLayout->addWidget(sendButton);

	auto optionsLayout = new QHBoxLayout;
	optionsLayout->addWidget(m_groupChat, 1);
	optionsLayout->addWidget(saveButton);
	optionsLayout->addWidget(endButton);

	auto chatLayout = new QVBoxLayout;
	chatLayout->addWidget(m_title);
	chatLayout->addWidget(m_history, 1);
	chatLayout->addLayout(inputLayout);
	chatLayout->addLayout(optionsLayout);

	auto mainLayout = new QHBoxLayout(this);
	mainLayout->addWidget(m_conversations);
	mainLayout->addLayout(chatLayout, 1);

	connect(m_conversations, &QListWidget::currentItemChanged, this, &ChatMasterWindow::showConversation);
	connect(sendButton, &QPushButton::clicked, this, &ChatMasterWindow::send);
	connect(saveButton, &QPushButton::clicked, this, &ChatMasterWindow::save);
	connect(endButton, &QPushButton::clicked, this, &ChatMasterWindow::endChat);
	connect(m_groupChat, &QCheckBox::toggled, this, &ChatMasterWindow::setGroupChat);

	// receive answers again after a connection has been interrupted
	connect(&m_joinTimer, &QTimer::timeout, this, &ChatMasterWindow::sendJoin);
	m_joinTimer.start(JoinInterval);

	conversation({});
}



void ChatMasterWindow::open(const ComputerControlInterfaceList& participants)
{
	if (participants.size() == 1)
	{
		const auto& computer = participants.constFirst();
		const auto id = computer->computer().networkObjectUid();
		m_names[id] = displayName(*computer);
		m_conversations->setCurrentItem(conversation(id));
	}
	else
	{
		m_class.clear();
		for (const auto& computer : participants)
		{
			const auto id = computer->computer().networkObjectUid();
			m_class.append(id);
			m_names[id] = displayName(*computer);
			conversation(id);
		}
		m_conversations->setCurrentItem(conversation({}));
	}

	updateItem(conversation({}));
	showConversation();
	sendJoin();

	showNormal();
	raise();
	activateWindow();
	m_input->setFocus();
}



void ChatMasterWindow::receive(const ComputerControlInterface::Pointer& sender, const FeatureMessage& message)
{
	const auto text = ClassChatFeaturePlugin::sanitize(message.argument(Argument::Text).toString());
	if (sender.isNull() || text.isEmpty())
	{
		return;
	}

	const auto id = sender->computer().networkObjectUid();
	const auto name = displayName(*sender);
	m_names[id] = name;
	updateItem(conversation(id));

	if (message.argument(Argument::Channel).toInt() == int(Channel::Class))
	{
		append({}, name, text);

		// only pass on messages which the student has written knowing that everyone can read them
		if (m_groupChat->isChecked() && message.argument(Argument::GroupChat).toBool() && m_class.contains(id))
		{
			auto classmates = m_class;
			classmates.removeAll(id);

			const auto classmateMessage = FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::ClassmateMessage}
											  .addArgument(Argument::Text, text)
											  .addArgument(Argument::Sender, name);
			for (const auto& controlInterface : controlInterfaces(classmates))
			{
				controlInterface->sendFeatureMessage(classmateMessage);
			}
		}
	}
	else
	{
		append(id, name, text);
	}

	if (isVisible() == false)
	{
		setAttribute(Qt::WA_ShowWithoutActivating);
		show();
		setAttribute(Qt::WA_ShowWithoutActivating, false);
	}
	QApplication::alert(this);
}



ComputerControlInterfaceList ChatMasterWindow::controlInterfaces(const QList<QUuid>& computers) const
{
	ComputerControlInterfaceList result;
	for (const auto& controlInterface : m_master.allComputerControlInterfaces())
	{
		if (computers.contains(controlInterface->computer().networkObjectUid()) &&
			controlInterface->state() == ComputerControlInterface::State::Connected)
		{
			result.append(controlInterface);
		}
	}
	return result;
}



QList<QUuid> ChatMasterWindow::allComputers() const
{
	return m_names.keys();
}



QListWidgetItem* ChatMasterWindow::conversation(ConversationId id)
{
	for (int i = 0; i < m_conversations->count(); ++i)
	{
		if (m_conversations->item(i)->data(Qt::UserRole).toUuid() == id)
		{
			return m_conversations->item(i);
		}
	}

	auto item = new QListWidgetItem;
	item->setData(Qt::UserRole, id);
	m_conversations->addItem(item);
	updateItem(item);
	return item;
}



ChatMasterWindow::ConversationId ChatMasterWindow::currentConversation() const
{
	const auto item = m_conversations->currentItem();
	return item ? item->data(Qt::UserRole).toUuid() : ConversationId{};
}



void ChatMasterWindow::send()
{
	const auto text = ClassChatFeaturePlugin::sanitize(m_input->text());
	if (text.isEmpty())
	{
		return;
	}

	const auto id = currentConversation();
	const auto receivers = controlInterfaces(id.isNull() ? m_class : QList<QUuid>{id});
	if (receivers.isEmpty())
	{
		QMessageBox::information(this, windowTitle(),
								 tr("The message was not sent because no computer is connected."));
		return;
	}

	const auto message = FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::TeacherMessage}
							 .addArgument(Argument::Text, text)
							 .addArgument(Argument::Channel, int(id.isNull() ? Channel::Class : Channel::Private))
							 .addArgument(Argument::GroupChat, m_groupChat->isChecked());
	for (const auto& receiver : receivers)
	{
		receiver->sendFeatureMessage(message);
	}

	append(id, tr("Me"), text);
	m_input->clear();
}



void ChatMasterWindow::sendJoin()
{
	for (const auto& controlInterface : controlInterfaces(allComputers()))
	{
		controlInterface->sendFeatureMessage(FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::Join});
	}
}



void ChatMasterWindow::setGroupChat(bool enabled)
{
	for (const auto& controlInterface : controlInterfaces(allComputers()))
	{
		controlInterface->sendFeatureMessage(FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::SetGroupChat}
												 .addArgument(Argument::GroupChat, enabled));
	}
}



void ChatMasterWindow::endChat()
{
	if (QMessageBox::question(this, windowTitle(),
							  tr("Close the chat window on all computers and clear the messages?")) != QMessageBox::Yes)
	{
		return;
	}

	for (const auto& controlInterface : controlInterfaces(allComputers()))
	{
		controlInterface->sendFeatureMessage(FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::EndChat});
	}

	m_messages.clear();
	m_unread.clear();
	for (int i = 0; i < m_conversations->count(); ++i)
	{
		updateItem(m_conversations->item(i));
	}
	showConversation();
	hide();
}



void ChatMasterWindow::save()
{
	const auto fileName = QFileDialog::getSaveFileName(this, tr("Save chat"), QStringLiteral("chat.txt"),
													   tr("Text files (*.txt)"));
	if (fileName.isEmpty())
	{
		return;
	}

	QFile file(fileName);
	if (file.open(QFile::WriteOnly | QFile::Truncate) == false ||
		file.write(m_history->toPlainText().toUtf8()) < 0)
	{
		QMessageBox::critical(this, windowTitle(), tr("Could not save the chat."));
	}
}



void ChatMasterWindow::append(ConversationId id, const QString& sender, const QString& text)
{
	m_messages[id].append(QStringLiteral("%1  %2: %3").arg(QTime::currentTime().toString(QStringLiteral("HH:mm")), sender, text));

	if (id == currentConversation())
	{
		m_history->appendPlainText(m_messages[id].constLast());
	}
	else
	{
		m_unread[id]++;
		updateItem(conversation(id));
	}
}



void ChatMasterWindow::showConversation()
{
	const auto id = currentConversation();
	m_unread.remove(id);

	const auto item = conversation(id);
	updateItem(item);
	m_title->setText(item->text());
	m_history->setPlainText(m_messages.value(id).join(QLatin1Char('\n')));
	m_history->moveCursor(QTextCursor::End);
	m_groupChat->setVisible(id.isNull());
}



void ChatMasterWindow::updateItem(QListWidgetItem* item)
{
	const auto id = item->data(Qt::UserRole).toUuid();
	const auto unread = m_unread.value(id);

	auto text = id.isNull() ? tr("Whole class (%1)").arg(m_class.size()) : m_names.value(id);
	if (unread > 0)
	{
		text += tr(" - %1 new").arg(unread);
	}
	item->setText(text);

	auto font = item->font();
	font.setBold(unread > 0);
	item->setFont(font);
}



QString ChatMasterWindow::displayName(const ComputerControlInterface& controlInterface)
{
	const auto user = controlInterface.userFullName().isEmpty() ? controlInterface.userLoginName() : controlInterface.userFullName();
	const auto computer = controlInterface.computer().displayName();

	return ClassChatFeaturePlugin::sanitize(user.isEmpty() ? computer : QStringLiteral("%1 (%2)").arg(computer, user));
}
