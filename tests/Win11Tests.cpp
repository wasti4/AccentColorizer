#include "BitmapHelper.h"
#include "ColorHelper.h"
#include "CommandOptions.h"
#include "SettingsHelper.h"
#include "SysColorsModifier.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <type_traits>

namespace
{
    void Check(bool condition, const char* description)
    {
        if (!condition)
        {
            std::fprintf(stderr, "FAIL: %s\n", description);
            std::exit(1);
        }
        std::printf("PASS: %s\n", description);
    }

    void TestTint()
    {
        const auto accent = ColorToHsv(RGB(230, 30, 30));
        BitmapPixels pixels{212, 120, 0, 255, 20, 20, 200, 255, 125, 125, 125, 255, 212, 120, 0, 0};
        const auto tintResult = TintBitmapPixels(pixels, accent, PixelTint::ThemeAccent);
        Check(pixels == BitmapPixels{30, 30, 230, 255, 20, 20, 200, 255, 125, 125, 125, 255, 212, 120, 0, 0},
            "classic tint changes blue pixels and preserves red, neutral, and transparent pixels");
        Check(tintResult == TintResult::Changed, "diagnostics recognizes changed pixels");

        BitmapPixels gray{212, 120, 0, 255};
        TintBitmapPixels(gray, ColorToHsv(RGB(128, 128, 128)), PixelTint::ThemeAccent);
        Check(gray == BitmapPixels{128, 128, 128, 255}, "a gray accent uses its requested brightness without turning red");

        BitmapPixels progress{15, 123, 15, 255, 28, 43, 196, 255, 0, 93, 157, 255};
        TintBitmapPixels(progress, ColorToHsv(RGB(10, 10, 200)), PixelTint::ProgressAccent);
        Check(progress == BitmapPixels{123, 20, 20, 255, 28, 43, 196, 255, 0, 93, 157, 255},
            "progress tint preserves error and paused colors");
        BitmapPixels darkProgress{255, 205, 96, 255, 95, 203, 108, 255, 164, 153, 255, 255, 0, 225, 252, 255};
        Check(TintBitmapPixels(darkProgress, ColorToHsv(RGB(138, 43, 226)), PixelTint::ProgressAccent) == TintResult::Changed &&
            darkProgress[2] > darkProgress[1] && darkProgress[3] == 255 &&
            darkProgress[4] > darkProgress[5] && darkProgress[7] == 255 &&
            darkProgress[8] == 164 && darkProgress[9] == 153 && darkProgress[10] == 255 && darkProgress[11] == 255 &&
            darkProgress[12] == 0 && darkProgress[13] == 225 && darkProgress[14] == 252 && darkProgress[15] == 255,
            "dark progress fills tint blue and green states while preserving dark error and paused colors");
        const BitmapPixels normalFill{15, 123, 15, 255};
        auto warningAccent = normalFill;
        const auto progressResult = TintBitmapPixels(warningAccent, ColorToHsv(RGB(255, 0, 0)), PixelTint::ProgressAccent);
        Check(warningAccent == normalFill, "normal progress keeps its original color when the accent resembles a warning");
        Check(progressResult == TintResult::WarningAccent, "diagnostics explains why warning-like progress tint was skipped");

        BitmapPixels neutral{100, 100, 100, 255};
        Check(TintBitmapPixels(neutral, accent, PixelTint::ThemeAccent) == TintResult::NoAccentPixels,
            "diagnostics distinguishes neutral pixels from an already matching accent");
        BitmapPixels exactBlue{255, 0, 0, 255};
        Check(TintBitmapPixels(exactBlue, ColorToHsv(RGB(0, 0, 255)), PixelTint::ThemeAccent) == TintResult::AlreadyMatching,
            "diagnostics recognizes an already applied color");

        Check(!PreservesContrast(RGB(255, 255, 0), RGB(0, 80, 180), RGB(255, 255, 255)),
            "a bright selection tint cannot wash out white text");

        const auto darkBlue = BuildAccentPalettes(RGB(12, 24, 48));
        BitmapPixels lightSample{212, 120, 0, 255};
        BitmapPixels darkSample{255, 205, 96, 255};
        TintBitmapPixels(lightSample, darkBlue.light, PixelTint::ThemeAccent);
        TintBitmapPixels(darkSample, darkBlue.dark, PixelTint::DarkThemeAccent);
        Check(lightSample == BitmapPixels{48, 24, 12, 255}, "light controls honor a dark accent's brightness");
        Check(darkSample[0] >= 96 && darkSample[1] >= 70 && darkSample[3] == 255,
            "dark controls lift a dark accent enough to remain visible");
        const auto yellow = BuildAccentPalettes(RGB(255, 242, 0));
        Check(yellow.light.v < 185 && yellow.dark.v == 255,
            "yellow is dimmed against a light surface and kept bright against a dark surface");
        BitmapPixels fringe{80, 45, 0, 96};
        TintBitmapPixels(fringe, ColorToHsv(RGB(255, 0, 0)), PixelTint::ThemeAccent);
        Check(fringe == BitmapPixels{0, 0, 96, 96}, "brighter accents preserve premultiplied edges and alpha");
    }

