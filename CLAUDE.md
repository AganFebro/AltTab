# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working in this repository.

## Project Overview

AltTab is a Win32 C++20 desktop application that replaces the native Windows Alt+Tab task switcher. It provides fuzzy-matched window search, Alt+Backtick switching within related applications, UWP/packaged app support, horizontal Dock and vertical List layouts, multi-monitor placement, process grouping and termination, tray integration, and INI-based appearance customization. It targets x64 Windows and is built with CMake, Ninja, and LLVM `clang-cl`.

## Build & Test

Required tooling:

- CMake 3.29 or newer
- Ninja
- LLVM `clang-cl`, `lld-link`, `llvm-rc`, and `llvm-mt`
- 7-Zip for CPack package generation
- Windows SDK headers and libraries
- MSVC-compatible STL and CRT headers and libraries

The Visual Studio IDE, MSBuild, and `cl.exe` are not required.

If the Windows SDK and MSVC-compatible STL/CRT are installed through Visual Studio or Build Tools, initialize an x64 environment with `vcvars64.bat` before configuring. This only exposes SDK/CRT paths; CMake invokes LLVM `clang-cl` and Ninja.

Supported presets:

- `clang-debug` - Debug build
- `clang-release` - Release build with logging disabled
- `clang-release-logger` - Release build with logging enabled

```powershell
cmake --preset clang-release
cmake --build --preset clang-release --parallel
ctest --preset clang-release --output-on-failure
```

To package the release:

```powershell
cmake --build --preset clang-release --target package
```

Build artifacts are placed below `out/`. The optional `AltTabTester` target is enabled with `-DALTTAB_BUILD_TESTER=ON`. Logging is controlled by `ALTTAB_ENABLE_LOGGER`.

CTest runs four native assertion suites: `AltTabLayoutTests`, `AltTabThemeTests`, `AltTabMonitorTests`, and `AltTabBehaviorTests`.

## Formatting

`clang-format` is configured in `.clang-format`. Apply it with `clang-format -i <file>`. Style is 4-space indentation, a 120-column limit, left pointer alignment, and intentional include ordering.

## Architecture

Single-process GUI app. Startup flow (`source/AltTab.cpp`): acquire single-instance mutex -> initialize COM/global state -> load settings and reconcile startup elevation -> create a hidden main message window -> add the tray icon -> install a global low-level keyboard hook.

- **`source/AltTab.cpp/h`** - Entry point, global state, keyboard hook (`LLKeyboardProc`), tray icon, startup, and elevation handling. Custom message: `WM_USER_ALTTAB_TRAYICON = WM_APP + 1`.
- **`source/AltTabWindow.cpp/h`** - Switcher controller, window enumeration (`GetAltTabWindows`, `EnumWindowsProc`), UWP/MSIX process and icon resolution, filtering, context menu, tooltips, and foreground activation.
- **`source/AltTabWindowRenderer.cpp/h`** - GDI rendering for Dock and List layouts and visual resource ownership.
- **`source/AltTabTheme.cpp/h`** - Appearance modes (`System`, `Light`, `Dark`, `Custom`), system theme/accent/high-contrast detection, DPI metrics, and DWM chrome.
- **`source/AltTabLayout.cpp/h`** - Layout/position/scale parsing and deterministic Dock geometry.
- **`source/AltTabMonitor.cpp/h`** - Monitor enumeration, persistent device identities, DPI, and switcher monitor placement.
- **`source/AltTabMenu.cpp/h`** - RAII owner-drawn native tray and window popup menus.
- **`source/AltTabSettings.cpp/h`** - `AltTabSettings`, INI load/save/migration, defaults, validation, and Settings dialog.
- **`source/GlobalData.cpp/h`** - Global settings instance (`g_Settings`) and shared state declarations.
- **`source/fuzzywuzzy.cpp/h`** - Fuzzy string matching for window filtering.
- **`source/Utils.cpp/h`** - Win32 process, window, Task Scheduler, single-instance, and elevation utilities.
- **`source/Logger.cpp/h`** - Optional log4cpp wrapper using `AT_LOG_INFO(...)` / `AT_LOG_ERROR(...)` / `AT_LOG_WARN(...)` / `AT_LOG_DEBUG(...)` / `AT_LOG_TRACE`.
- **`source/AltTab.rc` / `source/resource.h`** - Dialogs, strings, icons, and version resources.

