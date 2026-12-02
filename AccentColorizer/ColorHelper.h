#pragma once
#include "framework.h"

DWORD rgb2bgr(COLORREF rgb);

struct rgb_t
{
	double r, g, b;
};

struct hsv_t
{
	double h, s, v;
};

struct AccentPalettes
{
    hsv_t light;
    hsv_t dark;
};

hsv_t rgb2hsv(rgb_t in);
rgb_t hsv2rgb(hsv_t in);
hsv_t ColorToHsv(COLORREF color);
rgb_t ApplyAccent(hsv_t source, const hsv_t& accent);
BYTE ToColorByte(double value);
COLORREF TintSystemColor(COLORREF color, const hsv_t& accent);
bool PreservesContrast(COLORREF candidate, COLORREF original, COLORREF pairedColor);
COLORREF FitSelectionAccent(COLORREF accent, COLORREF original, COLORREF pairedColor);
AccentPalettes BuildAccentPalettes(COLORREF accent);
