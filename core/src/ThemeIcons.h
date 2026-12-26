// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QIcon>

#include "VeyonCore.h"

class Feature;

// Uniform icons drawn with the symbol font of Windows. Where it is not available, the regular icons
// are used.
class VEYON_CORE_EXPORT ThemeIcons
{
public:
	enum Color {
		Blue,
		Violet,
		Orange,
		Teal,
		Green,
		Red,
		Gray
	};

	static bool isAvailable();
	static QIcon icon(char16_t glyph, Color color, bool crossedOut = false);
	static QIcon featureIcon(const Feature& feature);
};