    void TestBitmapEdits()
    {
        const BitmapPixels original{212, 120, 0, 255, 20, 20, 200, 255};
        const auto red = ColorToHsv(RGB(255, 0, 0));
        const auto gray = ColorToHsv(RGB(150, 150, 150));
        const std::unique_ptr<std::remove_pointer_t<HBITMAP>, decltype(&DeleteObject)> bitmap(
            CreateBitmap(2, 1, 1, 32, original.data()), DeleteObject);
        Check(static_cast<bool>(bitmap), "create a private test bitmap");

        BitmapEdits edits;
        BitmapPixels actual;
        Check(edits.Apply(bitmap.get(), red, PixelTint::ThemeAccent) &&
            ReadBitmapPixels(bitmap.get(), actual) &&
            actual == BitmapPixels{0, 0, 255, 255, 20, 20, 200, 255},
            "applying an accent writes the expected pixels to a private bitmap");
        Check(edits.Apply(bitmap.get(), gray, PixelTint::ThemeAccent) &&
            ReadBitmapPixels(bitmap.get(), actual) &&
            actual == BitmapPixels{150, 150, 150, 255, 20, 20, 200, 255},
            "reapplying uses the original blue pixels even after a red accent");
        edits.DiscardExpired({});
        Check(!edits.RestoreAll({}) && ReadBitmapPixels(bitmap.get(), actual) &&
            actual == BitmapPixels{150, 150, 150, 255, 20, 20, 200, 255},
            "restore leaves a tracked bitmap alone while the current theme cannot verify it");
        Check(edits.RestoreAll({bitmap.get()}) && ReadBitmapPixels(bitmap.get(), actual) && actual == original,
            "restore retries successfully once a tracked bitmap is verified");

        Check(edits.Apply(bitmap.get(), red, PixelTint::ThemeAccent), "reapply after an earlier restore");
        const BitmapPixels external{0, 100, 0, 255, 0, 100, 0, 255};
        Check(SetBitmapBits(bitmap.get(), static_cast<DWORD>(external.size()), external.data()) == static_cast<LONG>(external.size()),
            "simulate a bitmap changed by the theme after applying");
        Check(edits.RestoreAll({}) && ReadBitmapPixels(bitmap.get(), actual) && actual == external,
            "restore preserves a bitmap subsequently changed by something else");
        const auto blue = ColorToHsv(RGB(0, 0, 255));
        HBITMAP expired = CreateBitmap(2, 1, 1, 32, original.data());
        Check(expired && edits.Apply(bitmap.get(), blue, PixelTint::ProgressAccent) &&
            edits.Apply(expired, red, PixelTint::ThemeAccent) && DeleteObject(expired) &&
            edits.RestoreAll({bitmap.get()}) && ReadBitmapPixels(bitmap.get(), actual) && actual == external,
            "restore-all tolerates a bitmap destroyed during a theme change and restores a live one");
        Check(!ReadBitmapPixels(nullptr, actual), "a missing bitmap cannot expose uninitialized pixels");
    }

