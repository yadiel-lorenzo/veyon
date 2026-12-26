// SPDX-License-Identifier: GPL-2.0-or-later

#include <QGuiApplication>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include "LockArt.h"


void LockArt::paint(QPainter& painter, const QRect& screen)
{
	painter.save();
	painter.setClipRect(screen);
	painter.setRenderHint(QPainter::Antialiasing);

	paintBackground(painter, screen);

	// the lock is drawn in a square of 500x500 units
	const auto unit = qMin(screen.height(), screen.width()) / 900.0;
	painter.save();
	painter.translate(screen.center().x(), screen.top() + screen.height() * 0.40);
	painter.scale(unit * 1.1, unit * 1.1);
	painter.translate(-250, -250);
	paintLock(painter);
	painter.restore();

	auto font = QGuiApplication::font();
#ifdef Q_OS_WIN
	font.setFamily(QStringLiteral("Segoe UI"));
#endif
	font.setPixelSize(qMax(20, qRound(58 * unit)));
	font.setWeight(QFont::Bold);
	painter.setFont(font);
	painter.setPen(Qt::white);
	const auto titleTop = screen.top() + screen.height() * 0.755;
	const QRectF titleRect(screen.left(), titleTop, screen.width(), 80 * unit);
	painter.drawText(titleRect, Qt::AlignCenter, title());

	font.setPixelSize(qMax(13, qRound(27 * unit)));
	font.setWeight(QFont::Normal);
	painter.setFont(font);
	painter.setPen(QColor(217, 214, 255));
	painter.drawText(QRectF(screen.left(), titleRect.bottom(), screen.width(), 56 * unit), Qt::AlignCenter, text());

	painter.restore();
}



void LockArt::paintBackground(QPainter& painter, const QRectF& rect)
{
	QLinearGradient base(rect.topLeft(), rect.bottomRight());
	base.setColorAt(0, QColor(36, 22, 99));
	base.setColorAt(0.6, QColor(20, 16, 51));
	base.setColorAt(1, QColor(13, 27, 69));
	painter.fillRect(rect, base);

	const auto glow = [&](qreal x, qreal y, qreal size, QColor color) {
		QRadialGradient gradient(rect.left() + rect.width() * x, rect.top() + rect.height() * y,
								 qMax(rect.width(), rect.height()) * size);
		gradient.setColorAt(0, color);
		color.setAlpha(color.alpha() * 2 / 5);
		gradient.setColorAt(0.45, color);
		color.setAlpha(0);
		gradient.setColorAt(1, color);
		painter.fillRect(rect, gradient);
	};
	glow(0.12, 0.08, 0.55, QColor(109, 59, 242, 180));
	glow(0.92, 0.96, 0.50, QColor(14, 165, 233, 170));
	glow(0.88, 0.06, 0.38, QColor(236, 72, 153, 120));
}



