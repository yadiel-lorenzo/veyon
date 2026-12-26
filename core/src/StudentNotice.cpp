// SPDX-License-Identifier: GPL-2.0-or-later

#include <QGridLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QTimer>

#include "StudentNotice.h"


StudentNotice::StudentNotice(const QIcon& icon, const QString& title, const QString& text, const QString& buttonText) :
	QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus | Qt::NoDropShadowWindowHint)
{
	setWindowTitle(title);
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setStyleSheet(QStringLiteral(
		"QLabel { color: #1f2937; background: transparent; }"
		"QPushButton { border: none; border-radius: 8px; padding: 9px 18px; font-weight: 600; }"
		"QPushButton#accept { color: white; background: #2563eb; }"
		"QPushButton#accept:hover { background: #1d4ed8; }"
		"QPushButton#later { color: #374151; background: #e5e7eb; }"
		"QPushButton#later:hover { background: #d1d5db; }"));

	auto iconLabel = new QLabel;
	iconLabel->setPixmap(icon.pixmap(IconSize, IconSize));

	auto titleLabel = new QLabel(title);
	auto titleFont = titleLabel->font();
	titleFont.setPointSize(13);
	titleFont.setBold(true);
	titleLabel->setFont(titleFont);

	auto textLabel = new QLabel(text);
	auto textFont = textLabel->font();
	textFont.setPointSize(10);
	textLabel->setFont(textFont);
	textLabel->setWordWrap(true);
	textLabel->setMinimumWidth(270);

	auto acceptButton = new QPushButton(buttonText);
	acceptButton->setObjectName(QStringLiteral("accept"));
	auto laterButton = new QPushButton(tr("Later"));
	laterButton->setObjectName(QStringLiteral("later"));

	connect(acceptButton, &QPushButton::clicked, this, [this]() {
		hide();
		Q_EMIT accepted();
	});
	connect(laterButton, &QPushButton::clicked, this, &QWidget::hide);

	auto buttons = new QHBoxLayout;
	buttons->setSpacing(8);
	buttons->addWidget(acceptButton);
	buttons->addWidget(laterButton);
	buttons->addStretch();

	auto layout = new QGridLayout(this);
	layout->setContentsMargins(Shadow + 20, Shadow + 18, Shadow + 22, Shadow + 18);
	layout->setHorizontalSpacing(16);
	layout->setVerticalSpacing(6);
	layout->addWidget(iconLabel, 0, 0, 2, 1, Qt::AlignTop);
	layout->addWidget(titleLabel, 0, 1);
	layout->addWidget(textLabel, 1, 1);
	layout->setRowMinimumHeight(2, 6);
	layout->addLayout(buttons, 3, 1);
}



void StudentNotice::showInCorner()
{
	adjustSize();

	const auto area = QGuiApplication::primaryScreen()->availableGeometry();
	move(area.right() - width() - 6, area.bottom() - height() - 6);
	show();
	raise();

	QTimer::singleShot(DisplayTime, this, &QWidget::hide);
}



void StudentNotice::paintEvent(QPaintEvent* event)
{
	Q_UNUSED(event)

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);

	for (int i = Shadow; i > 0; --i)
	{
		painter.setBrush(QColor(15, 23, 42, 5));
		painter.drawRoundedRect(QRectF(rect()).adjusted(Shadow - i, Shadow - i + 3, i - Shadow, i - Shadow + 3).intersected(rect()), 14 + i, 14 + i);
	}

	painter.setBrush(Qt::white);
	painter.setPen(QPen(QColor(15, 23, 42, 30), 1));
	painter.drawRoundedRect(QRectF(rect()).adjusted(Shadow, Shadow, -Shadow, -Shadow), 14, 14);
}
