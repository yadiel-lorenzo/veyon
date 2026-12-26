// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>

#include <QCursor>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QTabBar>
#include <QTreeWidget>
#include <QUrl>

#include "BuiltinFeatures.h"
#include "ComputerControlInterface.h"
#include "FeatureManager.h"
#include "GroupDialog.h"
#include "MonitoringMode.h"
#include "Ribbon.h"
#include "ThemeIcons.h"
#include "ToolButton.h"
#include "UserConfig.h"
#include "VeyonMaster.h"

namespace {

QString refreshCommand()
{
	return QStringLiteral("Refresh");
}

QString allowEverythingCommand()
{
	return QStringLiteral("AllowEverything");
}

QString whiteboardCommand()
{
	return QStringLiteral("Whiteboard");
}

QString helpSoundCommand()
{
	return QStringLiteral("HelpSound");
}

QString studentChatCommand()
{
	return QStringLiteral("StudentChat");
}

QString homeKey()
{
	return QStringLiteral("HomeCommands");
}

QString parentKey()
{
	return QStringLiteral("UI");
}

}


Ribbon::Ribbon(VeyonMaster& master, QWidget* parent) :
	QWidget(parent),
	m_master(master),
	m_pages(pages(master)),
	m_tabs(new QTabBar(this)),
	m_stack(new QStackedWidget(this)),
	m_groupButton(new QToolButton(this)),
	m_groups(ComputerGroups::load(master.userConfig()))
{
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

	m_tabs->setDrawBase(false);
	m_tabs->setExpanding(false);
	m_tabs->setUsesScrollButtons(false);
	auto tabFont = m_tabs->font();
	tabFont.setBold(true);
	m_tabs->setFont(tabFont);

	createGroupButton();

	auto headerLayout = new QHBoxLayout;
	headerLayout->setContentsMargins(0, 0, 0, 0);
	headerLayout->addWidget(m_tabs);
	headerLayout->addStretch(1);
	headerLayout->addWidget(new QLabel(tr("Commands go to:"), this));
	headerLayout->addWidget(m_groupButton);

	auto layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(4);
	layout->addLayout(headerLayout);
	layout->addWidget(m_stack);

	m_tabs->addTab(tr("Home"));
	m_stack->addWidget(createPage(homeCommands(), true));
	for (const auto& page : std::as_const(m_pages))
	{
		m_tabs->addTab(page.title);
		m_stack->addWidget(createPage(page.commands, false));
	}

	connect(m_tabs, &QTabBar::currentChanged, m_stack, &QStackedWidget::setCurrentIndex);

	connect(&m_stateTimer, &QTimer::timeout, this, &Ribbon::updateStates);
	m_stateTimer.start(StateUpdateInterval);

	updateStates();
	updateHeight();
}



