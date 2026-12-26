// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QDialogButtonBox>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "GroupDialog.h"
#include "StudentName.h"


GroupDialog::GroupDialog(const ComputerGroups::List& groups, const ComputerControlInterfaceList& computers, QWidget* parent) :
	QDialog(parent),
	m_groups(groups),
	m_groupList(new QListWidget(this)),
	m_computerList(new QListWidget(this)),
	m_hint(new QLabel(this))
{
	setWindowTitle(tr("Groups"));
	resize(680, 520);

	auto sortedComputers = computers;
	std::sort(sortedComputers.begin(), sortedComputers.end(), [](const ComputerControlInterface::Pointer& a, const ComputerControlInterface::Pointer& b) {
		return a->computer().displayName().localeAwareCompare(b->computer().displayName()) < 0;
	});
	for (const auto& computer : std::as_const(sortedComputers))
	{
		const auto student = StudentName::get(computer);
		const auto name = computer->computer().displayName();
		const auto item = createItem(m_computerList, student.isEmpty() ? name : QStringLiteral("%1 (%2)").arg(name, student));
		item->setData(Qt::UserRole, computer->computer().networkObjectUid());
		item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
		item->setCheckState(Qt::Unchecked);
	}

	const auto addButton = [this](QLayout* layout, const QString& text, const std::function<void()>& function) {
		auto button = new QPushButton(text, this);
		button->setAutoDefault(false);
		connect(button, &QPushButton::clicked, this, function);
		layout->addWidget(button);
		return button;
	};

	auto groupButtonLayout = new QHBoxLayout;
	addButton(groupButtonLayout, tr("New"), [this]() { addGroup({}); });
	m_groupButtons = {addButton(groupButtonLayout, tr("Rename"), [this]() { renameGroup(); }),
					  addButton(groupButtonLayout, tr("Delete"), [this]() { removeGroup(); })};

	auto groupLayout = new QVBoxLayout;
	groupLayout->addWidget(new QLabel(tr("Groups"), this));
	groupLayout->addWidget(m_groupList, 1);
	groupLayout->addLayout(groupButtonLayout);

	auto computerButtonLayout = new QHBoxLayout;
	m_groupButtons.append(addButton(computerButtonLayout, tr("Select all"), [this]() { setAllChecked(true); }));
	m_groupButtons.append(addButton(computerButtonLayout, tr("Select none"), [this]() { setAllChecked(false); }));
	computerButtonLayout->addStretch(1);

	auto computerLayout = new QVBoxLayout;
	computerLayout->addWidget(m_hint);
	computerLayout->addWidget(m_computerList, 1);
	computerLayout->addLayout(computerButtonLayout);

	auto listLayout = new QHBoxLayout;
	listLayout->addLayout(groupLayout, 2);
	listLayout->addLayout(computerLayout, 3);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto mainLayout = new QVBoxLayout(this);
	mainLayout->addLayout(listLayout, 1);
	mainLayout->addWidget(buttonBox);

	for (int i = 0; i < m_groups.size(); ++i)
	{
		createItem(m_groupList, {});
		updateGroupItem(i);
	}

	connect(m_groupList, &QListWidget::currentRowChanged, this, &GroupDialog::showGroup);
	connect(m_groupList, &QListWidget::itemDoubleClicked, this, &GroupDialog::renameGroup);
	connect(m_computerList, &QListWidget::itemChanged, this, &GroupDialog::updateComputer);

	m_groupList->setCurrentRow(0);
	showGroup();
}



void GroupDialog::addGroup(const QSet<QUuid>& computers)
{
	const auto name = askForName(tr("New group"), tr("Group %1").arg(m_groups.size() + 1));
	if (name.isEmpty())
	{
		return;
	}

	m_groups.append({name, computers});
	createItem(m_groupList, {});
	updateGroupItem(int(m_groups.size()) - 1);
	m_groupList->setCurrentRow(int(m_groups.size()) - 1);
}



void GroupDialog::setCurrentGroup(int index)
{
	m_groupList->setCurrentRow(qMax(0, index));
}



int GroupDialog::currentGroup() const
{
	return m_groupList->currentRow();
}



QString GroupDialog::askForName(const QString& title, const QString& name)
{
	return QInputDialog::getText(this, title, tr("Name of the group:"), QLineEdit::Normal, name).simplified().left(40);
}



void GroupDialog::renameGroup()
{
	const auto index = currentGroup();
	if (index >= 0)
	{
		const auto name = askForName(tr("Rename group"), m_groups[index].name);
		if (name.isEmpty() == false)
		{
			m_groups[index].name = name;
			updateGroupItem(index);
			showGroup();
		}
	}
}



void GroupDialog::removeGroup()
{
	const auto index = currentGroup();
	if (index >= 0)
	{
		m_groups.removeAt(index);
		delete m_groupList->takeItem(index);
		showGroup();
	}
}



void GroupDialog::setAllChecked(bool checked)
{
	for (int i = 0; i < m_computerList->count(); ++i)
	{
		m_computerList->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
	}
}



void GroupDialog::showGroup()
{
	const auto index = currentGroup();
	const auto valid = index >= 0 && index < m_groups.size();

	m_updating = true;
	for (int i = 0; i < m_computerList->count(); ++i)
	{
		const auto item = m_computerList->item(i);
		item->setCheckState(valid && m_groups[index].computers.contains(item->data(Qt::UserRole).toUuid()) ? Qt::Checked : Qt::Unchecked);
	}
	m_updating = false;

	m_computerList->setEnabled(valid);
	for (auto button : std::as_const(m_groupButtons))
	{
		button->setEnabled(valid);
	}
	m_hint->setText(valid ? tr("Computers in \"%1\"").arg(m_groups[index].name) : tr("Click \"New\" to create a group."));
}



void GroupDialog::updateComputer(QListWidgetItem* item)
{
	const auto index = currentGroup();
	if (m_updating || index < 0)
	{
		return;
	}

	const auto uid = item->data(Qt::UserRole).toUuid();
	if (item->checkState() == Qt::Checked)
	{
		m_groups[index].computers.insert(uid);
	}
	else
	{
		m_groups[index].computers.remove(uid);
	}
	updateGroupItem(index);
}



void GroupDialog::updateGroupItem(int index)
{
	m_groupList->item(index)->setText(QStringLiteral("%1 (%2)").arg(m_groups[index].name).arg(m_groups[index].computers.size()));
}



QListWidgetItem* GroupDialog::createItem(QListWidget* list, const QString& text) const
{
	auto item = new QListWidgetItem(text);
	// without a fixed height the rows overlap because of the spacing added by the theme
	item->setSizeHint(QSize(0, list->fontMetrics().height() + 14));
	list->addItem(item);
	return item;
}
