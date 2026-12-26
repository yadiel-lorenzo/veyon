// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class QToolButton;
class Ribbon;

// Small buttons for the most important functions in the title bar of the main window, next to the
// button for minimizing. This is a separate window which follows the main window since the title bar
// belongs to the operating system.
class TitleBarShortcuts : public QWidget
{
	Q_OBJECT
public:
	TitleBarShortcuts(Ribbon* ribbon, QWidget* window);

protected:
	bool eventFilter(QObject* object, QEvent* event) override;

private:
	struct Shortcut
	{
		QToolButton* button;
		QString command;
		QString startText;
		QString stopText;
	};

	void addShortcut(const QString& command, const QString& startText, const QString& stopText);
	void updateStates();
	void updatePosition();

	static constexpr int Spacing = 4;
	static constexpr int Margin = 12;
	static constexpr int MinimumTitleWidth = 200;
	static constexpr int MinimumButtonHeight = 20;
	static constexpr int MaximumButtonHeight = 30;

	Ribbon* m_ribbon;
	QWidget* m_window;
	QList<Shortcut> m_shortcuts;
};
