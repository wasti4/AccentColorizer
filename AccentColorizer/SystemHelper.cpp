#include "SystemHelper.h"
#include <shellscalingapi.h>

#pragma comment(lib, "shcore.lib")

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

UINT GetPrimaryDisplayDpi()
{
    // A hidden window can retain its previous DPI when the display scale changes.
    const HMONITOR monitor = MonitorFromPoint({ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    DEVICE_SCALE_FACTOR scale{};
    if (SUCCEEDED(GetScaleFactorForMonitor(monitor, &scale)))
        return static_cast<UINT>(MulDiv(USER_DEFAULT_SCREEN_DPI, scale, 100));
    return GetDpiForSystem();
}

std::wstring ReadWindowsBuild()
{
    constexpr auto key = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
    wchar_t build[16]{};
    DWORD bytes = sizeof(build);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, key, L"CurrentBuildNumber", RRF_RT_REG_SZ,
        nullptr, build, &bytes) != ERROR_SUCCESS)
        return {};

    std::wstring version = build;
    DWORD revision = 0;
    bytes = sizeof(revision);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, key, L"UBR", RRF_RT_REG_DWORD,
        nullptr, &revision, &bytes) == ERROR_SUCCESS)
        version += L"." + std::to_wstring(revision);

    wchar_t release[32]{};
    bytes = sizeof(release);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, key, L"DisplayVersion", RRF_RT_REG_SZ,
        nullptr, release, &bytes) == ERROR_SUCCESS && release[0])
        version = std::wstring(release) + L" (build " + version + L")";
    return version;
}