## Settings / INI

`AltTabSettings.ini` lives beside the application. Sections include `[Appearance]`, `[Hotkeys]`, `[SearchString]`, `[ListView]`, `[General]`, `[MouseHover]`, `[Backtick]`, and `[ProcessExclusions]`. Colors use hexadecimal RGB such as `0xRRGGBB`. The file can be edited manually and reloaded through the tray menu.

- **`SimilarProcessGroups`** groups related executables with `p1.exe/p2.exe|p3.exe/p4.exe` syntax. Alt+Backtick cycles within a group; Alt+Tab spans all windows.
- **`ProcessExclusions`** hides specified executables.
- **Appearance & Layout**: `Mode=System|Light|Dark|Custom` (missing legacy key migrates to `Custom`); `SwitcherLayout=Dock|List` (missing legacy key resolves to `List`); `DockPosition=LowerThird|Center`; `DockScale=Default|Small|ExtraSmall`; `SwitcherMonitor=Automatic|<device-id>`.

To add a setting, add its field and default in `source/AltTabSettings.h`, parse and serialize it in `source/AltTabSettings.cpp`, extend `IsValid()`, add a Settings dialog control in `source/AltTab.rc` when needed, and add test coverage under `tests/`.

## Critical Win32 & Security Invariants

- **UWP activation & icons**: Preserve the multi-step activation fallback in `ActivateWindow()` / `ShowAltTabWindow()` (`SetForegroundWindow` -> foreground-thread `AttachThreadInput` + `BringWindowToTop` -> `SwitchToThisWindow` -> `SendInput` `VK_MENU`) and AUMID/`shell:AppsFolder` icon resolution so UWP apps (Settings, Sticky Notes) switch and render icons properly.
- **UWP termination safety**: `EnumWindowsProc()` resolves `ApplicationFrameWindow` child PIDs/paths, and `TerminateWindowProcess()` falls back to `WM_CLOSE` instead of terminating `ApplicationFrameHost.exe`.
- **Non-blocking close & cleanup**: Keep `ATCloseWindow()` asynchronous (`PostMessageW`), open clipboard with `g_hMainWnd`, store custom tooltip text in `g_TooltipText`, clean up tray icons on exit/restart, and never call `DestroyIcon()` on shared `LoadIcon()` handles.
- **Startup task security**: Update startup tasks in place (`TASK_CREATE_OR_UPDATE`) with `ALTTAB_TASK_SECURITY_DESCRIPTOR` (no `Everyone` ACE) and keep startup queries read-only.

## Conventions

- Strings use `wchar_t`, `std::wstring`, and wide Win32 APIs (`std::towlower`/`std::towupper` for wide case folding; cast `char` to `unsigned char` before `std::tolower`).
- Global variables use the `g_` prefix.
- Windows handles use `h`/`m_h` prefixes; members use `m_` or trailing `_` in newer classes.

## Versioning and Packaging

`project(... VERSION ...)` in `CMakeLists.txt` is the version source in `MAJOR.MINOR.PATCH.BUILD` format. CMake generates `version.h` in the build tree and CPack creates release archives. The old Visual Studio/Python build and packaging helpers are removed.

## Known Limitations

- Hotkeys do not reach an elevated foreground app unless AltTab itself runs elevated.
- The switcher opens on the foreground window's monitor by default, or on a fixed monitor selected in Settings; it does not span or combine monitors.
- Some highlight colors are configurable only through the INI file.
