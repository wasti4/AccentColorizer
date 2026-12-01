#include "AccentColorHelper.h"
#include "BitmapHelper.h"
#include "CommandOptions.h"
#include "SettingsHelper.h"
#include "StyleModifier.h"
#include "SysColorsModifier.h"
#include "SystemHelper.h"

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <memory>
#include <utility>

namespace
{
    constexpr wchar_t title[] = L"AccentColorizer for Windows 11";
    constexpr wchar_t windowClass[] = L"AccentColorizerWin11";
    constexpr wchar_t instanceMutex[] = L"ACCENTCOLORIZER";
    constexpr UINT trayMessage = WM_APP + 1;
    constexpr UINT restoreMessage = WM_APP + 2;
    constexpr UINT_PTR updateTimer = 1;
    constexpr UINT pauseItem = 100;
    constexpr UINT progressItem = 101;
    constexpr UINT restoreItem = 102;

    constexpr char usage[] =
        "AccentColorizer for Windows 11\n"
        "  (no arguments)  Follow the system accent and keep restore available in the tray.\n"
        "  --apply-once    Apply once and keep restore available in the tray.\n"
        "  --progress      Also tint normal and partial classic Win32 progress fills.\n"
        "  --restore       Restore the running instance's colors and close it.\n"
        "  --check         Report available theme resources without applying color.\n"
        "  --help          Show these options.\n";

    void WriteText(const char* text, DWORD stream = STD_OUTPUT_HANDLE)
    {
        HANDLE output = GetStdHandle(stream);
        if ((!output || output == INVALID_HANDLE_VALUE) && AttachConsole(ATTACH_PARENT_PROCESS))
            output = GetStdHandle(stream);

        if (output && output != INVALID_HANDLE_VALUE)
        {
            DWORD written = 0;
            WriteFile(output, text, static_cast<DWORD>(std::strlen(text)), &written, nullptr);
        }
    }

    struct SessionColors
    {
        BitmapEdits bitmaps;
        SystemColorEdits system;
        bool menus;
        bool progress;

        SessionColors(bool useMenus, bool useProgress) : menus(useMenus), progress(useProgress) {}

        bool Apply()
        {
            COLORREF accent = 0;
            if (!ReadAccentColor(accent))
                return false;
            const auto palette = ColorToHsv(accent);
            const auto styles = BuildAccentPalettes(accent);
            const auto targets = FindStyleBitmaps(menus, progress);

            std::unordered_set<HBITMAP> available;
            available.reserve(targets.classic.size() + targets.dark.size() + targets.progress.size());
            const auto before = bitmaps.WriteCount();
            bool success = true;
            const auto apply = [&](const auto& group, const hsv_t& color, PixelTint tint)
            {
                for (const auto bitmap : group)
                {
                    if (available.insert(bitmap).second && !bitmaps.Apply(bitmap, color, tint))
                        success = false;
                }
            };
            apply(targets.progress, palette, PixelTint::ProgressAccent);
            apply(targets.classic, styles.light, PixelTint::ThemeAccent);
            apply(targets.dark, styles.dark, PixelTint::DarkThemeAccent);
            bitmaps.DiscardExpired(available);

            bool notified = false;
            const bool systemApplied = system.Apply(palette, &notified);
            if (!notified && bitmaps.WriteCount() != before)
                SendNotifyMessageW(HWND_BROADCAST, WM_SYSCOLORCHANGE, 0, 0);
            return systemApplied && success;
        }

        bool Restore()
        {
            const auto before = bitmaps.WriteCount();
            const auto targets = FindStyleBitmaps(menus, true);
            const bool bitmapsRestored = bitmaps.RestoreAll(targets.All());
            bool notified = false;
            const bool systemRestored = system.Restore(&notified);
            if (!notified && bitmaps.WriteCount() != before)
                SendNotifyMessageW(HWND_BROADCAST, WM_SYSCOLORCHANGE, 0, 0);
            return systemRestored && bitmapsRestored;
        }
    };

    struct AppState
    {
        SessionColors colors;
        bool follow;
        bool paused = false;
        bool sessionNotifications = false;
        bool updating = false;
        bool closing = false;
        UINT taskbarCreated = 0;
        LPCWSTR status = L"Ready";

        AppState(bool progress, bool followAccent)
            : colors(IsMenuColorizationEnabled(), progress), follow(followAccent) {}
    };

