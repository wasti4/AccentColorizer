#include "ColorHelper.h"

#include <algorithm>
#include <cmath>

DWORD rgb2bgr(COLORREF color)
{
	return (color & 0xFF000000) | ((color & 0xFF0000) >> 16) | (color & 0x00FF00) | ((color & 0x0000FF) << 16);
}


// https://stackoverflow.com/a/6930407

hsv_t rgb2hsv(rgb_t in)
{
	hsv_t       out{};
	double      min, max, delta;

	min = in.r < in.g ? in.r : in.g;
	min = min < in.b ? min : in.b;

	max = in.r > in.g ? in.r : in.g;
	max = max > in.b ? max : in.b;

	out.v = max;                                // v
	delta = max - min;
	if (delta < 0.00001)
	{
		out.s = 0;
		out.h = 0; // undefined, maybe nan?
		return out;
	}
	if (max > 0.0) { // NOTE: if Max is == 0, this divide would cause a crash
		out.s = (delta / max);                  // s
	}
	else {
		// if max is 0, then r = g = b = 0              
		// s = 0, h is undefined
		out.s = 0.0;
		//out.h = NAN;                            // its now undefined
		return out;
	}
	if (in.r >= max)                           // > is bogus, just keeps compilor happy
		out.h = (in.g - in.b) / delta;        // between yellow & magenta
	else
		if (in.g >= max)
			out.h = 2.0 + (in.b - in.r) / delta;  // between cyan & yellow
		else
			out.h = 4.0 + (in.r - in.g) / delta;  // between magenta & cyan

	out.h *= 60.0;                              // degrees

	if (out.h < 0.0)
		out.h += 360.0;

	return out;
}

hsv_t ColorToHsv(COLORREF color)
{
    return rgb2hsv({
        static_cast<double>(GetRValue(color)),
        static_cast<double>(GetGValue(color)),
        static_cast<double>(GetBValue(color))
    });
}

rgb_t ApplyAccent(hsv_t source, const hsv_t& accent)
{
    source.h = accent.h;
    source.s *= accent.s;
    return hsv2rgb(source);
}

BYTE ToColorByte(double value)
{
    return static_cast<BYTE>(std::lround(std::clamp(value, 0.0, 255.0)));
}

COLORREF TintSystemColor(COLORREF color, const hsv_t& accent)
{
    const auto result = ApplyAccent(ColorToHsv(color), accent);
    return RGB(ToColorByte(result.r), ToColorByte(result.g), ToColorByte(result.b));
}

namespace
{
    double LinearChannel(BYTE channel)
    {
        const double normalized = channel / 255.0;
        return normalized <= 0.04045 ? normalized / 12.92 : std::pow((normalized + 0.055) / 1.055, 2.4);
    }

    double Luminance(COLORREF color)
    {
        return 0.2126 * LinearChannel(GetRValue(color)) +
            0.7152 * LinearChannel(GetGValue(color)) +
            0.0722 * LinearChannel(GetBValue(color));
    }

    double Contrast(double a, double b)
    {
        return ((std::max)(a, b) + 0.05) / ((std::min)(a, b) + 0.05);
    }
}

bool PreservesContrast(COLORREF candidate, COLORREF original, COLORREF pairedColor)
{
    const double pairedLuminance = Luminance(pairedColor);
    const double minimum = (std::min)(4.5, Contrast(Luminance(original), pairedLuminance));
    return Contrast(Luminance(candidate), pairedLuminance) >= minimum;
}

rgb_t hsv2rgb(hsv_t in)
{
	double      hh, p, q, t, ff;
	long        i;
	rgb_t       out;

	if (in.s <= 0.0) {       // < is bogus, just shuts up warnings
		out.r = in.v;
		out.g = in.v;
		out.b = in.v;
		return out;
	}
	hh = in.h;
	if (hh >= 360.0) hh = 0.0;
	hh /= 60.0;
	i = (long)hh;
	ff = hh - i;
	p = in.v * (1.0 - in.s);
	q = in.v * (1.0 - (in.s * ff));
	t = in.v * (1.0 - (in.s * (1.0 - ff)));

	switch (i) {
	case 0:
		out.r = in.v;
		out.g = t;
		out.b = p;
		break;
	case 1:
		out.r = q;
		out.g = in.v;
		out.b = p;
		break;
	case 2:
		out.r = p;
		out.g = in.v;
		out.b = t;
		break;

	case 3:
		out.r = p;
		out.g = q;
		out.b = in.v;
		break;
	case 4:
		out.r = t;
		out.g = p;
		out.b = in.v;
		break;
	case 5:
	default:
		out.r = in.v;
		out.g = p;
		out.b = q;
		break;
	}
	return out;
}
