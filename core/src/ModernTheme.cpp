// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QPalette>

#include "ModernTheme.h"

namespace {

struct Colors
{
	QString background;
	QString surface;
	QString text;
	QString muted;
	QString border;
	QString hover;
	QString accent;
	QString accentHover;
	QString accentSoft;
	QString accentText;
};

Colors lightColors()
{
	return {QStringLiteral("#f3f5f9"), QStringLiteral("#ffffff"), QStringLiteral("#1f2937"), QStringLiteral("#6b7280"),
			QStringLiteral("#d5dce6"), QStringLiteral("#e9eef7"), QStringLiteral("#2563eb"), QStringLiteral("#1d4fc4"),
			QStringLiteral("#dbe7ff"), QStringLiteral("#ffffff")};
}

Colors darkColors()
{
	return {QStringLiteral("#1b1e25"), QStringLiteral("#252a34"), QStringLiteral("#e6e9ef"), QStringLiteral("#99a3b3"),
			QStringLiteral("#3a4250"), QStringLiteral("#313846"), QStringLiteral("#6ea2ff"), QStringLiteral("#8db6ff"),
			QStringLiteral("#2b3c5f"), QStringLiteral("#10141c")};
}

const char* styleSheet = R"(
QToolBar { background: @surface; border: none; border-bottom: 1px solid @border; padding: 6px 8px; spacing: 4px; }
QToolBar::separator { background: @border; width: 1px; margin: 8px 6px; }
QToolBar::handle { image: none; width: 0px; }
QToolBar QToolButton { padding: 6px 10px; }
QToolButton { background: transparent; color: @text; border: 1px solid transparent; border-radius: 8px; padding: 4px 6px; }
QToolButton:hover { background: @hover; }
QToolButton:pressed { background: @accentSoft; }
QToolButton:checked { background: @accentSoft; border-color: @accent; color: @text; }
QToolButton:disabled { color: @muted; }
QToolButton::menu-indicator { subcontrol-origin: padding; subcontrol-position: bottom right; right: 1px; bottom: 1px; }
QStatusBar { background: @surface; border-top: 1px solid @border; padding: 3px; }
QStatusBar::item { border: none; }
QPushButton { background: @surface; color: @text; border: 1px solid @border; border-radius: 7px; padding: 6px 16px; }
QPushButton:hover { background: @hover; }
QPushButton:pressed { background: @accentSoft; }
QPushButton:default { background: @accent; color: @accentText; border-color: @accent; }
QPushButton:default:hover { background: @accentHover; }
QPushButton:disabled, QPushButton:default:disabled { background: @hover; color: @muted; border-color: @border; }
QLineEdit { background: @surface; color: @text; border: 1px solid @border; border-radius: 7px; padding: 5px 8px; }
QLineEdit:focus { border-color: @accent; }
QLineEdit:disabled { background: @hover; color: @muted; }
QAbstractSpinBox QLineEdit, QComboBox QLineEdit, QAbstractItemView QLineEdit { background: transparent; border: none; border-radius: 0px; padding: 0px; }
QMenu { background: @surface; color: @text; border: 1px solid @border; padding: 6px; }
QMenu::item { padding: 7px 26px 7px 10px; border-radius: 6px; }
QMenu::item:selected { background: @accentSoft; }
QMenu::item:disabled { color: @muted; }
QMenu::icon { padding-left: 8px; }
QMenu::separator { background: @border; height: 1px; margin: 5px 8px; }
QHeaderView::section { background: @background; color: @muted; border: none; border-bottom: 1px solid @border; padding: 7px 8px; font-weight: 600; }
QTreeView, QListView, QTableView, QPlainTextEdit, QTextEdit { border: 1px solid @border; border-radius: 8px; }
QComboBox QAbstractItemView { border-radius: 0px; }
QGroupBox { border: 1px solid @border; border-radius: 10px; margin-top: 11px; padding-top: 10px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 12px; padding: 0px 5px; }
QTabWidget::pane { border: 1px solid @border; border-radius: 8px; top: -1px; }
QTabBar::tab { background: transparent; color: @muted; padding: 8px 16px; border: none; border-bottom: 2px solid transparent; }
QTabBar::tab:hover { color: @text; }
QTabBar::tab:selected { color: @accent; border-bottom-color: @accent; }
QProgressBar { background: @hover; color: @text; border: none; border-radius: 6px; min-height: 12px; text-align: center; }
QProgressBar::chunk { background: @accent; border-radius: 6px; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 0px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0px; }
QScrollBar::handle { background: @border; border-radius: 4px; margin: 2px; }
QScrollBar::handle:hover { background: @muted; }
QScrollBar::handle:vertical { min-height: 28px; }
QScrollBar::handle:horizontal { min-width: 28px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QToolTip { background: @text; color: @surface; border: none; padding: 6px 8px; }
)";

}


void ModernTheme::apply(QApplication* app, bool dark)
{
	const auto colors = dark ? darkColors() : lightColors();

	auto palette = app->palette();
	palette.setColor(QPalette::Window, QColor(colors.background));
	palette.setColor(QPalette::WindowText, QColor(colors.text));
	palette.setColor(QPalette::Base, QColor(colors.surface));
	palette.setColor(QPalette::AlternateBase, QColor(colors.background));
	palette.setColor(QPalette::Text, QColor(colors.text));
	palette.setColor(QPalette::Button, QColor(colors.surface));
	palette.setColor(QPalette::ButtonText, QColor(colors.text));
	palette.setColor(QPalette::PlaceholderText, QColor(colors.muted));
	palette.setColor(QPalette::Highlight, QColor(colors.accent));
	palette.setColor(QPalette::HighlightedText, QColor(colors.accentText));
	palette.setColor(QPalette::Link, QColor(colors.accent));
	for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
	{
		palette.setColor(QPalette::Disabled, role, QColor(colors.muted));
	}
	app->setPalette(palette);

	auto style = QString::fromLatin1(styleSheet);

	// longer names first since they start with the shorter ones
	style.replace(QStringLiteral("@accentHover"), colors.accentHover);
	style.replace(QStringLiteral("@accentSoft"), colors.accentSoft);
	style.replace(QStringLiteral("@accentText"), colors.accentText);
	style.replace(QStringLiteral("@accent"), colors.accent);
	style.replace(QStringLiteral("@background"), colors.background);
	style.replace(QStringLiteral("@surface"), colors.surface);
	style.replace(QStringLiteral("@border"), colors.border);
	style.replace(QStringLiteral("@hover"), colors.hover);
	style.replace(QStringLiteral("@muted"), colors.muted);
	style.replace(QStringLiteral("@text"), colors.text);

	app->setStyleSheet(style);
}