    void TestCommandOptions()
    {
        const auto watch = ParseCommandOptions({});
        Check(watch && watch->mode == RunMode::Watch && !watch->progress, "default starts the listener with progress opt-in");
        const auto once = ParseCommandOptions({L"--apply-once", L"--progress"});
        Check(once && once->mode == RunMode::ApplyOnce && once->progress, "one shot optionally includes progress");
        const auto diagnostics = ParseCommandOptions({L"--check"});
        Check(diagnostics && diagnostics->mode == RunMode::Check, "diagnostics are a separate mode");
        Check(!ParseCommandOptions({L"--restore", L"--progress"}), "restore rejects appearance changes");
        Check(!ParseCommandOptions({L"--restore", L"--apply-once"}), "conflicting modes cannot apply changes");
        Check(!ParseCommandOptions({L"--typo"}), "unknown arguments cannot start applying an accent");
    }

    std::array<COLORREF, COLOR_MENUBAR + 1> systemPalette{};
    bool refuseSystemWrites = false;

    COLORREF WINAPI ReadTestColor(int element)
    {
        return systemPalette[element];
    }

    BOOL WINAPI WriteTestColors(int count, const INT* elements, const COLORREF* colors)
    {
        if (refuseSystemWrites)
            return FALSE;
        for (int i = 0; i < count; ++i)
            systemPalette[elements[i]] = colors[i];
        return TRUE;
    }

    void TestSystemColors()
    {
        const auto original = RGB(0, 80, 180);
        const auto red = RGB(180, 0, 0);
        const auto blue = RGB(0, 0, 255);
        const auto external = RGB(0, 0, 120);
        systemPalette[COLOR_HIGHLIGHT] = original;
        systemPalette[COLOR_HOTLIGHT] = original;
        systemPalette[COLOR_HIGHLIGHTTEXT] = RGB(255, 255, 255);
        systemPalette[COLOR_WINDOW] = RGB(255, 255, 255);

        SystemColorEdits edits(ReadTestColor, WriteTestColors);
        refuseSystemWrites = true;
        Check(!edits.Apply(red) && ReadTestColor(COLOR_HIGHLIGHT) == original,
            "a system palette write failure preserves the previous color");
        refuseSystemWrites = false;
        Check(edits.Apply(red) && ReadTestColor(COLOR_HIGHLIGHT) == red,
            "a readable selection tint applies and keeps its original palette value");
        Check(edits.Apply(blue) && ReadTestColor(COLOR_HIGHLIGHT) == blue,
            "a second accent keeps the same system palette baseline");

        systemPalette[COLOR_HOTLIGHT] = external;
        refuseSystemWrites = true;
        Check(!edits.Restore() && ReadTestColor(COLOR_HIGHLIGHT) == blue,
            "a failed system palette restore remains retryable");
        refuseSystemWrites = false;
        Check(edits.Restore() && ReadTestColor(COLOR_HIGHLIGHT) == original &&
            ReadTestColor(COLOR_HOTLIGHT) == external, "system palette restore preserves external changes");
    }

    void TestSelectionAccent()
    {
        const auto highlight = RGB(0, 120, 215);
        const auto hotlight = RGB(0, 102, 204);
        const auto brown = RGB(45, 28, 16);
        const auto white = RGB(255, 255, 255);
        systemPalette[COLOR_HIGHLIGHT] = highlight;
        systemPalette[COLOR_HOTLIGHT] = hotlight;
        systemPalette[COLOR_HIGHLIGHTTEXT] = white;
        systemPalette[COLOR_WINDOW] = white;

        SystemColorEdits edits(ReadTestColor, WriteTestColors);
        Check(edits.Apply(brown) && ReadTestColor(COLOR_HIGHLIGHT) == brown &&
            ReadTestColor(COLOR_HOTLIGHT) == brown, "a readable wallpaper accent replaces both blue selection colors exactly");
        const auto yellow = RGB(255, 255, 0);
        const auto readableYellow = RGB(122, 122, 0);
        Check(edits.Apply(yellow) && ReadTestColor(COLOR_HIGHLIGHT) == readableYellow &&
            ReadTestColor(COLOR_HOTLIGHT) == readableYellow, "bright yellow is darkened to the closest readable shade against white");
        Check(edits.Restore() && ReadTestColor(COLOR_HIGHLIGHT) == highlight &&
            ReadTestColor(COLOR_HOTLIGHT) == hotlight, "restoring the selection colors after two accents recovers the original pair");

        const auto black = RGB(0, 0, 0);
        systemPalette[COLOR_HIGHLIGHT] = white;
        systemPalette[COLOR_HOTLIGHT] = white;
        systemPalette[COLOR_HIGHLIGHTTEXT] = black;
        systemPalette[COLOR_WINDOW] = black;
        const auto readableGray = RGB(117, 117, 117);
        Check(edits.Apply(black) && ReadTestColor(COLOR_HIGHLIGHT) == readableGray &&
            ReadTestColor(COLOR_HOTLIGHT) == readableGray, "a black accent is lightened to the closest readable shade against black");
    }