void LockArt::paintLock(QPainter& painter)
{
	const QPointF center(250, 250);

	QRadialGradient glow(center, 270);
	glow.setColorAt(0, QColor(139, 123, 255, 150));
	glow.setColorAt(1, QColor(139, 123, 255, 0));
	painter.setPen(Qt::NoPen);
	painter.setBrush(glow);
	painter.drawEllipse(center, 270, 270);

	// rings
	painter.setBrush(QColor(255, 255, 255, 16));
	painter.drawEllipse(center, 205, 205);
	painter.setBrush(QColor(255, 255, 255, 20));
	painter.drawEllipse(center, 165, 165);

	QPen dots(QColor(255, 255, 255, 80), 2.5, Qt::CustomDashLine, Qt::RoundCap);
	dots.setDashPattern({1, 5});
	painter.setPen(dots);
	painter.setBrush(Qt::NoBrush);
	painter.drawEllipse(center, 236, 236);

	const auto planet = [&](qreal angle, qreal size, const QColor& color) {
		painter.setPen(Qt::NoPen);
		painter.setBrush(color);
		painter.drawEllipse(center + 236 * QPointF(qCos(qDegreesToRadians(angle)), qSin(qDegreesToRadians(angle))), size, size);
	};
	planet(-62, 9, QColor(255, 122, 192));
	planet(152, 7, QColor(110, 231, 255));
	planet(28, 11, QColor(255, 212, 94));

	// shadow
	QRadialGradient shadow(QPointF(0, 0), 1);
	shadow.setColorAt(0, QColor(8, 5, 36, 150));
	shadow.setColorAt(1, QColor(8, 5, 36, 0));
	painter.save();
	painter.translate(250, 398);
	painter.scale(150, 24);
	painter.setBrush(shadow);
	painter.drawEllipse(QPointF(0, 0), 1, 1);
	painter.restore();

	// shackle
	QPainterPath shackle(QPointF(172, 230));
	shackle.lineTo(172, 184);
	shackle.arcTo(QRectF(172, 106, 156, 156), 180, -180);
	shackle.lineTo(328, 230);
	QLinearGradient metal(157, 0, 343, 0);
	metal.setColorAt(0, QColor(248, 250, 252));
	metal.setColorAt(0.45, QColor(176, 190, 216));
	metal.setColorAt(1, QColor(230, 236, 248));
	painter.setBrush(Qt::NoBrush);
	painter.setPen(QPen(metal, 30, Qt::SolidLine, Qt::FlatCap));
	painter.drawPath(shackle);

	// body
	const QRectF body(132, 208, 236, 184);
	QLinearGradient gold(body.topLeft(), body.bottomRight());
	gold.setColorAt(0, QColor(255, 226, 122));
	gold.setColorAt(0.5, QColor(255, 176, 46));
	gold.setColorAt(1, QColor(249, 115, 28));
	painter.setPen(Qt::NoPen);
	painter.setBrush(gold);
	painter.drawRoundedRect(body, 42, 42);

	QPainterPath outer;
	outer.addRoundedRect(body.adjusted(10, 10, -10, -10), 33, 33);
	QPainterPath inner;
	inner.addRoundedRect(body.adjusted(10, 24, -10, 20), 33, 33);
	painter.setBrush(QColor(255, 255, 255, 110));
	painter.drawPath(outer.subtracted(inner));

	// keyhole
	painter.setBrush(QColor(91, 36, 18));
	painter.drawEllipse(QPointF(250, 284), 25, 25);
	QPainterPath slot(QPointF(241, 290));
	slot.lineTo(259, 290);
	slot.lineTo(268, 350);
	slot.lineTo(232, 350);
	slot.closeSubpath();
	painter.setPen(QPen(QColor(91, 36, 18), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.drawPath(slot);

	painter.setPen(Qt::NoPen);
	painter.setBrush(Qt::white);
	paintStar(painter, {66, 112}, 24);
	paintStar(painter, {432, 146}, 17);
	paintStar(painter, {408, 414}, 14);
}



void LockArt::paintStar(QPainter& painter, QPointF center, qreal size)
{
	const auto waist = size * 0.18;
	QPainterPath star(center + QPointF(0, -size));
	star.quadTo(center + QPointF(waist, -waist), center + QPointF(size, 0));
	star.quadTo(center + QPointF(waist, waist), center + QPointF(0, size));
	star.quadTo(center + QPointF(-waist, waist), center + QPointF(-size, 0));
	star.quadTo(center + QPointF(-waist, -waist), center + QPointF(0, -size));
	painter.drawPath(star);
}



QString LockArt::title()
{
	return QLocale::system().language() == QLocale::Spanish ? QStringLiteral("Pantalla bloqueada")
															: QStringLiteral("Screen locked");
}



QString LockArt::text()
{
	return QLocale::system().language() == QLocale::Spanish ? QStringLiteral("Presta atención a tu maestro.")
															: QStringLiteral("Please pay attention to your teacher.");
}
