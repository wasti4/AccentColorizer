# AccentColorizer for Windows 11

This fork applies the system accent to classic Win32 controls in the current session. It keeps the original native C++ approach and adds Windows 11 dark-theme resources. The portable x64 build uses the static C++ runtime and runs as the current user.

## Usage

- Open `AccentColorizer-Win11-x64.exe` to follow the Windows accent. Find its icon in the notification area, including the overflow menu.
- Right-click the icon and choose **Restore colors and exit** to undo the running instance's changes.
- The tray menu shows the last result. **Pause and restore colors** keeps the app open with its changes restored. Use **Resume colorization** to apply the current accent again.
- Toggle **Color progress and drive bars** in the tray to change progress coloring for this run.
- Toggle **Start with Windows** in the tray to start watching the accent at sign-in for your account. The check mark follows the registered executable path. If you move the portable executable, enable startup again from the new location. Windows also offers its own control under **Settings → Apps → Startup**.
- `--apply-once` applies the current accent once. The process waits in the tray so the original colors can still be restored.
- `--restore` sends the same restore-and-exit command to a running instance.
- `--check` shows the Windows build, primary display DPI, available and tintable resources, and why resources were skipped. It runs without applying color.
- `--progress` enables tinting for classic light (`Progress`) and Windows 11 dark (`DarkMode_CopyEngine::Progress`, `DarkMode_DarkTheme::Progress`) normal and partial progress fills. The existing per-user `ColorizeProgressBar` setting also enables it. Error and pause resources keep their warning colors. Progress keeps its original color when the selected accent resembles a warning.

The target is Windows 11 x64. The following scenarios were tested on Windows 11 25H2 (26200.9974).

- Classic Win32 light and dark controls, including checkboxes and radio buttons. The opt-in progress setting covers This PC drive bars, the compact Explorer copy dialog progress strip (`msctls_progress32`), and the dark-mode progress themes `DarkMode_CopyEngine::Progress` and `DarkMode_DarkTheme::Progress`.
- A live change from 100% to 125% and back on one active display. Tray commands and matching sampled session colors were verified after the change. The Windows-rendered light checkbox requested at 120 DPI accepted the tint. The explicit 120 DPI dark checkbox sample kept its Windows theme color. Mixed-DPI monitor setups were outside the live test.
- A live Explorer restart with the colorizer running. The tray icon returned and pause, resume, and restore worked with the same colorizer process.

The expanded Explorer copy throughput graph uses scalar `ChartView` theme colors, and the Explorer glyphs covered by [AccentColorizer-E11](https://github.com/krlvm/AccentColorizer-E11) use SVG files with fixed fills in a protected system package. Those two paths are outside this fork's bitmap-based colorization.

The app pauses under a Windows contrast theme. Restore uses the colors captured in the running process and preserves resources subsequently changed by Windows or another app. Sign out to reset session colors if the process is killed or Windows makes a modified resource unavailable for restoration. Run a single copy of AccentColorizer at a time. The upstream executable and this fork share the same instance lock.

The light and dark Win32 resources use separate accent palettes. Light controls can use a darker accent at its intended brightness. Dark controls lift accents that would be difficult to see. The system selection and hot-tracking colors use the current accent when it meets the contrast requirement and adjust its brightness when needed. Disabled neutral controls remain neutral.

The executable and tray use the [Selection Frame](AccentColorizer/icons/selection-frame.ico) icon. [Accent Drop](AccentColorizer/icons/accent-drop.ico) and [Color Prism](AccentColorizer/icons/color-prism.ico) are available as alternative Windows icons.

## Building and testing

Use an x64 Developer Command Prompt for Visual Studio 2022 or later with the C++ workload and a Windows SDK installed.

```bat
msbuild AccentColorizer.sln /p:Configuration="Release Static" /p:Platform=x64
```

The executable is at `x64\Release\AccentColorizer-Win11-x64.exe`. Use `--check` from a terminal to inspect supported resources on the current build. Run the regression tests from the same prompt.

```bat
cl /nologo /EHsc /std:c++17 /W4 /MT /DUNICODE /D_UNICODE /IAccentColorizer tests\Win11Tests.cpp AccentColorizer\BitmapHelper.cpp AccentColorizer\ColorHelper.cpp AccentColorizer\SysColorsModifier.cpp AccentColorizer\SettingsHelper.cpp /Fe:Win11Tests.exe /link gdi32.lib advapi32.lib
Win11Tests.exe
```

These tests use process-owned GDI bitmaps, a test palette, and a volatile registry fixture outside the current user's startup key.

## Credits

Based on [AccentColorizer by krlvm](https://github.com/krlvm/AccentColorizer). Thanks to [mcdenis](https://github.com/mcdenis/AccentApplicator) for AccentApplicator and [rounk-ctrl](https://github.com/rounk-ctrl/AccentApplicator) for reviving it. See [LICENSE](LICENSE).
