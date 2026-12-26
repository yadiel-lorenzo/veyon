// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QButtonGroup>
#include <QCheckBox>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QShortcut>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include "LaunchDialog.h"
#include "OpenWebsiteDialog.h"
#include "ThemeIcons.h"


LaunchDialog::LaunchDialog(const QString& target, QWidget* parent) :
	QDialog(parent),
	m_model(new QStandardItemModel(this)),
	m_views(new QStackedWidget(this)),
	m_details(new QTreeView(this)),
	m_icons(new QListView(this)),
	m_status(new QLabel(tr("Commands go to: %1").arg(target), this))
{
	setWindowTitle(tr("Apps and websites"));
	resize(720, 560);

	const auto createButton = [this](const QIcon& icon, const QString& text) {
		auto button = new QToolButton(this);
		button->setIcon(icon);
		button->setIconSize({32, 32});
		button->setText(text);
		button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
		button->setAutoRaise(true);
		button->setMinimumWidth(92);
		return button;
	};
	const auto createLine = [this]() {
		auto line = new QFrame(this);
		line->setFrameShape(QFrame::VLine);
		line->setFrameShadow(QFrame::Sunken);
		return line;
	};

	auto addApplicationButton = createButton(ThemeIcons::picture(ThemeIcons::Picture::Apps), tr("Add app"));
	auto addWebsiteButton = createButton(ThemeIcons::picture(ThemeIcons::Picture::Globe), tr("Add website"));
	m_sendButton = createButton(ThemeIcons::picture(ThemeIcons::Picture::PaperPlane), tr("Send to students"));
	m_removeButton = createButton(ThemeIcons::picture(ThemeIcons::Picture::EditList, ThemeIcons::Badge::Cross), tr("Remove"));

	m_detailsButton = new QToolButton(this);
	m_detailsButton->setText(tr("Details"));
	m_iconsButton = new QToolButton(this);
	m_iconsButton->setText(tr("Large icons"));
	auto viewGroup = new QButtonGroup(this);
	auto viewLayout = new QVBoxLayout;
	for (auto button : {m_detailsButton, m_iconsButton})
	{
		button->setCheckable(true);
		button->setAutoRaise(true);
		button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
		viewGroup->addButton(button);
		viewLayout->addWidget(button);
	}

	m_showApplications = new QCheckBox(tr("Show apps"), this);
	m_showWebsites = new QCheckBox(tr("Show websites"), this);
	auto filterLayout = new QVBoxLayout;
	for (auto checkBox : {m_showApplications, m_showWebsites})
	{
		checkBox->setChecked(true);
		connect(checkBox, &QCheckBox::toggled, this, &LaunchDialog::updateList);
		filterLayout->addWidget(checkBox);
	}

	auto toolBar = new QHBoxLayout;
	toolBar->addWidget(addApplicationButton);
	toolBar->addWidget(addWebsiteButton);
	toolBar->addWidget(createLine());
	toolBar->addWidget(m_sendButton);
	toolBar->addWidget(m_removeButton);
	toolBar->addWidget(createLine());
	toolBar->addLayout(viewLayout);
	toolBar->addWidget(createLine());
	toolBar->addLayout(filterLayout);
	toolBar->addStretch(1);

	m_details->setModel(m_model);
	m_details->setRootIsDecorated(false);
	m_details->setUniformRowHeights(true);
	m_details->setIconSize({20, 20});
	m_details->setSortingEnabled(true);

	m_icons->setModel(m_model);
	m_icons->setSelectionModel(m_details->selectionModel());
	m_icons->setViewMode(QListView::IconMode);
	m_icons->setMovement(QListView::Static);
	m_icons->setResizeMode(QListView::Adjust);
	m_icons->setIconSize({LargeIconSize, LargeIconSize});
	m_icons->setGridSize({130, 104});
	m_icons->setWordWrap(true);

	for (auto view : std::initializer_list<QAbstractItemView*>{m_details, m_icons})
	{
		view->setSelectionBehavior(QAbstractItemView::SelectRows);
		view->setSelectionMode(QAbstractItemView::ExtendedSelection);
		view->setEditTriggers(QAbstractItemView::NoEditTriggers);
		connect(view, &QAbstractItemView::doubleClicked, this, &LaunchDialog::send);
		m_views->addWidget(view);
	}

	auto layout = new QVBoxLayout(this);
	layout->addLayout(toolBar);
	layout->addWidget(m_views, 1);
	layout->addWidget(m_status);

	connect(addApplicationButton, &QToolButton::clicked, this, &LaunchDialog::addApplicationRequested);
	connect(addWebsiteButton, &QToolButton::clicked, this, &LaunchDialog::addWebsiteRequested);
	connect(m_sendButton, &QToolButton::clicked, this, &LaunchDialog::send);
	connect(m_removeButton, &QToolButton::clicked, this, &LaunchDialog::removeItems);
	connect(new QShortcut(QKeySequence::Delete, this), &QShortcut::activated, this, &LaunchDialog::removeItems);
	connect(m_details->selectionModel(), &QItemSelectionModel::selectionChanged, this, &LaunchDialog::updateButtons);
	connect(m_iconsButton, &QToolButton::toggled, this, [this](bool checked) {
		m_views->setCurrentIndex(checked ? 1 : 0);
		Q_EMIT viewChanged(checked);
	});

	setView(false);
	updateButtons();
}



