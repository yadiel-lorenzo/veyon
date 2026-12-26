// SPDX-License-Identifier: GPL-2.0-or-later

#include <QPainter>
#include <QPainterPath>

#include "ThemePictures.h"

using Badge = ThemeIcons::Badge;
using Picture = ThemeIcons::Picture;

namespace {

const QColor Blue{0x2f, 0x80, 0xed};
const QColor DarkBlue{0x1b, 0x4f, 0xa8};
const QColor Sky{0x9b, 0xd4, 0xff};
const QColor Green{0x2e, 0xb8, 0x5c};
const QColor DarkGreen{0x1a, 0x7f, 0x3c};
const QColor Red{0xe5, 0x39, 0x35};
const QColor DarkRed{0xb0, 0x1f, 0x1f};
const QColor Orange{0xf7, 0x9a, 0x1f};
const QColor DarkOrange{0xc2, 0x66, 0x08};
const QColor Yellow{0xff, 0xcf, 0x4a};
const QColor Violet{0x8b, 0x5c, 0xf6};
const QColor DarkViolet{0x5b, 0x2f, 0xc4};
const QColor Slate{0x5b, 0x6b, 0x82};
const QColor DarkSlate{0x36, 0x42, 0x55};
const QColor Light{0xf3, 0xf6, 0xfb};
const QColor Silver{0xc9, 0xd3, 0xe0};
const QColor Skin{0xf6, 0xc9, 0xa0};

// fills a shape with a soft gradient and gives it a darker edge
void fill(QPainter& painter, const QPainterPath& path, const QColor& color, const QColor& edge)
{
	const auto bounds = path.boundingRect();
	QLinearGradient gradient(bounds.topLeft(), bounds.bottomLeft());
	gradient.setColorAt(0, color.lighter(118));
	gradient.setColorAt(1, color);
	painter.setPen(QPen(edge, 1.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.setBrush(gradient);
	painter.drawPath(path);
}

QPainterPath roundedRect(qreal x, qreal y, qreal width, qreal height, qreal radius)
{
	QPainterPath path;
	path.addRoundedRect(QRectF(x, y, width, height), radius, radius);
	return path;
}

QPainterPath ellipse(qreal x, qreal y, qreal radiusX, qreal radiusY)
{
	QPainterPath path;
	path.addEllipse(QPointF(x, y), radiusX, radiusY);
	return path;
}

QPainterPath polygon(const QPolygonF& points)
{
	QPainterPath path;
	path.addPolygon(points);
	path.closeSubpath();
	return path;
}

void line(QPainter& painter, const QPolygonF& points, const QColor& color, qreal width)
{
	painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.setBrush(Qt::NoBrush);
	painter.drawPolyline(points);
}

void drawMonitor(QPainter& painter, const QColor& screen)
{
	fill(painter, polygon({{12.5, 23}, {19.5, 23}, {21, 28}, {11, 28}}), Silver, Slate);
	fill(painter, roundedRect(2.5, 4, 27, 19.5, 2.2), DarkSlate, DarkSlate.darker(130));
	fill(painter, roundedRect(4.8, 6.3, 22.4, 14.9, 0.8), screen, screen.darker(130));
	line(painter, {{9.5, 28.2}, {22.5, 28.2}}, Slate, 1.8);
}

void drawThumbnails(QPainter& painter)
{
	drawMonitor(painter, Light);
	painter.setPen(Qt::NoPen);
	const QList<QColor> colors{Blue, Green, Orange, Violet, Red, Yellow};
	for (int i = 0; i < 6; ++i)
	{
		painter.setBrush(colors[i]);
		painter.drawRoundedRect(QRectF(6.4 + (i % 3) * 6.6, 7.9 + (i / 3) * 6.2, 5.8, 5.4), 0.6, 0.6);
	}
}

void drawPadlock(QPainter& painter)
{
	line(painter, {{10, 15}, {10, 11}}, Slate, 3.2);
	line(painter, {{22, 15}, {22, 11}}, Slate, 3.2);
	painter.drawArc(QRectF(10, 4.5, 12, 13), 0, 180 * 16);
	fill(painter, roundedRect(5.5, 14, 21, 15, 2.6), Orange, DarkOrange);
	fill(painter, ellipse(16, 20, 2.3, 2.3), DarkSlate, DarkSlate);
	line(painter, {{16, 21}, {16, 25}}, DarkSlate, 2.2);
}

void drawPresentation(QPainter& painter)
{
	line(painter, {{16, 21}, {9.5, 29.5}}, Slate, 1.8);
	line(painter, {{16, 21}, {22.5, 29.5}}, Slate, 1.8);
	fill(painter, roundedRect(3.5, 5, 25, 17, 1), Light, Slate);
	fill(painter, roundedRect(2, 3, 28, 3.4, 1.2), Slate, DarkSlate);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Blue);
	painter.drawRect(QRectF(7.5, 14, 3.6, 5));
	painter.setBrush(Green);
	painter.drawRect(QRectF(13.2, 11, 3.6, 8));
	painter.setBrush(Orange);
	painter.drawRect(QRectF(18.9, 8.8, 3.6, 10.2));
}

void drawWhiteboard(QPainter& painter)
{
	line(painter, {{8.5, 23}, {6.5, 29}}, Slate, 2);
	line(painter, {{23.5, 23}, {25.5, 29}}, Slate, 2);
	fill(painter, roundedRect(2.5, 4, 27, 19.5, 1.8), Silver, Slate);
	fill(painter, roundedRect(4.8, 6.3, 22.4, 14.9, 0.6), Qt::white, Silver);

	QPainterPath curve;
	curve.moveTo(7.5, 16.5);
	curve.cubicTo(9.5, 8, 12.5, 8, 13, 13);
	curve.cubicTo(13.4, 18, 16, 18, 18, 12);
	painter.setPen(QPen(Blue, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.setBrush(Qt::NoBrush);
	painter.drawPath(curve);

	painter.save();
	painter.translate(23.4, 13.6);
	painter.rotate(35);
	fill(painter, polygon({{-1.2, 5.4}, {1.2, 5.4}, {0, 8.6}}), DarkSlate, DarkSlate);
	fill(painter, roundedRect(-2.4, -10, 4.8, 15.6, 1.4), Red, DarkRed);
	fill(painter, roundedRect(-2.4, -10, 4.8, 5.4, 1.4), DarkSlate, Qt::black);
	painter.restore();
}

void drawEye(QPainter& painter)
{
	QPainterPath eye;
	eye.moveTo(8, 14);
	eye.quadTo(16, 6.2, 24, 14);
	eye.quadTo(16, 21.8, 8, 14);
	fill(painter, eye, Qt::white, DarkSlate);
	fill(painter, ellipse(16, 14, 3, 3), Blue, DarkBlue);
	fill(painter, ellipse(16, 14, 1, 1), Qt::black, Qt::black);
}

void drawPointer(QPainter& painter)
{
	fill(painter, polygon({{14, 9.5}, {14, 27}, {18, 23.4}, {20.6, 29.4}, {24, 27.9}, {21.4, 22.1}, {26.8, 21.6}}), Qt::white, DarkSlate);
}

void drawCamera(QPainter& painter)
{
	fill(painter, roundedRect(10.5, 5, 11, 6, 1.8), Slate, DarkSlate);
	fill(painter, roundedRect(2.5, 8.5, 27, 18.5, 3), Slate, DarkSlate);
	fill(painter, ellipse(16, 17.6, 7, 7), Light, DarkSlate);
	fill(painter, ellipse(16, 17.6, 4.8, 4.8), Blue, DarkBlue);
	fill(painter, ellipse(14.4, 16, 1.2, 1.2), Qt::white, Qt::white);
	fill(painter, ellipse(25.6, 12.2, 1.1, 1.1), Yellow, DarkOrange);
}

void drawWebcam(QPainter& painter)
{
	fill(painter, polygon({{12, 22}, {20, 22}, {24.5, 28.5}, {7.5, 28.5}}), Slate, DarkSlate);
	fill(painter, ellipse(16, 13.5, 10.5, 10.5), Silver, Slate);
	fill(painter, ellipse(16, 13.5, 6.6, 6.6), DarkSlate, Qt::black);
	fill(painter, ellipse(16, 13.5, 3.8, 3.8), Blue, DarkBlue);
	fill(painter, ellipse(14.6, 12, 1.1, 1.1), Qt::white, Qt::white);
}

void drawGlobe(QPainter& painter)
{
	const auto globe = ellipse(16, 16, 13, 13);
	fill(painter, globe, Blue, DarkBlue);

	painter.save();
	painter.setClipPath(globe);
	QPainterPath land;
	land.addPolygon({{5, 8}, {10, 4}, {15, 5}, {16, 8.5}, {12.5, 11}, {13, 14}, {9.5, 15}, {5.5, 14}});
	land.closeSubpath();
	land.addPolygon({{12, 17}, {17, 17.5}, {18.5, 21}, {15.5, 24.5}, {14.5, 28}, {12, 25.5}, {10.5, 20}});
	land.closeSubpath();
	land.addPolygon({{20, 8}, {25, 7}, {29, 12}, {28.5, 19}, {25, 23}, {22, 20}, {22.5, 15}, {19.5, 12.5}});
	land.closeSubpath();
	painter.setPen(QPen(DarkGreen, 0.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	painter.setBrush(Green);
	painter.drawPath(land);
	painter.restore();

	painter.setPen(QPen(DarkBlue, 1.1));
	painter.setBrush(Qt::NoBrush);
	painter.drawPath(globe);
}

void drawPrinter(QPainter& painter)
{
	fill(painter, roundedRect(8.5, 3.5, 15, 10, 0.8), Qt::white, Slate);
	fill(painter, roundedRect(2.5, 11, 27, 12.5, 2.4), Slate, DarkSlate);
	fill(painter, ellipse(25.6, 14.6, 1.2, 1.2), Green, DarkGreen);
	fill(painter, roundedRect(8.5, 18, 15, 10.5, 0.8), Qt::white, Slate);
	line(painter, {{11.3, 21.6}, {20.7, 21.6}}, Blue, 1.5);
	line(painter, {{11.3, 25}, {17.7, 25}}, Blue, 1.5);
}

void drawSpeaker(QPainter& painter)
{
	fill(painter, roundedRect(3, 11, 7, 10, 1.2), DarkSlate, DarkSlate.darker(130));
	fill(painter, polygon({{9.5, 11.2}, {17, 5}, {17, 27}, {9.5, 20.8}}), Slate, DarkSlate);
	painter.setPen(QPen(Orange, 2.4, Qt::SolidLine, Qt::RoundCap));
	painter.setBrush(Qt::NoBrush);
	painter.drawArc(QRectF(13.5, 10.5, 11, 11), -50 * 16, 100 * 16);
	painter.drawArc(QRectF(9.5, 5.5, 21, 21), -48 * 16, 96 * 16);
}

void drawPerson(QPainter& painter, const QColor& color)
{
	QPainterPath body;
	body.moveTo(4.5, 29);
	body.cubicTo(4.5, 20.5, 9, 18, 16, 18);
	body.cubicTo(23, 18, 27.5, 20.5, 27.5, 29);
	body.closeSubpath();
	fill(painter, body, color, color.darker(145));
	fill(painter, ellipse(16, 10.5, 6.6, 7.4), Skin, QColor(0xb8, 0x7d, 0x4b));

	QPainterPath hair;
	hair.moveTo(9.2, 10.5);
	hair.cubicTo(8.5, 0.8, 23.5, 0.8, 22.8, 10.5);
	hair.cubicTo(20.5, 9.2, 19, 7.4, 18.2, 6.2);
	hair.cubicTo(16, 8.4, 12, 9, 9.2, 10.5);
	fill(painter, hair, QColor(0x6b, 0x42, 0x26), QColor(0x45, 0x29, 0x15));
}

void drawPeople(QPainter& painter)
{
	painter.save();
	painter.translate(11.5, 1);
	painter.scale(0.64, 0.64);
	drawPerson(painter, Orange);
	painter.restore();
	painter.save();
	painter.translate(-0.5, 5.5);
	painter.scale(0.82, 0.82);
	drawPerson(painter, Blue);
	painter.restore();
}

void drawClipboard(QPainter& painter)
{
	fill(painter, roundedRect(5, 4.5, 22, 25, 2.2), QColor(0xb9, 0x7a, 0x45), QColor(0x80, 0x4e, 0x26));
	fill(painter, roundedRect(7.8, 7.8, 16.4, 19, 0.6), Qt::white, Silver);
	fill(painter, roundedRect(11, 2.5, 10, 5, 1.4), Silver, Slate);
	for (int i = 0; i < 3; ++i)
	{
		const auto y = 12.5 + i * 5;
		line(painter, {{10, y}, {11.3, y + 1.4}, {13.4, y - 1.4}}, Green, 1.5);
		line(painter, {{15.8, y}, {21.8, y}}, Slate, 1.5);
	}
}

void drawExam(QPainter& painter)
{
	fill(painter, roundedRect(4, 2.5, 20, 27, 1.4), Qt::white, Slate);
	for (int i = 0; i < 4; ++i)
	{
		const auto y = 8 + i * 5.2;
		painter.setPen(QPen(DarkViolet, 1.2));
		painter.setBrush(i == 1 ? Violet : Qt::white);
		painter.drawEllipse(QPointF(8.4, y), 1.7, 1.7);
		line(painter, {{12.4, y}, {20.5, y}}, Silver.darker(125), 1.6);
	}
}

void drawPencil(QPainter& painter)
{
	painter.save();
	painter.translate(21.5, 17.5);
	painter.rotate(45);
	fill(painter, roundedRect(-2.6, -13, 5.2, 4, 1.2), QColor(0xf4, 0x8f, 0xa5), QColor(0xb9, 0x4d, 0x67));
	fill(painter, roundedRect(-2.6, -9.6, 5.2, 16, 0.2), Yellow, DarkOrange);
	fill(painter, polygon({{-2.6, 6.4}, {2.6, 6.4}, {0, 12}}), Skin, DarkOrange);
	fill(painter, polygon({{-0.9, 10.2}, {0.9, 10.2}, {0, 12.2}}), DarkSlate, DarkSlate);
	painter.restore();
}

void drawList(QPainter& painter)
{
	fill(painter, roundedRect(3, 3, 21, 26, 1.6), Qt::white, Slate);
	for (int i = 0; i < 4; ++i)
	{
		const auto y = 8.5 + i * 5;
		fill(painter, ellipse(7, y, 1.2, 1.2), i % 2 ? Orange : Blue, i % 2 ? DarkOrange : DarkBlue);
		line(painter, {{10.5, y}, {20, y}}, Silver.darker(125), 1.6);
	}
}

void drawFolder(QPainter& painter, bool withPaper)
{
	fill(painter, polygon({{2.5, 7}, {4, 5.5}, {11.5, 5.5}, {14, 8.5}, {28, 8.5}, {29.5, 10}, {29.5, 26.5}, {2.5, 26.5}}), Orange, DarkOrange);
	if (withPaper)
	{
		fill(painter, roundedRect(7, 4, 17, 17, 0.8), Qt::white, Slate);
		line(painter, {{10, 8}, {21, 8}}, Blue, 1.4);
		line(painter, {{10, 11}, {18, 11}}, Blue, 1.4);
	}
	fill(painter, roundedRect(2.5, 13, 27, 14.5, 1.8), Yellow, DarkOrange);
}

void drawEnvelope(QPainter& painter)
{
	fill(painter, roundedRect(2.5, 7, 27, 19, 1.8), Light, Slate);
	fill(painter, polygon({{3.4, 7.6}, {28.6, 7.6}, {16, 18.6}}), Yellow, DarkOrange);
}

void drawApps(QPainter& painter)
{
	fill(painter, roundedRect(2.5, 4, 27, 24, 2.4), Light, Slate);
	fill(painter, roundedRect(2.5, 4, 27, 5.4, 2.2), Blue, DarkBlue);
	painter.setPen(Qt::NoPen);
	const QList<QColor> colors{Red, Green, Orange, Violet, Sky.darker(120), Yellow};
	for (int i = 0; i < 6; ++i)
	{
		painter.setBrush(colors[i]);
		painter.drawRoundedRect(QRectF(5.8 + (i % 3) * 7.2, 12 + (i / 3) * 7.2, 5.8, 5.8), 1.2, 1.2);
	}
}

void drawPower(QPainter& painter, const QColor& color)
{
	fill(painter, ellipse(16, 16, 13, 13), color, color.darker(145));
	painter.setPen(QPen(Qt::white, 2.8, Qt::SolidLine, Qt::RoundCap));
	painter.setBrush(Qt::NoBrush);
	painter.drawArc(QRectF(9.4, 9.8, 13.2, 13.2), 125 * 16, 290 * 16);
	painter.drawLine(QPointF(16, 7.6), QPointF(16, 15.4));
}

void drawArrowCircle(QPainter& painter, const QColor& color)
{
	fill(painter, ellipse(16, 16, 13, 13), color, color.darker(145));
	painter.setPen(QPen(Qt::white, 2.8, Qt::SolidLine, Qt::RoundCap));
	painter.setBrush(Qt::NoBrush);
	painter.drawArc(QRectF(9.4, 9.4, 13.2, 13.2), 50 * 16, 280 * 16);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Qt::white);
	painter.drawPolygon(QPolygonF{{23.9, 6.6}, {23.9, 14.2}, {16.8, 13.2}});
}

void drawCheck(QPainter& painter)
{
	fill(painter, ellipse(16, 16, 13, 13), Green, DarkGreen);
	line(painter, {{9.8, 16.6}, {14.2, 21}, {22.4, 11.6}}, Qt::white, 3.4);
}

void drawKeyboard(QPainter& painter)
{
	fill(painter, roundedRect(2, 9, 28, 15, 2.2), Slate, DarkSlate);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Qt::white);
	for (int row = 0; row < 2; ++row)
	{
		for (int i = 0; i < 6; ++i)
		{
			painter.drawRoundedRect(QRectF(4.6 + i * 3.9, 11.6 + row * 3.7, 2.7, 2.5), 0.5, 0.5);
		}
	}
	painter.drawRoundedRect(QRectF(9, 19.2, 14, 2.4), 0.6, 0.6);
}

void drawPalette(QPainter& painter)
{
	drawApps(painter);
	drawPencil(painter);
}

void drawLifeRing(QPainter& painter)
{
	const QRectF outer(2.5, 2.5, 27, 27);
	QPainterPath ring;
	ring.addEllipse(outer);
	ring.addEllipse(QPointF(16, 16), 5.6, 5.6);

	painter.save();
	painter.setClipPath(ring);
	painter.fillRect(outer, Qt::white);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Red);
	for (int i = 0; i < 4; ++i)
	{
		painter.drawPie(outer, (22 + i * 90) * 16, 46 * 16);
	}
	painter.restore();
	painter.setPen(QPen(DarkRed, 1.3));
	painter.setBrush(Qt::NoBrush);
	painter.drawPath(ring);
}

void drawPaperPlane(QPainter& painter)
{
	painter.setPen(Qt::NoPen);
	painter.setBrush(Blue.lighter(112));
	painter.drawPolygon(QPolygonF{{30, 2.7}, {2, 14}, {11.2, 18.1}});
	painter.drawPolygon(QPolygonF{{30, 2.7}, {14.4, 19.5}, {23, 27.3}});
	painter.setBrush(DarkBlue);
	painter.drawPolygon(QPolygonF{{30, 2.7}, {11.2, 18.1}, {11.9, 28.7}, {16.4, 21.3}, {14.4, 19.5}});
}

void drawCallout(QPainter& painter)
{
	const auto body = roundedRect(2, 4, 28, 18.6, 5.3).united(polygon({{7.3, 20}, {7.3, 29.3}, {16.6, 21.3}}));
	fill(painter, body, Violet, DarkViolet);
	painter.setPen(Qt::NoPen);
	painter.setBrush(Qt::white);
	for (const auto x : {10.0, 16.0, 22.0})
	{
		painter.drawEllipse(QPointF(x, 13.3), 1.9, 1.9);
	}
}

}


void ThemePictures::draw(QPainter& painter, Picture picture)
{
	switch (picture)
	{
	case Picture::Thumbnails: drawThumbnails(painter); break;
	case Picture::Monitor: drawMonitor(painter, Blue); break;
	case Picture::Padlock: drawPadlock(painter); break;
	case Picture::Keyboard: drawKeyboard(painter); break;
	case Picture::Presentation: drawPresentation(painter); break;
	case Picture::Whiteboard: drawWhiteboard(painter); break;
	case Picture::MonitorEye:
		drawMonitor(painter, Sky);
		drawEye(painter);
		break;
	case Picture::MonitorPointer:
		drawMonitor(painter, Blue);
		drawPointer(painter);
		break;
	case Picture::Camera: drawCamera(painter); break;
	case Picture::Webcam: drawWebcam(painter); break;
	case Picture::Globe: drawGlobe(painter); break;
	case Picture::Printer: drawPrinter(painter); break;
	case Picture::Speaker: drawSpeaker(painter); break;
	case Picture::Person: drawPerson(painter, Blue); break;
	case Picture::People: drawPeople(painter); break;
	case Picture::Clipboard: drawClipboard(painter); break;
	case Picture::Exam: drawExam(painter); break;
	case Picture::EditList:
		drawList(painter);
		drawPencil(painter);
		break;
	case Picture::Folder: drawFolder(painter, false); break;
	case Picture::FolderFiles: drawFolder(painter, true); break;
	case Picture::Envelope: drawEnvelope(painter); break;
	case Picture::Apps: drawApps(painter); break;
	case Picture::PowerOn: drawPower(painter, Green); break;
	case Picture::PowerOff: drawPower(painter, Red); break;
	case Picture::Restart: drawArrowCircle(painter, Orange); break;
	case Picture::Refresh: drawArrowCircle(painter, Blue); break;
	case Picture::Check: drawCheck(painter); break;
	case Picture::Customize: drawPalette(painter); break;
	case Picture::LifeRing: drawLifeRing(painter); break;
	case Picture::PaperPlane: drawPaperPlane(painter); break;
	case Picture::Callout: drawCallout(painter); break;
	}
}



// small sign in the lower right corner
void ThemePictures::drawBadge(QPainter& painter, Badge badge)
{
	if (badge == Badge::None)
	{
		return;
	}

	const QPointF center(23.6, 23.6);
	const auto circle = [&](const QColor& color) {
		painter.setPen(QPen(Qt::white, 1.4));
		painter.setBrush(color);
		painter.drawEllipse(center, 7.6, 7.6);
	};

	switch (badge)
	{
	case Badge::Check:
		circle(DarkGreen.lighter(115));
		line(painter, {{20, 23.9}, {22.6, 26.5}, {27.3, 21}}, Qt::white, 2.4);
		break;
	case Badge::Cross:
		circle(Red);
		line(painter, {{20.8, 20.8}, {26.4, 26.4}}, Qt::white, 2.4);
		line(painter, {{26.4, 20.8}, {20.8, 26.4}}, Qt::white, 2.4);
		break;
	case Badge::Blocked:
		circle(Red);
		line(painter, {{19.6, 23.6}, {27.6, 23.6}}, Qt::white, 3);
		break;
	case Badge::ArrowOut:
		circle(Green);
		line(painter, {{23.6, 27.8}, {23.6, 20}}, Qt::white, 2.3);
		line(painter, {{20.3, 22.8}, {23.6, 19.4}, {26.9, 22.8}}, Qt::white, 2.3);
		break;
	case Badge::ArrowIn:
		circle(Blue);
		line(painter, {{23.6, 19.4}, {23.6, 27.2}}, Qt::white, 2.3);
		line(painter, {{20.3, 24.4}, {23.6, 27.8}, {26.9, 24.4}}, Qt::white, 2.3);
		break;
	case Badge::ArrowRight:
		circle(Orange);
		line(painter, {{19.4, 23.6}, {27.2, 23.6}}, Qt::white, 2.3);
		line(painter, {{24.4, 20.3}, {27.8, 23.6}, {24.4, 26.9}}, Qt::white, 2.3);
		break;
	case Badge::Play:
		circle(Green);
		painter.setPen(Qt::NoPen);
		painter.setBrush(Qt::white);
		painter.drawPolygon(QPolygonF{{21.4, 19.6}, {21.4, 27.6}, {28, 23.6}});
		break;
	case Badge::Stop:
		circle(Red);
		painter.setPen(Qt::NoPen);
		painter.setBrush(Qt::white);
		painter.drawRoundedRect(QRectF(20.6, 20.6, 6, 6), 0.8, 0.8);
		break;
	case Badge::None:
		break;
	}
}
