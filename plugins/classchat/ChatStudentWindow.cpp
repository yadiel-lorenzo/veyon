// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QCloseEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

#include "ChatStudentWindow.h"
#include "ClassChatFeaturePlugin.h"
#include "PlatformCoreFunctions.h"
#include "VeyonWorkerInterface.h"

using Argument = ClassChatFeaturePlugin::Argument;
using Channel = ClassChatFeaturePlugin::Channel;
using Command = ClassChatFeaturePlugin::Command;


ChatStudentWindow::ChatStudentWindow(VeyonWorkerInterface& worker) :
	m_worker(worker),
	m_tabs(new QTabWidget(this)),
	m_privateHistory(new QPlainTextEdit(this)),
	m_classHistory(new QPlainTextEdit(this)),
	m_hint(new QLabel(this)),
	m_input(new QLineEdit(this)),
	m_sendButton(new QPushButton(tr("Send"), this))
{
	qApp->setQuitOnLastWindowClosed(false);

	setWindowTitle(tr("Chat with your teacher"));
	resize(460, 420);

	m_privateHistory->setReadOnly(true);
	m_classHistory->setReadOnly(true);
	m_input->setMaxLength(ClassChatFeaturePlugin::MaximumTextLength);
	m_input->setPlaceholderText(tr("Write a message and press Enter"));

	m_tabs->addTab(m_classHistory, tr("Class"));
	m_tabs->addTab(m_privateHistory, tr("Teacher (private)"));

	auto inputLayout = new QHBoxLayout;
	inputLayout->addWidget(m_input, 1);
	inputLayout->addWidget(m_sendButton);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(m_tabs, 1);
	layout->addWidget(m_hint);
	layout->addLayout(inputLayout);

	connect(m_tabs, &QTabWidget::currentChanged, this, &ChatStudentWindow::updateHint);
	connect(m_sendButton, &QPushButton::clicked, this, &ChatStudentWindow::send);
	connect(m_input, &QLineEdit::returnPressed, this, &ChatStudentWindow::send);

	updateHint();
}



void ChatStudentWindow::receive(const FeatureMessage& message)
{
	if (message.hasArgument(Argument::GroupChat))
	{
		m_groupChat = message.argument(Argument::GroupChat).toBool();
		updateHint();
	}

	const auto text = ClassChatFeaturePlugin::sanitize(message.argument(Argument::Text).toString());
	if (text.isEmpty())
	{
		return;
	}

	if (message.command<Command>() == Command::TeacherMessage)
	{
		const auto history = message.argument(Argument::Channel).toInt() == int(Channel::Class) ? m_classHistory : m_privateHistory;
		append(history, tr("Teacher"), text);

		// do not redirect a message which is being written to other readers
		if (m_input->text().isEmpty())
		{
			m_tabs->setCurrentWidget(history);
		}

		showNormal();
		VeyonCore::platform().coreFunctions().raiseWindow(this, false);
	}
	else if (message.command<Command>() == Command::ClassmateMessage)
	{
		append(m_classHistory, ClassChatFeaturePlugin::sanitize(message.argument(Argument::Sender).toString()), text);
	}

	QApplication::alert(this);
}



void ChatStudentWindow::closeEvent(QCloseEvent* event)
{
	// keep the chat available until the teacher ends it
	event->ignore();
	showMinimized();
}



void ChatStudentWindow::send()
{
	const auto text = ClassChatFeaturePlugin::sanitize(m_input->text());
	if (text.isEmpty() || m_sendButton->isEnabled() == false)
	{
		return;
	}

	const auto isClass = m_tabs->currentWidget() == m_classHistory;

	if (m_worker.sendFeatureMessageReply(FeatureMessage{ClassChatFeaturePlugin::chatFeatureUid(), Command::StudentMessage}
											 .addArgument(Argument::Text, text)
											 .addArgument(Argument::Channel, int(isClass ? Channel::Class : Channel::Private))
											 .addArgument(Argument::GroupChat, m_groupChat)))
	{
		append(isClass ? m_classHistory : m_privateHistory, tr("Me"), text);
		m_input->clear();

		// prevent flooding
		m_sendButton->setEnabled(false);
		QTimer::singleShot(SendInterval, m_sendButton, [this]() { m_sendButton->setEnabled(true); });
	}
}



void ChatStudentWindow::append(QPlainTextEdit* history, const QString& sender, const QString& text)
{
	history->appendPlainText(QStringLiteral("%1  %2: %3").arg(QTime::currentTime().toString(QStringLiteral("HH:mm")), sender, text));
}



void ChatStudentWindow::updateHint()
{
	const auto everyone = m_tabs->currentWidget() == m_classHistory && m_groupChat;
	m_hint->setText(everyone ? tr("Everyone in the class can read your messages here.") : tr("Only your teacher can read your messages here."));
}
