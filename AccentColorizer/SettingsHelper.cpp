#include "SettingsHelper.h"

#include <array>
#include <cwchar>
#include <string>

namespace
{
    constexpr auto runKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    constexpr auto startupValue = L"AccentColorizerWin11";
    // Windows limits Run entries to a 260-character command line.
    using StartupCommand = std::array<wchar_t, MAX_PATH + 1>;

    bool ReadExecutableCommand(StartupCommand& command)
    {
        const DWORD length = GetModuleFileNameW(nullptr, command.data() + 1, MAX_PATH);
        if (!length || length > MAX_PATH - 2)
            return false;
        command[0] = L'"';
        command[length + 1] = L'"';
        command[length + 2] = L'\0';
        return true;
    }
}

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

std::optional<bool> IsStartWithWindowsEnabled(HKEY profile)
{
    StartupCommand expected{};
    if (!ReadExecutableCommand(expected))
        return std::nullopt;

    StartupCommand registered{};
    DWORD size = sizeof(registered);
    const LSTATUS result = RegGetValueW(profile, runKey, startupValue, RRF_RT_REG_SZ, nullptr,
        registered.data(), &size);
    if (result == ERROR_SUCCESS)
        return CompareStringOrdinal(expected.data(), -1, registered.data(), -1, TRUE) == CSTR_EQUAL;
    if (result == ERROR_FILE_NOT_FOUND || result == ERROR_PATH_NOT_FOUND ||
        result == ERROR_MORE_DATA || result == ERROR_UNSUPPORTED_TYPE)
        return false;
    return std::nullopt;
}

bool SetStartWithWindows(bool enabled, HKEY profile)
{
    if (!enabled)
    {
        const LSTATUS result = RegDeleteKeyValueW(profile, runKey, startupValue);
        return result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND || result == ERROR_PATH_NOT_FOUND;
    }

    StartupCommand command{};
    if (!ReadExecutableCommand(command))
        return false;
    const auto bytes = static_cast<DWORD>((std::wcslen(command.data()) + 1) * sizeof(wchar_t));
    return RegSetKeyValueW(profile, runKey, startupValue, REG_SZ, command.data(), bytes) == ERROR_SUCCESS;
}
