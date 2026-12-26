# Copilot Instructions for AltTab Repository

## Project Overview

AltTab is a Win32 C++20 application providing an enhanced alternative to the native Windows Alt+Tab switcher. It supports fuzzy window search, process grouping, UWP/packaged app support, horizontal Dock and vertical List layouts, multi-monitor placement, process termination, tray integration, and INI-based appearance customization. It targets x64 Windows and is built with CMake, Ninja, and LLVM `clang-cl`.

## Build & Test

Required tooling:

- CMake 3.29 or newer
- Ninja
- LLVM `clang-cl`, `lld-link`, `llvm-rc`, and `llvm-mt`
- 7-Zip for CPack package generation
- Windows SDK headers and libraries
- MSVC-compatible STL and CRT headers and libraries

The Visual Studio IDE, MSBuild, and `cl.exe` are not required. Use the x64 CMake presets.

If the Windows SDK and MSVC-compatible STL/CRT are installed through Visual Studio or Build Tools, initialize an x64 environment with `vcvars64.bat` before configuring. This only exposes SDK/CRT paths; CMake invokes LLVM `clang-cl` and Ninja.

```powershell
cmake --preset clang-debug
cmake --build --preset clang-debug --parallel

cmake --preset clang-release
cmake --build --preset clang-release --parallel
ctest --preset clang-release --output-on-failure

cmake --preset clang-release-logger
cmake --build --preset clang-release-logger --parallel
```

`clang-release` disables logging; `clang-release-logger` enables it. Logging is controlled by `ALTTAB_ENABLE_LOGGER` (`AT_LOG_*` macros in `source/Logger.h`). Build artifacts are written below `out/`.

Package a configured release build with:

```powershell
cmake --build --preset clang-release --target package
```

The optional `AltTabTester` target is enabled with `-DALTTAB_BUILD_TESTER=ON`. CTest runs four native assertion suites: `AltTabLayoutTests`, `AltTabThemeTests`, `AltTabMonitorTests`, and `AltTabBehaviorTests`.

## Code Style

Use the existing `.clang-format` configuration with `clang-format -i <file>`. Preserve intentional include ordering. The code uses Unicode wide strings (`std::towlower`/`std::towupper` for wide case folding) and wide Win32 APIs.

## Architecture & Key Components

1. **Entry Point** (`source/AltTab.cpp`) - Enforces single-instance mutex, initializes COM/state, creates the hidden main window, reconciles startup elevation, and installs the keyboard hook.
2. **Switcher Controller** (`source/AltTabWindow.cpp/h`) - Enumerates/filters windows (`GetAltTabWindows`, `EnumWindowsProc`), resolves UWP/MSIX processes and icons, handles input/menus/tooltips, and activates windows.
3. **Keyboard Hook** (`LLKeyboardProc`) - Handles Alt+Tab, Alt+Backtick, Alt+Ctrl+Tab, and active switcher shortcuts.
4. **Settings** (`source/AltTabSettings.cpp/h`) - Loads, migrates, validates, and saves `AltTabSettings.ini`, and runs the Settings dialog.
5. **Theme & Rendering** (`AltTabTheme`, `AltTabWindowRenderer`, `AltTabMenu`, `AltTabLayout`, `AltTabMonitor`) - Resolves palettes/DPI/monitor placement, calculates Dock geometry, and owner-draws native controls and menus.

| File | Purpose |
| --- | --- |
| `source/AltTab.cpp/h` | Entry point, global state, keyboard hook, tray icon, startup, and elevation handling |
| `source/AltTabMonitor.cpp/h` | Monitor enumeration, persistent identities, DPI, and placement resolution |
| `source/AltTabLayout.cpp/h` | Layout/position/scale parsing and deterministic Dock geometry |
| `source/AltTabWindow.cpp/h` | Window enumeration, UWP/MSIX resolution, filtering, input, context menu, tooltips, and activation |
| `source/AltTabTheme.cpp/h` | Appearance modes, system theme/accent/high-contrast detection, palettes, DPI metrics, and DWM chrome |
| `source/AltTabWindowRenderer.cpp/h` | GDI rendering for Dock/List switcher surfaces and resource ownership |
| `source/AltTabMenu.cpp/h` | RAII owner drawing for native tray and window popup menus |
| `source/AltTabSettings.cpp/h` | Settings structure, defaults, parsing, migration, serialization, validation, and dialog |
| `source/Logger.cpp/h` | Optional log4cpp wrapper (`AT_LOG_*` macros) |
| `source/fuzzywuzzy.cpp/h` | Fuzzy matching |
| `source/Utils.cpp/h` | Win32 process, window, Task Scheduler, single-instance, and elevation utilities |
| `source/GlobalData.cpp/h` | Global settings access and shared state declarations |
| `source/AltTab.rc` / `source/resource.h` | Dialogs, strings, icons, and version resources |

## Settings

`AltTabSettings.ini` is beside the executable. Sections include `[Appearance]`, `[Hotkeys]`, `[SearchString]`, `[ListView]`, `[General]`, `[MouseHover]`, `[Backtick]`, and `[ProcessExclusions]`. Colors are hexadecimal RGB values such as `0xFF0000`. `SimilarProcessGroups` uses `p1.exe/p2.exe|p3.exe/p4.exe` syntax, and `ProcessExclusions` hides selected executables.

When adding a setting, update the field/default, load path, save path, and `IsValid()`, add a control in `source/AltTab.rc` if it belongs in the Settings dialog, and add coverage in `tests/`.

## Critical Win32 & Security Invariants

- Preserve the UWP foreground-activation escalation in `ActivateWindow()` / `ShowAltTabWindow()` and AUMID/`shell:AppsFolder` icon resolution for packaged apps.
- Always terminate via `TerminateWindowProcess()` so `ApplicationFrameHost.exe` is never force-killed, and keep `ATCloseWindow()` non-blocking (`PostMessageW`).
- Open the clipboard with `g_hMainWnd`, keep tooltip text in `g_TooltipText`, delete tray icons on exit/restart, and never destroy shared `LoadIcon()` handles.
- Update startup tasks in place (`TASK_CREATE_OR_UPDATE`) using `ALTTAB_TASK_SECURITY_DESCRIPTOR` (no `Everyone` ACE) and keep startup queries read-only.

## Versioning and Packaging

`project(... VERSION ...)` in `CMakeLists.txt` is the `MAJOR.MINOR.PATCH.BUILD` input. CMake generates `version.h` in the build tree; CPack creates release archives. Obsolete Visual Studio and Python build/package helpers are no longer used.

## Known Limitations

- Hotkeys do not reach an elevated foreground application unless AltTab also runs elevated.
- The switcher opens on the foreground window's monitor by default, or on a fixed monitor selected in Settings; it does not span or combine monitors.
- Some highlight colors are INI-only.
