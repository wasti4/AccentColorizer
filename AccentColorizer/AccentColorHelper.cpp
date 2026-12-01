#include "AccentColorHelper.h"
#include "ColorHelper.h"

bool ReadAccentColor(COLORREF& accent)
{
    DWORD argb = 0;
    BOOL opaque = FALSE;
    if (FAILED(DwmGetColorizationColor(&argb, &opaque)))
        return false;

    accent = rgb2bgr(argb) & 0x00ffffff;
    return true;
}