    bool SetTrayIcon(HWND window, DWORD action, LPCWSTR status = nullptr)
    {
        NOTIFYICONDATAW icon{};
        icon.cbSize = sizeof(icon);
        icon.hWnd = window;
        icon.uID = 1;
        if (action == NIM_ADD)
        {
            icon.uFlags = NIF_ICON | NIF_MESSAGE;
            icon.uCallbackMessage = trayMessage;
            icon.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        }
        if (status)
        {
            icon.uFlags |= NIF_TIP;
            swprintf_s(icon.szTip, ARRAYSIZE(icon.szTip), L"AccentColorizer\n%ls", status);
        }
        return Shell_NotifyIconW(action, &icon) != FALSE;
    }

    bool TryUpdate(HWND window, AppState& app, bool restore) noexcept
    {
        if (std::exchange(app.updating, true))
            return false;
        bool success = false;
        const bool contrast = IsHighContrastActive();
        const bool themed = IsThemeActive() != FALSE;
        const bool shouldRestore = restore || contrast || !themed;
        try
        {
            success = shouldRestore ? app.colors.Restore() : app.colors.Apply();
        }
        catch (...)
        {
        }
        if (!success)
            app.status = shouldRestore ? L"Restore incomplete" : L"Apply failed";
        else if (contrast)
            app.status = L"Paused for a contrast theme";
        else if (!themed)
            app.status = L"Waiting for a visual theme";
        else if (restore)
            app.status = L"Paused / colors restored";
        else
            app.status = L"Accent applied";
        SetTrayIcon(window, NIM_MODIFY, app.status);
        app.updating = false;
        return success;
    }

    bool RestoreAndClose(HWND window, AppState& app)
    {
        if (app.closing)
            return false;
        app.closing = true;
        app.paused = true;
        KillTimer(window, updateTimer);
        if (!TryUpdate(window, app, true))
        {
            app.closing = false;
            return false;
        }
        DestroyWindow(window);
        return true;
    }

