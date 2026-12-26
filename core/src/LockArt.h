// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QRect>
#include <QString>

class QPainter;

// Draws the picture which is shown on locked screens
class LockArt
{
public:
	static void paint(QPainter& painter, const QRect& screen);

private:
	static void paintBackground(QPainter& painter, const QRectF& rect);
	static void paintLock(QPainter& painter);
	static void paintStar(QPainter& painter, QPointF center, qreal size);

	static QString title();
	static QString text();
};
