// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "ThemeIcons.h"

class QPainter;

// Colorful pictures for the buttons, drawn on an area of 32x32 units
namespace ThemePictures {

void draw(QPainter& painter, ThemeIcons::Picture picture);
void drawBadge(QPainter& painter, ThemeIcons::Badge badge);

}