QList<Ribbon::Page> Ribbon::pages(const VeyonMaster& master)
{
	QList<Page> pages{
		{tr("Manage"),
		 {QStringLiteral("MonitoringMode"), QStringLiteral("ScreenLock"), {}, QStringLiteral("Demo"), whiteboardCommand(), {},
		  QStringLiteral("RemoteView"), QStringLiteral("RemoteControl"), QStringLiteral("Screenshot"), {}, refreshCommand()}},
		{tr("Send"),
		 {QStringLiteral("ClassChat"), studentChatCommand(), QStringLiteral("TextMessage"), {}, QStringLiteral("DistributeFiles"), QStringLiteral("FileCollect"), {},
		  QStringLiteral("OpenWebsite"), QStringLiteral("StartApp")}},
		{tr("Restrict"),
		 {QStringLiteral("BlockInternet"), {}, QStringLiteral("ApprovedWebsitesOnly"), QStringLiteral("BlockRestrictedWebsites"),
		  QStringLiteral("EditWebsiteLists"), {}, QStringLiteral("BlockCamera"), QStringLiteral("BlockPrinting"), QStringLiteral("MuteSound"), {}, allowEverythingCommand()}},
		{tr("Class"),
		 {QStringLiteral("RequestStudentNames"), QStringLiteral("CloseStudentRegister"), QStringLiteral("SignOutStudents"), QStringLiteral("SaveAttendance"), {},
		  QStringLiteral("HandIn"), QStringLiteral("OpenHandInFolder"), {},
		  QStringLiteral("FinishHelpRequest"), QStringLiteral("ClearHelpRequests"), helpSoundCommand(), {}, QStringLiteral("StartExam"), QStringLiteral("EndExam")}},
		{tr("Administer"),
		 {QStringLiteral("PowerOn"), QStringLiteral("Reboot"), QStringLiteral("PowerDown"), {},
		  QStringLiteral("UserLogin"), QStringLiteral("UserLogoff"), {}, QStringLiteral("UpdateComputers")}},
	};

	// functions of plugins which are not part of any page
	QStringList known;
	for (const auto& page : std::as_const(pages))
	{
		known += page.commands;
	}
	known += switches().values();

	pages.last().commands.append(QString{});
	for (const auto& feature : master.features())
	{
		const auto subFeatures = master.subFeatures(feature.uid());
		if (feature.testFlag(Feature::Flag::Meta) == false && known.contains(feature.name()) == false &&
			std::none_of(subFeatures.begin(), subFeatures.end(), [&known](const Feature& subFeature) { return known.contains(subFeature.name()); }))
		{
			pages.last().commands.append(feature.name());
		}
	}

	return pages;
}



// settings of Veyon Master which are independent of the selected computers
bool Ribbon::isSetting(const QString& command)
{
	return command == helpSoundCommand() || command == studentChatCommand();
}



QHash<QString, QString> Ribbon::switches()
{
	return {
		{QStringLiteral("BlockInternet"), QStringLiteral("AllowInternet")},
		{QStringLiteral("ApprovedWebsitesOnly"), QStringLiteral("AllWebsites")},
		{QStringLiteral("BlockRestrictedWebsites"), QStringLiteral("AllWebsites")},
		{QStringLiteral("BlockCamera"), QStringLiteral("AllowCamera")},
		{QStringLiteral("BlockPrinting"), QStringLiteral("AllowPrinting")},
		{QStringLiteral("MuteSound"), QStringLiteral("AllowSound")},
	};
}



QStringList Ribbon::defaultHomeCommands()
{
	return {QStringLiteral("MonitoringMode"), QStringLiteral("ScreenLock"), QStringLiteral("BlockInternet"), QStringLiteral("RemoteControl"),
			QStringLiteral("ClassChat"), QStringLiteral("DistributeFiles"), QStringLiteral("OpenWebsite"), QStringLiteral("StartExam"),
			QStringLiteral("RequestStudentNames"), whiteboardCommand(), refreshCommand()};
}



QStringList Ribbon::homeCommands() const
{
	const auto commands = m_master.userConfig().value(homeKey(), parentKey(), defaultHomeCommands().join(QLatin1Char(','))).toString();
	return commands.split(QLatin1Char(','), Qt::SkipEmptyParts);
}



void Ribbon::setHomeCommands(const QStringList& commands)
{
	// an empty value would be read as the default
	m_master.userConfig().setValue(homeKey(), commands.isEmpty() ? QStringLiteral(",") : commands.join(QLatin1Char(',')), parentKey());
	m_master.userConfig().flushStore();

	// the buttons may be in use at the moment
	QTimer::singleShot(0, this, &Ribbon::rebuildHome);
}



Feature Ribbon::findFeature(const VeyonMaster& master, const QString& name)
{
	const auto features = master.allFeatures();
	for (const auto& feature : features)
	{
		if (feature.name() == name && feature.testFlag(Feature::Flag::Meta) == false)
		{
			return feature;
		}
	}
	return {};
}



