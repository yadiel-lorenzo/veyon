// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCloseEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "RegisterDialog.h"
#include "StudentName.h"

static constexpr int MinimumNameLength = 2;


RegisterDialog::RegisterDialog() :
	QDialog(nullptr, Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowStaysOnTopHint),
	m_name(new QLineEdit(this))
{
	setWindowTitle(tr("Student register"));
	resize(420, 0);

	auto title = new QLabel(tr("Welcome! Please write your full name."), this);
	auto font = title->font();
	font.setPointSize(font.pointSize() + 3);
	font.setBold(true);
	title->setFont(font);
	title->setWordWrap(true);

	m_name->setMaxLength(StudentName::MaximumLength);
	m_name->setPlaceholderText(tr("First name and last name"));

	auto button = new QPushButton(tr("Sign in"), this);
	button->setDefault(true);
	button->setEnabled(false);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(24, 24, 24, 24);
	layout->setSpacing(14);
	layout->addWidget(title);
	layout->addWidget(m_name);
	layout->addWidget(button, 0, Qt::AlignRight);

	connect(m_name, &QLineEdit::textChanged, this, [this, button]() {
		button->setEnabled(name().size() >= MinimumNameLength);
	});
	connect(button, &QPushButton::clicked, this, &RegisterDialog::accept);
}



QString RegisterDialog::name() const
{
	return StudentName::sanitize(m_name->text());
}



void RegisterDialog::closeEvent(QCloseEvent* event)
{
	if (result() != QDialog::Accepted)
	{
		event->ignore();
	}
}



void RegisterDialog::accept()
{
	if (name().size() >= MinimumNameLength)
	{
		QDialog::accept();
	}
}



void RegisterDialog::reject()
{
	// ignore the escape key
}
