#include "SettingsHelper.h"

#include <string>

bool IsMenuColorizationEnabled()
{
    wchar_t windowsDirectory[MAX_PATH]{};
    const auto length = GetWindowsDirectoryW(windowsDirectory, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return false;

    const auto normalizerPath = std::wstring(windowsDirectory) + L"\\ContextMenuNormalizer.exe";
    return GetFileAttributesW(normalizerPath.c_str()) == INVALID_FILE_ATTRIBUTES &&
        GetLastError() == ERROR_FILE_NOT_FOUND;
}

bool IsProgressBarColorizationEnabled()
{
    DWORD value = 0;
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\AccentColorizer", L"ColorizeProgressBar",
        RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS && value != 0;
}