QString Ribbon::title(const Feature& feature)
{
	static const QHash<QString, QString> titles{
		{QStringLiteral("DistributeFiles"), tr("Send files")},
		{QStringLiteral("FileCollect"), tr("Collect files")},
		{QStringLiteral("StartApp"), tr("Start app")},
		{QStringLiteral("ApprovedWebsitesOnly"), tr("Approved sites only")},
		{QStringLiteral("BlockRestrictedWebsites"), tr("Block listed sites")},
		{QStringLiteral("EditWebsiteLists"), tr("Edit site lists")},
		{QStringLiteral("RequestStudentNames"), tr("Open register")},
		{QStringLiteral("CloseStudentRegister"), tr("Close register")},
		{QStringLiteral("SignOutStudents"), tr("Sign out students")},
		{QStringLiteral("SaveAttendance"), tr("Save attendance")},
		{QStringLiteral("StartExam"), tr("Start exam")},
		{QStringLiteral("EndExam"), tr("End exam")},
	};
	return feature.parentUid().isNull() || titles.contains(feature.name()) ? titles.value(feature.name(), feature.displayName()) : feature.displayName();
}



QIcon Ribbon::icon(const VeyonMaster& master, const Feature& feature)
{
	const auto icon = ThemeIcons::featureIcon(feature);
	if (icon.isNull() && feature.parentUid().isNull() == false)
	{
		for (const auto& parent : master.features())
		{
			if (parent.uid() == feature.parentUid())
			{
				return ThemeIcons::featureIcon(parent);
			}
		}
	}
	return icon;
}



QString Ribbon::commandTitle(const QString& command) const
{
	if (command == refreshCommand())
	{
		return tr("Refresh");
	}
	if (command == allowEverythingCommand())
	{
		return tr("Allow everything");
	}
	if (command == whiteboardCommand())
	{
		return tr("Whiteboard");
	}
	return title(findFeature(command));
}



QWidget* Ribbon::createPage(const QStringList& commands, bool home)
{
	auto page = new QWidget;
	auto layout = new QHBoxLayout(page);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(4);

	auto separatorNeeded = false;
	for (const auto& command : commands)
	{
		if (command.isEmpty())
		{
			separatorNeeded = layout->count() > 0;
			continue;
		}

		auto button = createButton(command, home);
		if (button == nullptr)
		{
			continue;
		}

		if (separatorNeeded)
		{
			auto separator = new QFrame(page);
			separator->setFrameShape(QFrame::VLine);
			separator->setStyleSheet(QStringLiteral("color: palette(mid); margin: 8px 2px;"));
			layout->addWidget(separator);
			separatorNeeded = false;
		}
		layout->addWidget(button);
	}

	if (home)
	{
		auto button = new ToolButton(ThemeIcons::picture(ThemeIcons::Picture::Customize), tr("Customize"), {},
									 tr("Choose the functions of this tab"));
		button->setIconSize(QSize(32, 32));
		connect(button, &QToolButton::clicked, this, &Ribbon::customizeHome);
		layout->addWidget(button);
	}

	layout->addStretch(1);

	auto area = new QScrollArea(this);
	area->setFrameShape(QFrame::NoFrame);
	area->setWidgetResizable(true);
	area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	area->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; }"));
	area->setWidget(page);
	// setWidget() turns this on
	page->setAutoFillBackground(false);
	return area;
}



void Ribbon::rebuildHome()
{
	const auto oldPage = m_stack->widget(0);
	const auto currentIndex = m_stack->currentIndex();

	m_buttons.removeIf([oldPage](const Button& button) { return oldPage->isAncestorOf(button.button); });
	m_stack->removeWidget(oldPage);
	oldPage->deleteLater();

	m_stack->insertWidget(0, createPage(homeCommands(), true));
	m_stack->setCurrentIndex(currentIndex);

	updateStates();
	updateHeight();
}