void LaunchDialog::setItems(const QList<Item>& items)
{
	m_items = items;
	updateList();
}



void LaunchDialog::setView(bool largeIcons)
{
	(largeIcons ? m_iconsButton : m_detailsButton)->setChecked(true);
}



void LaunchDialog::setStatus(const QString& text)
{
	m_status->setText(text);
}



void LaunchDialog::updateList()
{
	m_model->clear();
	m_model->setHorizontalHeaderLabels({tr("Name"), tr("Type"), tr("Address or program")});

	for (const auto& item : std::as_const(m_items))
	{
		if ((item.isWebsite ? m_showWebsites : m_showApplications)->isChecked() == false)
		{
			continue;
		}

		const auto isPrivate = item.isWebsite && item.path.startsWith(OpenWebsiteDialog::privatePrefix());

		auto icon = ThemeIcons::picture(item.isWebsite ? ThemeIcons::Picture::Globe : ThemeIcons::Picture::Apps);
		if (item.isWebsite == false)
		{
			// the program is usually installed on this computer, too
			const auto path = item.path.section(QLatin1Char('\n'), 0, 0).trimmed();
			const QFileInfo program(path.startsWith(QLatin1Char('"')) ? path.section(QLatin1Char('"'), 1, 1) : path);
			if (program.isAbsolute() && program.exists())
			{
				icon = QFileIconProvider().icon(program);
			}
		}

		auto name = new QStandardItem(icon, item.name);
		name->setData(item.uid, UidRole);
		name->setData(item.isRemovable, RemovableRole);
		name->setToolTip(item.path);
		m_model->appendRow({name,
							new QStandardItem(item.isWebsite == false ? tr("App") : isPrivate ? tr("Website (InPrivate)") : tr("Website")),
							new QStandardItem(QString(item.path).remove(isPrivate ? OpenWebsiteDialog::privatePrefix() : QString{}).replace(QLatin1Char('\n'), QLatin1String("; ")))});
	}

	m_details->sortByColumn(0, Qt::AscendingOrder);
	m_details->header()->resizeSection(0, 220);
	m_details->header()->resizeSection(1, 140);

	updateButtons();
}



void LaunchDialog::updateButtons()
{
	const auto rows = m_details->selectionModel()->selectedRows();
	m_sendButton->setEnabled(rows.isEmpty() == false);
	m_removeButton->setEnabled(rows.isEmpty() == false && std::all_of(rows.begin(), rows.end(), [](const QModelIndex& row) {
								   return row.data(RemovableRole).toBool();
							   }));
}



QList<QUuid> LaunchDialog::selectedItems() const
{
	QList<QUuid> items;
	const auto rows = m_details->selectionModel()->selectedRows();
	for (const auto& row : rows)
	{
		items.append(row.data(UidRole).toUuid());
	}
	return items;
}



void LaunchDialog::send()
{
	const auto items = selectedItems();
	if (items.isEmpty() == false)
	{
		Q_EMIT sendRequested(items);
	}
}



void LaunchDialog::removeItems()
{
	const auto items = selectedItems();
	if (m_removeButton->isEnabled() &&
		QMessageBox::question(this, windowTitle(), items.size() == 1 ? tr("Remove this entry from the list?") : tr("Remove these %1 entries from the list?").arg(items.size())) == QMessageBox::Yes)
	{
		Q_EMIT removeRequested(items);
	}
}
