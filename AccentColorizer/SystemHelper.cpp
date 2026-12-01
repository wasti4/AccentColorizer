#include "SystemHelper.h"

bool IsWindows11()
{
    OSVERSIONINFOEXW minimum{};
    minimum.dwOSVersionInfoSize = sizeof(minimum);
    minimum.dwMajorVersion = 10;
    minimum.dwBuildNumber = 22000;
    DWORDLONG condition = VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL);
    condition = VerSetConditionMask(condition, VER_BUILDNUMBER, VER_GREATER_EQUAL);
    return VerifyVersionInfoW(&minimum, VER_MAJORVERSION | VER_BUILDNUMBER, condition) != FALSE;
}

bool IsHighContrastActive()
{
    HIGHCONTRASTW contrast{};
    contrast.cbSize = sizeof(contrast);
    return !SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) ||
        (contrast.dwFlags & HCF_HIGHCONTRASTON) != 0;
}