ToolButton* Ribbon::createButton(const QString& command, bool home)
{
	Button entry;
	entry.command = command;

	if (command == refreshCommand())
	{
		entry.button = new ToolButton(ThemeIcons::picture(ThemeIcons::Picture::Refresh),
									  commandTitle(command), {}, tr("Check again which computers are powered on"));
	}
	else if (command == whiteboardCommand())
	{
		entry.button = new ToolButton(ThemeIcons::picture(ThemeIcons::Picture::Whiteboard), commandTitle(command), {},
									  tr("Open Microsoft Whiteboard and show it on the screens of the students"));
		entry.button->setCheckable(true);
	}
	else if (command == allowEverythingCommand())
	{
		entry.button = new ToolButton(ThemeIcons::picture(ThemeIcons::Picture::Check),
									  commandTitle(command), {}, tr("Allow Internet, all websites, camera, printing and sound again"));
	}
	else
	{
		entry.feature = findFeature(command);
		if (entry.feature.isValid() == false)
		{
			return nullptr;
		}

		const auto offCommand = switches().value(command);
		if (offCommand.isEmpty() == false)
		{
			entry.offFeature = findFeature(offCommand);
		}

		entry.button = new ToolButton(icon(m_master, entry.feature), title(entry.feature), entry.feature.displayNameActive(),
									  entry.feature.description(), home ? QKeySequence{} : entry.feature.shortcut());
		entry.button->setCheckable(entry.feature.testFlag(Feature::Flag::Mode) || entry.offFeature.isValid() || isSetting(command));

		// allows plugins to find the button
		if (home == false)
		{
			entry.button->setObjectName(entry.feature.name());
		}
	}

	const auto button = entry.button;
	button->setIconSize(QSize(32, 32));
	if (ToolButton::iconOnlyMode())
	{
		button->setToolButtonStyle(Qt::ToolButtonIconOnly);
	}
	button->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(button, &QToolButton::clicked, this, [this, command]() { run(command); });
	connect(button, &QWidget::customContextMenuRequested, this, [this, button, command, home](QPoint position) {
		showButtonMenu(button, command, home, button->mapToGlobal(position));
	});

	m_buttons.append(entry);
	updateMenu(entry);

	return button;
}



void Ribbon::run(const QString& command)
{
	if (command == refreshCommand())
	{
		Q_EMIT refreshRequested();
		return;
	}

	if (command == whiteboardCommand())
	{
		if (isWhiteboardShared())
		{
			// starting the current mode again stops it
			runSubFeature(findFeature(QStringLiteral("Demo")), VeyonCore::featureManager().feature(m_master.currentMode()));
		}
		else
		{
			showWhiteboardMenu();
		}
		updateStates();
		return;
	}

	if (command == allowEverythingCommand())
	{
		for (const auto& name : {QStringLiteral("AllowInternet"), QStringLiteral("AllWebsites"), QStringLiteral("AllowCamera"), QStringLiteral("AllowPrinting"),
								 QStringLiteral("AllowSound")})
		{
			const auto feature = findFeature(name);
			if (feature.isValid())
			{
				m_master.runFeature(feature);
			}
		}
		return;
	}

	const auto feature = findFeature(command);
	const auto offFeature = findFeature(switches().value(command));

	if (offFeature.isValid())
	{
		// switch it off if it's active on all computers
		auto computers = m_master.filteredComputerControlInterfaces();
		computers.removeLocalHostInterfaces();

		auto connectedCount = 0;
		auto activeCount = 0;
		for (const auto& computer : std::as_const(computers))
		{
			if (computer->state() == ComputerControlInterface::State::Connected)
			{
				++connectedCount;
				activeCount += computer->activeFeatures().contains(feature.uid()) ? 1 : 0;
			}
		}
		m_master.runFeature(connectedCount > 0 && activeCount == connectedCount ? offFeature : feature);
	}
	else if (feature.isValid())
	{
		m_master.runFeature(feature);
		if (feature.testFlag(Feature::Flag::Mode))
		{
			reloadMenus();
		}
	}

	updateStates();
}



void Ribbon::runSubFeature(const Feature& parent, const Feature& feature)
{
	m_master.runFeature(feature);

	if (parent.testFlag(Feature::Flag::Mode))
	{
		reloadMenus();
		updateStates();
	}
}



bool Ribbon::isWhiteboardShared() const
{
	const auto demoModes = m_master.subFeatures(findFeature(QStringLiteral("Demo")).uid());
	return m_whiteboardShared && std::any_of(demoModes.begin(), demoModes.end(), [this](const Feature& feature) {
		return feature.uid() == m_master.currentMode();
	});
}



