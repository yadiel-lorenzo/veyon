// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFontDatabase>
#include <QGuiApplication>
#include <QHash>
#include <QPainter>
#include <QPixmap>

#include "Feature.h"
#include "ThemeIcons.h"

namespace {

struct FeatureIcon
{
	char16_t glyph;
	ThemeIcons::Color color;
	bool crossedOut = false;
};

QString symbolFont()
{
	static const auto font = []() -> QString {
		const auto families = QFontDatabase::families();
		for (const auto& family : {QStringLiteral("Segoe Fluent Icons"), QStringLiteral("Segoe MDL2 Assets")})
		{
			if (families.contains(family))
			{
				return family;
			}
		}
		return {};
	}();
	return font;
}

QColor colorValue(ThemeIcons::Color color)
{
	const auto dark = VeyonCore::useDarkMode();
	switch (color)
	{
	case ThemeIcons::Blue: return dark ? QColor(0x6e, 0xa2, 0xff) : QColor(0x25, 0x63, 0xeb);
	case ThemeIcons::Violet: return dark ? QColor(0xb0, 0x9a, 0xff) : QColor(0x7c, 0x3a, 0xed);
	case ThemeIcons::Orange: return dark ? QColor(0xff, 0xb0, 0x5c) : QColor(0xd9, 0x6a, 0x06);
	case ThemeIcons::Teal: return dark ? QColor(0x4f, 0xd1, 0xc5) : QColor(0x0d, 0x84, 0x7c);
	case ThemeIcons::Green: return dark ? QColor(0x6f, 0xd6, 0x8a) : QColor(0x1b, 0x8a, 0x3f);
	case ThemeIcons::Red: return dark ? QColor(0xff, 0x82, 0x82) : QColor(0xd6, 0x2b, 0x2b);
	case ThemeIcons::Gray: break;
	}
	return dark ? QColor(0xb4, 0xbd, 0xcc) : QColor(0x4b, 0x57, 0x69);
}

const QHash<QString, FeatureIcon>& featureIcons()
{
	static const QHash<QString, FeatureIcon> icons{
		{QStringLiteral("Monitoring"), {0xE8A9, ThemeIcons::Blue}},
		{QStringLiteral("Demo"), {0xE786, ThemeIcons::Blue}},
		{QStringLiteral("ScreenLock"), {0xE72E, ThemeIcons::Blue}},
		{QStringLiteral("InputDevicesLock"), {0xE765, ThemeIcons::Blue}},
		{QStringLiteral("InternetAccessControl"), {0xE774, ThemeIcons::Orange}},
		{QStringLiteral("BlockInternet"), {0xE774, ThemeIcons::Red, true}},
		{QStringLiteral("AllowInternet"), {0xE774, ThemeIcons::Green}},
		{QStringLiteral("CameraControl"), {0xE714, ThemeIcons::Orange}},
		{QStringLiteral("BlockCamera"), {0xE714, ThemeIcons::Red, true}},
		{QStringLiteral("AllowCamera"), {0xE714, ThemeIcons::Green}},
		{QStringLiteral("PrintingControl"), {0xE749, ThemeIcons::Orange}},
		{QStringLiteral("BlockPrinting"), {0xE749, ThemeIcons::Red, true}},
		{QStringLiteral("AllowPrinting"), {0xE749, ThemeIcons::Green}},
		{QStringLiteral("RemoteView"), {0xE7B3, ThemeIcons::Teal}},
		{QStringLiteral("RemoteControl"), {0xE962, ThemeIcons::Teal}},
		{QStringLiteral("ClassChat"), {0xE8BD, ThemeIcons::Violet}},
		{QStringLiteral("TextMessage"), {0xE789, ThemeIcons::Violet}},
		{QStringLiteral("StartApp"), {0xE7AC, ThemeIcons::Teal}},
		{QStringLiteral("OpenWebsite"), {0xE774, ThemeIcons::Teal}},
		{QStringLiteral("DistributeFiles"), {0xE898, ThemeIcons::Green}},
		{QStringLiteral("FileCollect"), {0xE896, ThemeIcons::Green}},
		{QStringLiteral("Screenshot"), {0xE722, ThemeIcons::Violet}},
		{QStringLiteral("PowerOn"), {0xE945, ThemeIcons::Green}},
		{QStringLiteral("Reboot"), {0xE72C, ThemeIcons::Orange}},
		{QStringLiteral("PowerDown"), {0xE7E8, ThemeIcons::Red}},
		{QStringLiteral("UserLogin"), {0xE77B, ThemeIcons::Gray}},
		{QStringLiteral("UserLogoff"), {0xE89B, ThemeIcons::Gray}},
	};
	return icons;
}

}


bool ThemeIcons::isAvailable()
{
	return symbolFont().isEmpty() == false;
}



QIcon ThemeIcons::icon(char16_t glyph, Color color, bool crossedOut)
{
	if (isAvailable() == false)
	{
		return {};
	}

	QIcon icon;
	for (const auto size : {16, 20, 24, 32, 48, 64, 96})
	{
		QPixmap pixmap(size, size);
		pixmap.fill(Qt::transparent);

		QPainter painter(&pixmap);
		painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
		painter.setPen(colorValue(color));

		QFont font(symbolFont());
		font.setPixelSize(size * 7 / 8);
		font.setStyleStrategy(QFont::PreferAntialias);
		painter.setFont(font);
		painter.drawText(pixmap.rect(), Qt::AlignCenter, QString(QChar(glyph)));

		if (crossedOut)
		{
			const QLineF line(size * 0.12, size * 0.12, size * 0.88, size * 0.88);
			const auto width = qMax(1.5, size / 14.0);

			// cut a gap into the symbol so that the line stands out
			painter.setCompositionMode(QPainter::CompositionMode_Clear);
			painter.setPen(QPen(Qt::black, width * 2.6, Qt::SolidLine, Qt::RoundCap));
			painter.drawLine(line);
			painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
			painter.setPen(QPen(colorValue(color), width, Qt::SolidLine, Qt::RoundCap));
			painter.drawLine(line);
		}

		painter.end();
		icon.addPixmap(pixmap);
	}

	return icon;
}



QIcon ThemeIcons::featureIcon(const Feature& feature)
{
	const auto it = featureIcons().constFind(feature.name());
	if (it != featureIcons().constEnd() && isAvailable())
	{
		return icon(it->glyph, it->color, it->crossedOut);
	}

	return feature.iconUrl().isEmpty() ? QIcon() : QIcon(feature.iconUrl());
}
