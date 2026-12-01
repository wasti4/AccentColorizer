# AccentColorizer for Windows 11

This fork applies the system accent to classic Win32 controls in the current session. It keeps the original native C++ approach and adds Windows 11 dark-theme resources. The portable x64 build uses the static C++ runtime and runs as the current user.

## Usage

- Open `AccentColorizer-Win11-x64.exe` to follow the Windows accent. Find its icon in the notification area, including the overflow menu.
- Right-click the icon and choose **Restore colors and exit** to undo the running instance's changes.
- The tray menu shows the last result. **Pause and restore colors** keeps the app open with its changes restored. Use **Resume colorization** to apply the current accent again.
- Toggle **Color classic progress bars** in the tray to change progress coloring for this run.
- `--apply-once` applies the current accent once. The process waits in the tray so the original colors can still be restored.
- `--restore` sends the same restore-and-exit command to a running instance.
- `--check` shows the Windows build, available and tintable resources, and why resources were skipped. It runs without applying color.
- `--progress` enables tinting for classic Win32 normal and partial progress fills. The existing per-user `ColorizeProgressBar` setting also enables it. Error and pause resources keep their warning colors. Progress keeps its original color when the selected accent resembles a warning.

The target is Windows 11 x64. Theme resource discovery was checked on Windows 11 25H2 (26200.9974). Coverage depends on which resources an application uses. This fork covers classic Win32 controls, including dark checkbox and radio button resources. Newer Explorer disk indicators and [E11 SVG glyphs](https://github.com/krlvm/AccentColorizer-E11) are outside that coverage.

The app pauses under a Windows contrast theme. Restore uses the colors captured in the running process and preserves resources subsequently changed by Windows or another app. Sign out to reset session colors if the process is killed or Windows makes a modified resource unavailable for restoration. Run a single copy of AccentColorizer at a time. The upstream executable and this fork share the same instance lock.

The light and dark Win32 resources use separate accent palettes. Light controls can use a darker accent at its intended brightness. Dark controls lift accents that would be difficult to see. System selection colors retain their text contrast and disabled neutral controls remain neutral.

## Building and testing

Use an x64 Developer Command Prompt for Visual Studio 2022 or later with the C++ workload and a Windows SDK installed.

```bat
msbuild AccentColorizer.sln /p:Configuration="Release Static" /p:Platform=x64
```

The executable is at `x64\Release\AccentColorizer-Win11-x64.exe`. Use `--check` from a terminal to inspect supported resources on the current build. Run the regression tests from the same prompt.

```bat
cl /nologo /EHsc /std:c++17 /W4 /MT /DUNICODE /D_UNICODE /IAccentColorizer tests\Win11Tests.cpp AccentColorizer\BitmapHelper.cpp AccentColorizer\ColorHelper.cpp AccentColorizer\SysColorsModifier.cpp /Fe:Win11Tests.exe /link gdi32.lib
Win11Tests.exe
```

These tests use process-owned GDI bitmaps and a test palette.

## Credits

Based on [AccentColorizer by krlvm](https://github.com/krlvm/AccentColorizer). Thanks to [mcdenis](https://github.com/mcdenis/AccentApplicator) for AccentApplicator and [rounk-ctrl](https://github.com/rounk-ctrl/AccentApplicator) for reviving it. See [LICENSE](LICENSE).