    void ShowTrayMenu(HWND window, const AppState& app)
    {
        const HMENU menu = CreatePopupMenu();
        if (!menu)
            return;
        AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, app.status);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, pauseItem, app.paused ? L"Resume colorization" : L"Pause and restore colors");
        AppendMenuW(menu, MF_STRING | (app.colors.progress ? MF_CHECKED : MF_UNCHECKED), progressItem,
            L"Color classic progress bars");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, restoreItem, L"Restore colors and exit");
        POINT position{};
        UINT command = 0;
        if (GetCursorPos(&position))
        {
            SetForegroundWindow(window);
            command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                position.x, position.y, 0, window, nullptr);
            PostMessageW(window, WM_NULL, 0, 0);
        }
        DestroyMenu(menu);
        if (command)
            SendMessageW(window, WM_COMMAND, command, 0);
    }

    LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == WM_NCCREATE)
        {
            const auto creation = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
        }
        const auto app = reinterpret_cast<AppState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (!app)
            return DefWindowProcW(window, message, wParam, lParam);

        switch (message)
        {
        case WM_DESTROY:
            if (app->sessionNotifications)
                WTSUnRegisterSessionNotification(window);
            SetTrayIcon(window, NIM_DELETE);
            PostQuitMessage(0);
            return 0;
        case WM_CLOSE:
            if (app->updating)
            {
                PostMessageW(window, WM_CLOSE, 0, 0);
                return 0;
            }
            if (!RestoreAndClose(window, *app))
                MessageBoxW(nullptr, L"Some colors could not be restored. Try again, or sign out to reset the session.",
                    title, MB_OK | MB_ICONWARNING);
            return 0;
        case restoreMessage:
            if (app->updating)
                return 2;
            return RestoreAndClose(window, *app) ? 1 : 0;
        case trayMessage:
            if (!app->closing && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONDBLCLK))
                ShowTrayMenu(window, *app);
            return 0;
        case WM_COMMAND:
            if (!lParam && !app->closing && !app->updating)
            {
                switch (LOWORD(wParam))
                {
                case pauseItem:
                    KillTimer(window, updateTimer);
                    app->paused = !app->paused;
                    TryUpdate(window, *app, app->paused);
                    return 0;
                case progressItem:
                    KillTimer(window, updateTimer);
                    if (!TryUpdate(window, *app, true))
                    {
                        app->paused = true;
                        return 0;
                    }
                    app->colors.progress = !app->colors.progress;
                    if (!app->paused)
                        TryUpdate(window, *app, false);
                    return 0;
                case restoreItem:
                    SendMessageW(window, WM_CLOSE, 0, 0);
                    return 0;
                }
            }
            break;
        case WM_TIMER:
            if (wParam == updateTimer)
            {
                KillTimer(window, updateTimer);
                if (!app->closing && !app->paused && !TryUpdate(window, *app, !app->follow))
                    WriteText("Could not update session colors.\n", STD_ERROR_HANDLE);
                return 0;
            }
            break;
        default:
            break;
        }

        if (app->taskbarCreated && message == app->taskbarCreated && !app->closing)
            SetTrayIcon(window, NIM_ADD, app->status);
        const bool appearanceChanged = message == WM_DWMCOLORIZATIONCOLORCHANGED || message == WM_THEMECHANGED ||
            message == WM_DPICHANGED || message == WM_SETTINGCHANGE ||
            (message == WM_WTSSESSION_CHANGE && wParam == WTS_SESSION_UNLOCK);
        if (appearanceChanged && !app->closing && !app->paused && (app->follow || IsHighContrastActive()))
        {
            if (!SetTimer(window, updateTimer, 150, nullptr))
                TryUpdate(window, *app, !app->follow);
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }

    size_t ReportBitmaps(const char* name, const std::unordered_set<HBITMAP>& group,
        const hsv_t& accent, PixelTint tint)
    {
        size_t readable = 0;
        size_t changeable = 0;
        size_t alreadyMatching = 0;
        size_t noAccentPixels = 0;
        size_t warningAccent = 0;
        for (const auto bitmap : group)
        {
            BitmapPixels pixels;
            if (ReadBitmapPixels(bitmap, pixels))
            {
                ++readable;
                switch (TintBitmapPixels(pixels, accent, tint))
                {
                case TintResult::Changed:
                    ++changeable;
                    break;
                case TintResult::AlreadyMatching:
                    ++alreadyMatching;
                    break;
                case TintResult::NoAccentPixels:
                    ++noAccentPixels;
                    break;
                case TintResult::WarningAccent:
                    ++warningAccent;
                    break;
                }
            }
        }
        char line[192]{};
        std::snprintf(line, sizeof(line), "%s: %zu resources, %zu readable, %zu tintable\n",
            name, group.size(), readable, changeable);
        WriteText(line);
        if (group.empty())
            WriteText("  No applicable bitmaps found for the active theme.\n");
        else
        {
            std::snprintf(line, sizeof(line),
                "  Skipped: %zu unreadable or unsupported, %zu with no accent pixels, %zu already matching, %zu warning-like accent\n",
                group.size() - readable, noAccentPixels, alreadyMatching, warningAccent);
            WriteText(line);
        }
        return readable;
    }

    int CheckTheme()
    {
        const auto build = ReadWindowsBuild();
        char line[160]{};
        std::snprintf(line, sizeof(line), "Windows 11 %ls\n", build.empty() ? L"(build unavailable)" : build.c_str());
        WriteText(line);
        if (IsHighContrastActive())
        {
            WriteText("Colorization is paused for a contrast theme or unavailable contrast settings.\n");
            return 2;
        }
        if (!IsThemeActive())
        {
            WriteText("Colorization is paused because Windows visual themes are unavailable.\n");
            return 2;
        }

        COLORREF accent = 0;
        if (!ReadAccentColor(accent))
        {
            WriteText("The system accent could not be read.\n", STD_ERROR_HANDLE);
            return 1;
        }
        const auto palette = ColorToHsv(accent);
        const auto styles = BuildAccentPalettes(accent);
        const auto targets = FindStyleBitmaps(IsMenuColorizationEnabled(), true);
        const auto classic = ReportBitmaps("Classic Win32", targets.classic, styles.light, PixelTint::ThemeAccent);
        const auto dark = ReportBitmaps("Dark Win32", targets.dark, styles.dark, PixelTint::DarkThemeAccent);
        ReportBitmaps("Classic progress (opt-in)", targets.progress, palette, PixelTint::ProgressAccent);
        return classic || dark ? 0 : 1;
    }

    int RestoreInstance()
    {
        const HWND window = FindWindowW(windowClass, title);
        if (!window)
        {
            WriteText("No running AccentColorizer for Windows 11 instance was found.\n", STD_ERROR_HANDLE);
            return 1;
        }

        DWORD_PTR restored = 0;
        if (SendMessageTimeoutW(window, restoreMessage, 0, 0, SMTO_ABORTIFHUNG, 5000, &restored))
        {
            if (restored == 1)
            {
                WriteText("Session colors restored.\n");
                return 0;
            }
            if (restored == 2)
            {
                WriteText("AccentColorizer is updating. Retry the restore command in a moment.\n", STD_ERROR_HANDLE);
                return 1;
            }
        }
        WriteText("Some colors could not be restored. Try again, or sign out to reset the session.\n", STD_ERROR_HANDLE);
        return 1;
    }

    int RunColorizer(HINSTANCE instance, const CommandOptions& options)
    {
        HANDLE mutex = CreateMutexW(nullptr, FALSE, instanceMutex);
        const DWORD mutexStatus = GetLastError();
        const std::unique_ptr<void, decltype(&CloseHandle)> instanceLock(mutex, CloseHandle);
        if (!mutex || mutexStatus == ERROR_ALREADY_EXISTS)
        {
            WriteText("AccentColorizer is already running or could not take the instance lock.\n", STD_ERROR_HANDLE);
            return 1;
        }

        AppState app(options.progress || IsProgressBarColorizationEnabled(), options.mode == RunMode::Watch);
        app.taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        WNDCLASSW registration{};
        registration.lpfnWndProc = WindowProc;
        registration.hInstance = instance;
        registration.lpszClassName = windowClass;
        if (!RegisterClassW(&registration))
            return 1;
        const HWND window = CreateWindowExW(0, windowClass, title, WS_OVERLAPPED, 0, 0, 0, 0,
            nullptr, nullptr, instance, &app);
        if (!window)
            return 1;

        app.sessionNotifications = WTSRegisterSessionNotification(window, NOTIFY_FOR_THIS_SESSION) != FALSE;
        if (!SetTrayIcon(window, NIM_ADD, app.status))
        {
            DestroyWindow(window);
            MessageBoxW(nullptr, L"The tray icon could not be added.", title, MB_OK | MB_ICONWARNING);
            return 1;
        }
        if (!TryUpdate(window, app, false))
        {
            const bool restored = RestoreAndClose(window, app);
            const auto error = restored ? L"AccentColorizer could not apply the requested colors."
                : L"Some colors could not be restored. Try again from the tray, or sign out to reset the session.";
            MessageBoxW(nullptr, error, title, MB_OK | MB_ICONWARNING);
            if (restored)
                return 1;
        }

        MSG message{};
        BOOL received;
        while ((received = GetMessageW(&message, nullptr, 0, 0)) > 0)
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        const bool restored = app.closing || RestoreAndClose(window, app);
        if (received == -1 || !restored)
            return 1;
        return static_cast<int>(message.wParam);
    }

    std::optional<CommandOptions> ReadCommandOptions()
    {
        int argc = 0;
        const auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (!argv)
            return std::nullopt;
        const std::unique_ptr<void, decltype(&LocalFree)> args(argv, LocalFree);
        std::vector<std::wstring_view> options;
        for (int i = 1; i < argc; ++i)
            options.emplace_back(argv[i]);
        return ParseCommandOptions(options);
    }
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int)
{
    try
    {
        const auto options = ReadCommandOptions();
        if (!options)
        {
            WriteText(usage, STD_ERROR_HANDLE);
            return 2;
        }
        if (options->mode == RunMode::Help)
        {
            WriteText(usage);
            return 0;
        }
        if (!IsWindows11())
        {
            WriteText("This build requires Windows 11.\n", STD_ERROR_HANDLE);
            if (options->mode == RunMode::Watch || options->mode == RunMode::ApplyOnce)
                MessageBoxW(nullptr, L"This build requires Windows 11.", title, MB_OK | MB_ICONINFORMATION);
            return 2;
        }
        if (options->mode == RunMode::Check)
            return CheckTheme();
        if (options->mode == RunMode::Restore)
            return RestoreInstance();
        return RunColorizer(instance, *options);
    }
    catch (...)
    {
        WriteText("AccentColorizer could not start.\n", STD_ERROR_HANDLE);
        return 1;
    }
}
