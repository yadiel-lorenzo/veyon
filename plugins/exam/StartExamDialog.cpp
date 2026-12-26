// SPDX-License-Identifier: GPL-2.0-or-later

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>

#include "ExamSession.h"
#include "StartExamDialog.h"

namespace {

QSettings* createSettings(QObject* parent)
{
	return new QSettings(QSettings::UserScope, QStringLiteral("Veyon Solutions"), QStringLiteral("Veyon Exam"), parent);
}

}


StartExamDialog::StartExamDialog(QWidget* parent) :
	QDialog(parent),
	m_url(new QLineEdit(this)),
	m_browser(new QComboBox(this))
{
	setWindowTitle(tr("Start exam"));
	resize(520, 0);

	m_browser->addItem(tr("Take a Test (locks the computer)"), ExamSession::TakeATest);
	m_browser->addItem(tr("Microsoft Edge in full screen (less secure)"), ExamSession::EdgeKiosk);

	const auto settings = createSettings(this);
	m_url->setText(settings->value(QStringLiteral("Url"), QStringLiteral("https://teams.microsoft.com/v2")).toString());
	m_browser->setCurrentIndex(qMax(0, m_browser->findData(settings->value(QStringLiteral("Browser"), ExamSession::TakeATest).toInt())));

	auto hint = new QLabel(tr("The exam opens on the computers right away. Students need to be logged on."), this);
	hint->setWordWrap(true);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto startButton = buttonBox->button(QDialogButtonBox::Ok);
	startButton->setText(tr("Start exam"));

	auto layout = new QFormLayout(this);
	layout->addRow(tr("Exam address:"), m_url);
	layout->addRow(tr("Browser:"), m_browser);
	layout->addRow(hint);
	layout->addRow(buttonBox);

	const auto updateButton = [this, startButton]() { startButton->setEnabled(url().isValid()); };
	connect(m_url, &QLineEdit::textChanged, this, updateButton);
	updateButton();

	connect(buttonBox, &QDialogButtonBox::accepted, this, &StartExamDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}



QUrl StartExamDialog::url() const
{
	return ExamSession::parseUrl(m_url->text());
}



int StartExamDialog::browser() const
{
	return m_browser->currentData().toInt();
}



void StartExamDialog::accept()
{
	const auto settings = createSettings(this);
	settings->setValue(QStringLiteral("Url"), m_url->text().trimmed());
	settings->setValue(QStringLiteral("Browser"), browser());

	QDialog::accept();
}