void Ribbon::showWhiteboardMenu()
{
	QMenu menu(this);
	menu.addAction(tr("Show in full screen (students only watch)"), this, [this]() { shareWhiteboard(QStringLiteral("ShareOwnScreenFullScreen")); });
	menu.addAction(tr("Show in a window (students keep working)"), this, [this]() { shareWhiteboard(QStringLiteral("ShareOwnScreenWindow")); });
	menu.addSeparator();
	menu.addAction(tr("Only open it on my computer"), this, &Ribbon::openWhiteboard);
	menu.exec(QCursor::pos());
}



void Ribbon::shareWhiteboard(const QString& demoFeature)
{
	const auto feature = findFeature(demoFeature);
	if (feature.isValid() == false)
	{
		return;
	}

	openWhiteboard();

	// the screen may be shared already
	if (m_master.currentMode() != feature.uid())
	{
		runSubFeature(findFeature(QStringLiteral("Demo")), feature);
	}
	m_whiteboardShared = true;
}



// Uses the app from the Microsoft Store if it's installed
void Ribbon::openWhiteboard()
{
#ifdef Q_OS_WIN
	const QSettings protocol(QStringLiteral("HKEY_CLASSES_ROOT\\ms-whiteboard-cmd"), QSettings::NativeFormat);
	if (protocol.contains(QStringLiteral("URL Protocol")) && QDesktopServices::openUrl(QUrl(QStringLiteral("ms-whiteboard-cmd:"))))
	{
		return;
	}
#endif
	QDesktopServices::openUrl(QUrl(QStringLiteral("https://whiteboard.cloud.microsoft")));
}



void Ribbon::reloadMenus()
{
	for (const auto& button : std::as_const(m_buttons))
	{
		updateMenu(button);
	}
}



void Ribbon::updateMenu(const Button& button)
{
	if (button.feature.isValid() == false || button.offFeature.isValid() || button.feature.parentUid().isNull() == false)
	{
		return;
	}

	// this may be called while an action of the menu is being triggered
	if (button.button->menu())
	{
		button.button->menu()->close();
		button.button->menu()->deleteLater();
		button.button->setMenu(nullptr);
		button.button->setPopupMode(QToolButton::DelayedPopup);
	}

	const auto feature = button.feature;
	const auto subFeatures = m_master.subFeatures(feature.uid());
	const auto isActiveMode = feature.testFlag(Feature::Flag::Mode) &&
		(m_master.currentMode() == feature.uid() ||
		 std::any_of(subFeatures.begin(), subFeatures.end(), [this](const Feature& subFeature) { return subFeature.uid() == m_master.currentMode(); }));

	// active modes are stopped with a click
	if (subFeatures.isEmpty() || isActiveMode)
	{
		return;
	}

	auto menu = new QMenu(button.button);
	menu->setObjectName(feature.name());
	menu->setToolTipsVisible(true);

	for (const auto& subFeature : subFeatures)
	{
		auto action = menu->addAction(ThemeIcons::featureIcon(subFeature), subFeature.displayName(), this,
									  [this, feature, subFeature]() { runSubFeature(feature, subFeature); });
		action->setToolTip(subFeature.description());
		action->setObjectName(subFeature.uid().toString());
		if (subFeature.testFlag(Feature::Flag::Option))
		{
			action->setCheckable(true);
			action->setChecked(subFeature.testFlag(Feature::Flag::Checked));
		}
	}

	button.button->setMenu(menu);
	button.button->setPopupMode(QToolButton::InstantPopup);
}



