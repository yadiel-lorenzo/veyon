// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTabWidget>
#include <QVBoxLayout>

#include "WebsiteListDialog.h"

namespace {

class WebsiteSettings : public QSettings
{
public:
	WebsiteSettings() :
		QSettings(QSettings::UserScope, QStringLiteral("Veyon Solutions"), QStringLiteral("Veyon Websites"))
	{
	}
};

QString settingsKey(BrowserPolicy::Mode mode)
{
	return mode == BrowserPolicy::ApprovedOnly ? QStringLiteral("Approved") : QStringLiteral("Restricted");
}

// everything required for signing in and working with Microsoft 365 and Teams
QStringList defaultApprovedWebsites()
{
	return {QStringLiteral("microsoft.com"), QStringLiteral("microsoftonline.com"), QStringLiteral("live.com"),
			QStringLiteral("office.com"), QStringLiteral("office365.com"), QStringLiteral("microsoft365.com"),
			QStringLiteral("cloud.microsoft"), QStringLiteral("sharepoint.com"), QStringLiteral("onedrive.com")};
}

}


WebsiteListDialog::WebsiteListDialog(QWidget* parent) :
	QDialog(parent),
	m_tabs(new QTabWidget(this)),
	m_approved(addList(tr("Approved websites"),
					   tr("With \"Approved websites only\", students can open nothing but these websites. Write one per line."),
					   BrowserPolicy::ApprovedOnly)),
	m_restricted(addList(tr("Restricted websites"),
						 tr("With \"Block restricted websites\", students can open everything except these websites. Write one per line."),
						 BrowserPolicy::BlockRestricted))
{
	setWindowTitle(tr("Website lists"));
	resize(520, 460);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &WebsiteListDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(m_tabs);
	layout->addWidget(buttonBox);
}



QStringList WebsiteListDialog::websites(BrowserPolicy::Mode mode)
{
	return WebsiteSettings().value(settingsKey(mode),
								   mode == BrowserPolicy::ApprovedOnly ? defaultApprovedWebsites() : QStringList{}).toStringList();
}



void WebsiteListDialog::showList(BrowserPolicy::Mode mode)
{
	m_tabs->setCurrentIndex(mode == BrowserPolicy::ApprovedOnly ? 0 : 1);
}



void WebsiteListDialog::accept()
{
	WebsiteSettings settings;

	for (const auto& [edit, mode] : {std::pair{m_approved, BrowserPolicy::ApprovedOnly}, std::pair{m_restricted, BrowserPolicy::BlockRestricted}})
	{
		QStringList lines;
		const auto allLines = edit->toPlainText().split(QLatin1Char('\n'));
		for (const auto& line : allLines)
		{
			if (line.trimmed().isEmpty() == false)
			{
				lines.append(line.trimmed());
			}
		}

		for (const auto& line : std::as_const(lines))
		{
			if (BrowserPolicy::parseWebsites({line}).isEmpty())
			{
				showList(mode);
				QMessageBox::warning(this, windowTitle(), tr("\"%1\" is not a valid website. Example: canva.com").arg(line));
				return;
			}
		}

		settings.setValue(settingsKey(mode), BrowserPolicy::parseWebsites(lines));
	}

	QDialog::accept();
}



QPlainTextEdit* WebsiteListDialog::addList(const QString& title, const QString& hint, BrowserPolicy::Mode mode)
{
	auto page = new QWidget(m_tabs);
	auto label = new QLabel(hint, page);
	label->setWordWrap(true);

	auto edit = new QPlainTextEdit(page);
	edit->setPlaceholderText(QStringLiteral("canva.com\nwikipedia.org"));
	edit->setPlainText(websites(mode).join(QLatin1Char('\n')));

	auto layout = new QVBoxLayout(page);
	layout->addWidget(label);
	layout->addWidget(edit);

	m_tabs->addTab(page, title);

	return edit;
}
