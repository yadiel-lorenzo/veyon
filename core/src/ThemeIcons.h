// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QIcon>

#include "VeyonCore.h"

class Feature;

// Colorful pictures for the functions of Veyon and symbols which are drawn with the symbol font of
// Windows. Where the font is not available, there are no symbols.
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

	enum class Picture {
		Thumbnails,
		Monitor,
		MonitorEye,
		MonitorPointer,
		Padlock,
		Keyboard,
		Presentation,
		Whiteboard,
		Camera,
		Webcam,
		Globe,
		Printer,
		Speaker,
		Person,
		People,
		Clipboard,
		Exam,
		EditList,
		Folder,
		FolderFiles,
		Envelope,
		Apps,
		PowerOn,
		PowerOff,
		Restart,
		Refresh,
		Check,
		Customize,
		LifeRing,
		PaperPlane,
		Callout
	};

	// small sign on top of a picture
	enum class Badge {
		None,
		Check,
		Cross,
		Blocked,
		ArrowOut,
		ArrowIn,
		ArrowRight,
		Play,
		Stop
	};

	static bool isAvailable();
	static QIcon icon(char16_t glyph, Color color, bool crossedOut = false);
	static QIcon picture(Picture picture, Badge badge = Badge::None);
	static QIcon featureIcon(const Feature& feature);
};
