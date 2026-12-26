// SPDX-License-Identifier: GPL-2.0-or-later

#include <QEvent>
#include <QHBoxLayout>
#include <QScreen>
#include <QTimer>
#include <QToolButton>

#include "Ribbon.h"
#include "ThemeIcons.h"
#include "TitleBarShortcuts.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <dwmapi.h>
#endif


TitleBarShortcuts::TitleBarShortcuts(Ribbon* ribbon, QWidget* window) :
	QWidget(window, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint | Qt::WindowDoesNotAcceptFocus),
	m_ribbon(ribbon),
	m_window(window)
{
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setAttribute(Qt::WA_AlwaysShowToolTips);
	setAttribute(Qt::WA_QuitOnClose, false);

	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(Spacing);

	// completely transparent parts would not receive clicks
	setStyleSheet(QStringLiteral(
		"QToolButton { border: 1px solid transparent; border-radius: 5px; padding: 0px; background: rgba(128, 128, 128, 3); }"
		"QToolButton:hover { background: rgba(128, 128, 128, 70); }"
		"QToolButton:pressed { background: rgba(128, 128, 128, 110); }"
		"QToolButton:checked { background: rgba(37, 99, 235, 70); border-color: rgb(37, 99, 235); }"));

	addShortcut(QStringLiteral("ScreenLock"), tr("Lock"), tr("Unlock"));
	addShortcut(QStringLiteral("Demo"), tr("Show my screen to the students"), tr("Stop showing my screen"));
	addShortcut(QStringLiteral("MuteSound"), tr("Mute computers"), tr("Turn sound on"));
	addShortcut(QStringLiteral("BlockInternet"), tr("Block Internet"), tr("Allow Internet"));

	connect(m_ribbon, &Ribbon::statesUpdated, this, [this]() {
		updateStates();
		updatePosition();
	});

	m_window->installEventFilter(this);
}



bool TitleBarShortcuts::eventFilter(QObject* object, QEvent* event)
{
	if (object == m_window)
	{
		switch (event->type())
		{
		case QEvent::Move:
		case QEvent::Resize:
			updatePosition();
			break;
		case QEvent::Show:
		case QEvent::Hide:
		case QEvent::WindowStateChange:
			// the frame of the window is updated afterwards
			QTimer::singleShot(0, this, &TitleBarShortcuts::updatePosition);
			break;
		default:
			break;
		}
	}

	return QWidget::eventFilter(object, event);
}



void TitleBarShortcuts::addShortcut(const QString& command, const QString& startText, const QString& stopText)
{
	const auto feature = m_ribbon->feature(command);
	if (feature.isValid() == false)
	{
		return;
	}

	auto button = new QToolButton(this);
	button->setIcon(ThemeIcons::featureIcon(feature));
	button->setCheckable(true);
	button->setFocusPolicy(Qt::NoFocus);
	button->setToolTip(startText);
	button->setAccessibleName(startText);
	connect(button, &QToolButton::clicked, this, [this, command]() {
		m_ribbon->toggle(command);
		updateStates();
	});

	layout()->addWidget(button);
	m_shortcuts.append({button, command, startText, stopText});
}



void TitleBarShortcuts::updateStates()
{
	for (const auto& shortcut : std::as_const(m_shortcuts))
	{
		const auto active = m_ribbon->isActive(shortcut.command);
		shortcut.button->setChecked(active);
		shortcut.button->setToolTip(active ? shortcut.stopText : shortcut.startText);
	}
}



void TitleBarShortcuts::updatePosition()
{
	const auto frame = m_window->frameGeometry();
	// the upper border of maximized windows is outside of the screen
	const auto top = std::max(frame.top(), m_window->screen()->availableGeometry().top());
	const auto titleHeight = m_window->geometry().top() - top;

	if (m_window->isVisible() == false || m_window->isMinimized() || m_window->isFullScreen() || titleHeight < MinimumButtonHeight)
	{
		hide();
		return;
	}

	auto right = frame.right() - 90;
#ifdef Q_OS_WIN
	RECT bounds{};
	if (SUCCEEDED(DwmGetWindowAttribute(reinterpret_cast<HWND>(m_window->winId()), DWMWA_CAPTION_BUTTON_BOUNDS, &bounds, sizeof(bounds))) &&
		bounds.right > bounds.left)
	{
		right = frame.left() + int(bounds.left / m_window->devicePixelRatioF());
	}
#endif

	const auto buttonHeight = std::clamp(titleHeight - 2, MinimumButtonHeight, MaximumButtonHeight);
	const QSize buttonSize{buttonHeight + 6, buttonHeight};
	for (const auto& shortcut : std::as_const(m_shortcuts))
	{
		shortcut.button->setFixedSize(buttonSize);
		shortcut.button->setIconSize(QSize(buttonHeight - 6, buttonHeight - 6));
	}

	const auto count = int(m_shortcuts.size());
	const auto width = count * buttonSize.width() + (count - 1) * Spacing;
	const auto left = right - Margin - width;
	if (count == 0 || left - frame.left() < MinimumTitleWidth)
	{
		hide();
		return;
	}

	setGeometry(left, top, width, titleHeight);
	if (isVisible() == false)
	{
		show();
	}
}