    void TestStartupRegistration()
    {
        const auto fixturePath = L"Software\\AccentColorizerStartupTest-" + std::to_wstring(GetCurrentProcessId())
            + L"-" + std::to_wstring(GetTickCount64());
        HKEY profile = nullptr;
        DWORD disposition = 0;
        const auto created = RegCreateKeyExW(HKEY_CURRENT_USER, fixturePath.c_str(), 0, nullptr, REG_OPTION_VOLATILE,
            KEY_ALL_ACCESS, nullptr, &profile, &disposition);
        if (created != ERROR_SUCCESS || disposition != REG_CREATED_NEW_KEY)
        {
            if (profile)
                RegCloseKey(profile);
            Check(false, "create an isolated volatile registry fixture");
            return;
        }

        constexpr auto runKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
        HKEY run = nullptr;
        const bool unset = IsStartWithWindowsEnabled(profile) == false && SetStartWithWindows(false, profile);
        const bool treeReady = RegCreateKeyExW(profile, runKey, 0, nullptr, REG_OPTION_VOLATILE,
            KEY_ALL_ACCESS, nullptr, &run, nullptr) == ERROR_SUCCESS;
        const wchar_t oldCopy[] = L"\"C:\\Previous Copy\\AccentColorizer.exe\"";
        const bool seedsReady = treeReady &&
            RegSetValueExW(run, L"AccentColorizerWin11", 0, REG_SZ, reinterpret_cast<const BYTE*>(oldCopy),
                sizeof(oldCopy)) == ERROR_SUCCESS &&
            RegSetValueExW(run, L"AccentColorizer", 0, REG_SZ, reinterpret_cast<const BYTE*>(oldCopy),
                sizeof(oldCopy)) == ERROR_SUCCESS;
        const bool stale = seedsReady && IsStartWithWindowsEnabled(profile) == false;
        const bool enabled = stale && SetStartWithWindows(true, profile) && IsStartWithWindowsEnabled(profile) == true;
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        wchar_t value[MAX_PATH + 1]{};
        DWORD size = sizeof(value);
        const bool quoted = enabled && RegGetValueW(run, nullptr, L"AccentColorizerWin11", RRF_RT_REG_SZ, nullptr,
            value, &size) == ERROR_SUCCESS && value == (std::wstring(L"\"") + path + L"\"");
        const bool removed = quoted && SetStartWithWindows(false, profile) &&
            IsStartWithWindowsEnabled(profile) == false && SetStartWithWindows(false, profile);
        size = sizeof(value);
        const bool keptOtherEntry = removed && RegGetValueW(run, nullptr, L"AccentColorizer", RRF_RT_REG_SZ, nullptr,
            value, &size) == ERROR_SUCCESS && std::wstring_view(value) == oldCopy;

        if (run)
            RegCloseKey(run);
        RegCloseKey(profile);
        const bool cleaned = RegDeleteTreeW(HKEY_CURRENT_USER, fixturePath.c_str()) == ERROR_SUCCESS;
        Check(cleaned, "remove the isolated volatile registry fixture");
        Check(unset, "startup is off by default and turning it off again succeeds");
        Check(stale, "a registration for a previous portable copy is not marked as current");
        Check(quoted, "enable startup with the current executable path in quotes");
        Check(removed, "remove the startup registration and tolerate a repeat removal");
        Check(keptOtherEntry, "preserve the upstream AccentColorizer startup entry");
    }
}

int main()
{
    TestTint();
    TestBitmapEdits();
    TestCommandOptions();
    TestSystemColors();
    TestSelectionAccent();
    TestStartupRegistration();
}