// shows which mode is active and what is in effect on the computers
void Ribbon::updateStates()
{
	auto computers = m_master.filteredComputerControlInterfaces();
	computers.removeLocalHostInterfaces();
	computers.erase(std::remove_if(computers.begin(), computers.end(), [](const ComputerControlInterface::Pointer& computer) {
						return computer->state() != ComputerControlInterface::State::Connected;
					}),
					computers.end());

	for (const auto& entry : std::as_const(m_buttons))
	{
		if (entry.feature.isValid() && entry.feature.testFlag(Feature::Flag::Mode))
		{
			const auto subFeatures = m_master.subFeatures(entry.feature.uid());
			entry.button->setChecked(m_master.currentMode() == entry.feature.uid() ||
									 std::any_of(subFeatures.begin(), subFeatures.end(), [this](const Feature& subFeature) {
										 return subFeature.uid() == m_master.currentMode();
									 }));
		}
		else if (entry.command == whiteboardCommand())
		{
			m_whiteboardShared = isWhiteboardShared();
			entry.button->setChecked(m_whiteboardShared);
			entry.button->setText(m_whiteboardShared ? tr("Stop whiteboard") : commandTitle(entry.command));
		}
		else if (isSetting(entry.command))
		{
			const auto enabled = m_master.userConfig().value(entry.command, parentKey(), true).toBool();
			entry.button->setChecked(enabled);
			entry.button->setText(enabled ? QStringLiteral("\u2713 ") + title(entry.feature) : tr("%1 off").arg(title(entry.feature)));
		}
		else if (entry.offFeature.isValid())
		{
			const auto count = std::count_if(computers.begin(), computers.end(), [&entry](const ComputerControlInterface::Pointer& computer) {
				return computer->activeFeatures().contains(entry.feature.uid());
			});
			entry.button->setChecked(count > 0 && count == computers.size());

			auto text = title(entry.feature);
			if (count > 0)
			{
				text = count == computers.size() ? QStringLiteral("\u2713 ") + text : QStringLiteral("%1 (%2/%3)").arg(text).arg(count).arg(computers.size());
			}
			entry.button->setText(text);
		}
	}
}



void Ribbon::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	updateHeight();
}



// the scroll bar must not cover the buttons
void Ribbon::updateHeight()
{
	auto height = 0;
	for (int i = 0; i < m_stack->count(); ++i)
	{
		const auto area = qobject_cast<QScrollArea*>(m_stack->widget(i));
		if (area && area->widget())
		{
			const auto size = area->widget()->sizeHint();
			height = qMax(height, size.height() + (size.width() > width() ? area->horizontalScrollBar()->sizeHint().height() : 0));
		}
	}
	m_stack->setFixedHeight(height);
}



void Ribbon::showButtonMenu(ToolButton* button, const QString& command, bool home, QPoint position)
{
	auto commands = homeCommands();
	const auto index = commands.indexOf(command);

	QMenu menu(button);
	if (home)
	{
		menu.addAction(tr("Remove from Home"), this, [&]() {
			commands.removeAll(command);
			setHomeCommands(commands);
		});
		menu.addSeparator();
		menu.addAction(tr("Move to the left"), this, [&]() {
				commands.move(index, index - 1);
				setHomeCommands(commands);
			})->setEnabled(index > 0);
		menu.addAction(tr("Move to the right"), this, [&]() {
				commands.move(index, index + 1);
				setHomeCommands(commands);
			})->setEnabled(index >= 0 && index < commands.size() - 1);
		menu.addSeparator();
		menu.addAction(tr("Customize Home..."), this, &Ribbon::customizeHome);
	}
	else
	{
		menu.addAction(tr("Add to Home"), this, [&]() {
				commands.append(command);
				setHomeCommands(commands);
			})->setEnabled(index < 0);
	}
	menu.exec(position);
}



void Ribbon::customizeHome()
{
	QDialog dialog(window());
	dialog.setWindowTitle(tr("Customize Home"));
	dialog.resize(420, 560);

	const auto commands = homeCommands();

	auto tree = new QTreeWidget(&dialog);
	tree->setHeaderHidden(true);
	for (const auto& page : std::as_const(m_pages))
	{
		auto pageItem = new QTreeWidgetItem(tree, {page.title});
		pageItem->setFlags(Qt::ItemIsEnabled);
		for (const auto& command : page.commands)
		{
			const auto title = command.isEmpty() ? QString{} : commandTitle(command);
			if (title.isEmpty() == false)
			{
				auto item = new QTreeWidgetItem(pageItem, {title});
				item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
				item->setData(0, Qt::UserRole, command);
				item->setCheckState(0, commands.contains(command) ? Qt::Checked : Qt::Unchecked);
			}
		}
	}
	tree->expandAll();

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
	connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	auto hint = new QLabel(tr("To change the order, right-click a button on Home."), &dialog);
	hint->setWordWrap(true);

	auto layout = new QVBoxLayout(&dialog);
	layout->addWidget(new QLabel(tr("Choose the functions to show on Home:"), &dialog));
	layout->addWidget(tree, 1);
	layout->addWidget(hint);
	layout->addWidget(buttonBox);

	if (dialog.exec() != QDialog::Accepted)
	{
		return;
	}

	// keep the order of the existing buttons
	auto newCommands = commands;
	for (QTreeWidgetItemIterator it(tree); *it; ++it)
	{
		const auto command = (*it)->data(0, Qt::UserRole).toString();
		if (command.isEmpty())
		{
			continue;
		}
		if ((*it)->checkState(0) != Qt::Checked)
		{
			newCommands.removeAll(command);
		}
		else if (newCommands.contains(command) == false)
		{
			newCommands.append(command);
		}
	}
	setHomeCommands(newCommands);
}



void Ribbon::createGroupButton()
{
	m_groupButton->setPopupMode(QToolButton::InstantPopup);
	m_groupButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	m_groupButton->setIcon(ThemeIcons::picture(ThemeIcons::Picture::People));
	m_groupButton->setIconSize(QSize(20, 20));
	m_groupButton->setToolTip(tr("Choose which computers are shown and receive the commands"));
	m_groupButton->setMenu(new QMenu(m_groupButton));
	connect(m_groupButton->menu(), &QMenu::aboutToShow, this, &Ribbon::updateGroupMenu);
	setGroup(-1);
}



void Ribbon::updateGroupMenu()
{
	auto menu = m_groupButton->menu();
	menu->clear();

	const auto addGroup = [this, menu](const QString& text, int index) {
		auto action = menu->addAction(text, this, [this, index]() { setGroup(index); });
		action->setCheckable(true);
		action->setChecked(index == m_currentGroup);
	};

	addGroup(tr("Everyone"), -1);
	for (int i = 0; i < m_groups.size(); ++i)
	{
		addGroup(QStringLiteral("%1 (%2)").arg(m_groups[i].name).arg(m_groups[i].computers.size()), i);
	}

	menu->addSeparator();
	menu->addAction(tr("New group from selected computers..."), this, [this]() { editGroups(true); })
		->setEnabled(m_master.selectedComputerControlInterfaces().isEmpty() == false);
	menu->addAction(tr("Create or edit groups..."), this, [this]() { editGroups(false); });
}



void Ribbon::setGroup(int index)
{
	m_currentGroup = index >= 0 && index < m_groups.size() ? index : -1;

	const auto active = m_currentGroup >= 0;
	m_groupButton->setText(active ? QStringLiteral("%1 (%2)").arg(m_groups[m_currentGroup].name).arg(m_groups[m_currentGroup].computers.size()) :
									tr("Everyone"));
	// make sure that nobody overlooks that only some computers are addressed
	m_groupButton->setStyleSheet(active ? QStringLiteral("QToolButton { background: palette(highlight); color: palette(highlighted-text); font-weight: bold; }") : QString{});

	m_master.setComputerFilter(active ? std::optional(m_groups[m_currentGroup].computers) : std::nullopt);

	reloadMenus();
	updateStates();
}



void Ribbon::editGroups(bool fromSelection)
{
	GroupDialog dialog(m_groups, m_master.allComputerControlInterfaces(), window());
	dialog.setCurrentGroup(m_currentGroup);

	if (fromSelection)
	{
		QSet<QUuid> computers;
		const auto selection = m_master.selectedComputerControlInterfaces();
		for (const auto& computer : selection)
		{
			computers.insert(computer->computer().networkObjectUid());
		}
		dialog.addGroup(computers);
	}

	if (dialog.exec() == QDialog::Accepted)
	{
		m_groups = dialog.groups();
		ComputerGroups::save(m_master.userConfig(), m_groups);
		setGroup(dialog.currentGroup());
	}
}
