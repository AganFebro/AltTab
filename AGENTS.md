# AGENTS Instructions for AltTab Repository

## Project Overview

AltTab is a Win32 C++20 application providing an enhanced alternative to the native Windows Alt+Tab switcher. It adds fuzzy window search, process grouping, UWP/packaged app support, window termination, horizontal Dock and vertical List layouts, multi-monitor placement, tray integration, and INI-based appearance customization. It targets x64 Windows and is built with CMake, Ninja, and LLVM `clang-cl`.

## Build & Test

### Toolchain

- CMake 3.29 or newer
- Ninja
- LLVM tools: `clang-cl`, `lld-link`, `llvm-rc`, and `llvm-mt`
- 7-Zip for CPack package generation
- Windows SDK headers and libraries
- MSVC-compatible STL and CRT headers and libraries

The Visual Studio IDE, MSBuild, and `cl.exe` are not required. The supported architecture is x64.

If the Windows SDK and MSVC-compatible STL/CRT are installed through Visual Studio or Build Tools, initialize an x64 environment with `vcvars64.bat` before configuring. This only exposes SDK/CRT paths; CMake invokes LLVM `clang-cl` and Ninja.

### Presets

- `clang-debug` - Debug build
- `clang-release` - Release build with logging disabled
- `clang-release-logger` - Release build with logging enabled

Configure, build, and test:

```powershell
cmake --preset clang-release
cmake --build --preset clang-release --parallel
ctest --preset clang-release --output-on-failure
```

Create a CPack archive with:

```powershell
cmake --build --preset clang-release --target package
```

Build artifacts are written below `out/`. The optional `AltTabTester` target is enabled with `-DALTTAB_BUILD_TESTER=ON`. Logging is controlled by `ALTTAB_ENABLE_LOGGER`.

### Test Targets

CTest runs four native assertion suites (each undefines `NDEBUG` before `<cassert>` so assertions stay active in Release builds):

- `AltTabLayoutTests` (`tests/AltTabLayoutTests.cpp`) - layout/position/scale parsing, migration, and Dock geometry
- `AltTabThemeTests` (`tests/AltTabThemeTests.cpp`) - appearance mode migration, palettes, accent blending, contrast, and DPI metrics
- `AltTabMonitorTests` (`tests/AltTabMonitorTests.cpp`) - monitor placement resolution and disconnect fallback
- `AltTabBehaviorTests` (`tests/AltTabBehaviorTests.cpp`) - startup task SDDL/ACL, single-instance mutex handoff, search input handling, cleanup state, and Unicode string helpers

### Code Style & Formatting

- **Formatter**: `clang-format` configured in `.clang-format`
- **Format**: `clang-format -i <file>`
- Key settings: 4-space indent, 120-character column limit, left pointer alignment, and intentional include ordering.

## Architecture & Key Components

### Core Application Flow

1. **Entry Point** (`source/AltTab.cpp`) - Enforces single-instance mutex, initializes COM/global state, creates the hidden main tray window, reconciles startup elevation flags, and installs the low-level keyboard hook
2. **Switcher Controller** (`source/AltTabWindow.cpp/h`) - Controls window enumeration, UWP process/icon resolution, filtering, selection, input, context menus, tooltips, and foreground activation
3. **Keyboard Hook** (`LLKeyboardProc`) - Captures Alt+Tab, Alt+Backtick, Alt+Ctrl+Tab, and active switcher shortcuts
4. **Settings** (`source/AltTabSettings.cpp/h`) - Loads, saves, migrates, and validates INI configuration plus the Settings dialog
5. **Theme/Rendering** (`AltTabTheme`, `AltTabWindowRenderer`, `AltTabMenu`) - Resolves palettes/DPI metrics, applies DWM chrome, and owner-draws native controls and menus

### Key Files by Responsibility

| File | Purpose |
| --- | --- |
| `source/AltTab.cpp/h` | Entry point, global state, keyboard hook, tray icon, startup, and elevation handling |
| `source/AltTabMonitor.cpp/h` | Monitor enumeration, friendly labels, persistent identities, DPI, and placement resolution |
| `source/AltTabLayout.cpp/h` | Layout/position/scale parsing and deterministic Dock geometry |
| `source/AltTabWindow.cpp/h` | Switcher controller, window enumeration, UWP/MSIX resolution, filtering, selection, input, and activation |
| `source/AltTabTheme.cpp/h` | Appearance modes, system theme/accent detection, palettes, DPI metrics, and DWM chrome |
| `source/AltTabWindowRenderer.cpp/h` | GDI switcher/search/row/Dock rendering and visual-resource ownership |
| `source/AltTabMenu.cpp/h` | RAII owner drawing for native tray and window popup menus |
| `source/AltTabSettings.cpp/h` | INI parsing, serialization, migration, defaults, validation, and Settings dialog |
| `source/Logger.cpp/h` | Optional log4cpp wrapper (`AT_LOG_*` macros) |
| `source/fuzzywuzzy.cpp/h` | Fuzzy string matching |
| `source/Utils.cpp/h` | Win32 process, window, Task Scheduler, single-instance, and elevation utilities |
| `source/GlobalData.cpp/h` | Global settings instance and shared state declarations |
| `source/Tooltips.h` | Custom tooltip structures |

### Configuration System

- **Settings file**: `AltTabSettings.ini` in the application directory
- **Sections**: `[Appearance]`, `[Hotkeys]`, `[SearchString]`, `[ListView]`, `[General]`, `[MouseHover]`, `[Backtick]`, and `[ProcessExclusions]`
- **Appearance**: `Mode=System|Light|Dark|Custom`; a missing key migrates an existing INI to `Custom`
- **Monitor placement**: `SwitcherMonitor=Automatic` or a persistent monitor device path; unavailable fixed monitors fall back to primary without losing the saved choice
- **Switcher layout**: `SwitcherLayout=Dock|List`; missing legacy keys resolve to `List`
- **Dock options**: `DockPosition=LowerThird|Center` and `DockScale=Default|Small|ExtraSmall`; both affect Dock only
- **Colors**: hexadecimal RGB values such as `0xFF0000`
- **Font styles**: `normal`, `italic`, `bold`, or `bold italic`
- **Reload**: tray menu -> `Reload AltTabSettings.ini`

### Window Enumeration & Process Groups

- `SimilarProcessGroups` groups related executables, using `process1.exe/process2.exe|process3.exe/process4.exe` syntax.
- Alt+Backtick switches within the current group; Alt+Tab switches across all windows.
- `ProcessExclusions` hides specified processes.
- `EnumWindowsProc()` resolves `ApplicationFrameWindow` hosts to the real UWP child PID, process name, and executable path (`QueryFullProcessImageNameW`), so grouping, exclusions, tooltips, and file actions target the actual app instead of `ApplicationFrameHost.exe`.

### Global State Variables

```cpp
HWND g_hAltTabWnd;
HWND g_hFGWnd;
HWND g_hMainWnd;
HWND g_hSettingsWnd;
HHOOK g_KeyboardHook;
AltTabSettings g_Settings;
```

### Settings Access Pattern

```cpp
extern AltTabSettings g_Settings;
```

### Window Messages

```cpp
UINT const WM_USER_ALTTAB_TRAYICON = WM_APP + 1;
```

### Logging

Logging is optional and enabled only when the CMake `ALTTAB_ENABLE_LOGGER` option is enabled (`_AT_LOGGER`). Usage follows the printf-style macros in `source/Logger.h`: `AT_LOG_INFO(...)`, `AT_LOG_WARN(...)`, `AT_LOG_ERROR(...)`, `AT_LOG_DEBUG(...)`, `AT_LOG_ALERT(...)`, and `AT_LOG_TRACE`.

## Critical Win32 & Security Invariants

Preserve these invariants when editing switcher, elevation, or Win32 lifecycle code:

- **UWP / AppContainer window activation**: `ShowAltTabWindow()` and `ActivateWindow()` escalate through `SetForegroundWindow` -> `AttachThreadInput` to the actual foreground thread + `BringWindowToTop` -> `SwitchToThisWindow` -> `SendInput` (`VK_MENU`) unlock fallback. Do not simplify this back to `SetForegroundWindow` alone or switching away from UWP apps (Settings, Sticky Notes) will fail.
- **UWP / MSIX icons**: `AddBestIcon()` resolves real packaged app icons via AUMID (`SHGetPropertyStoreForWindow` / child `CoreWindow` PID + `GetApplicationUserModelId`) and `shell:AppsFolder\<AUMID>` (`IShellItemImageFactory`) with in-memory caching for both Dock and List layouts.
- **Safe process termination**: Always terminate through `TerminateWindowProcess()` rather than raw `TerminateProcessEx()`. If a UWP window's child PID cannot be resolved and still points to `ApplicationFrameHost.exe`, it falls back to `WM_CLOSE` so all other open UWP apps are not killed.
- **Non-blocking window close**: `ATCloseWindow()` must use asynchronous `PostMessageW(..., WM_SYSCOMMAND, SC_CLOSE, 0)` rather than blocking `SendMessageW`, so hung windows or save dialogs cannot freeze the UI thread or trip Windows' `WH_KEYBOARD_LL` hook timeout.
- **Clipboard & tooltip lifetime**: `CopyToClipboard()` must open the clipboard using persistent `g_hMainWnd` (since `DestroyAltTabWindow()` runs first). Custom tooltips store text in a persistent `std::wstring` (`g_TooltipText`) and only schedule a timer when `duration > 0`.
- **Single-instance & tray cleanup**: Startup enforces `Local\AltTab.SingleInstance` with a `--relaunch` wait handoff. Exit, restart, and elevated relaunch paths must remove the tray icon (`DestroyWindow(g_hMainWnd)` or `NIM_DELETE`) and never destroy shared `LoadIcon()` handles.
- **Startup task security**: `CreateAutoStartTask()` updates tasks in place (`TASK_CREATE_OR_UPDATE`) using `ALTTAB_TASK_SECURITY_DESCRIPTOR` (SYSTEM, Administrators, owner only — never an `Everyone` ACE). Startup queries (`IsRunAtStartup()`, `IsAutoStartTaskActive()`) must remain read-only.
- **Unicode string helpers**: Wide string case-folding must use `std::towlower`/`std::towupper`, and narrow `char` helpers must cast to `unsigned char` before `std::tolower`.

## Common Tasks

### Adding a New Settings Option

1. Add the field and default value to `source/AltTabSettings.h`.
2. Parse it in `source/AltTabSettings.cpp`.
3. Serialize it in the save path.
4. Extend `IsValid()`.
5. Add a Settings dialog control in `source/AltTab.rc` when needed.
6. Add migration/parse coverage to `AltTabLayoutTests`, `AltTabThemeTests`, `AltTabMonitorTests`, or `AltTabBehaviorTests`.

### Modifying Window List Filtering

Main enumeration and filtering live in `GetAltTabWindows()` and `EnumWindowsProc()` in `source/AltTabWindow.cpp`. Fuzzy matching is in `source/fuzzywuzzy.cpp`; process grouping and exclusions are parsed in `source/AltTabSettings.cpp`.

### Handling Keyboard Shortcuts

The low-level hook (`LLKeyboardProc` in `source/AltTab.cpp`) and switcher input handlers (`source/AltTabWindow.cpp`) handle Alt+Tab, Alt+Shift+Tab, Alt+Backtick, Alt+Shift+Backtick, Alt+Ctrl+Tab, Delete, and Shift+Delete according to the settings flags.

### Running as Administrator

Elevation and Task Scheduler helpers live in `source/Utils.cpp`. Elevated AltTab may be required to control elevated applications.

## Known Limitations

- Hotkeys do not work for an elevated foreground application unless AltTab also runs elevated.
- The switcher opens on the foreground window's monitor by default, or on a fixed monitor selected in Settings; it does not span or combine monitors.
- Some highlight colors are configurable only through the INI file.

## Resource Files

- `source/AltTab.rc` - Dialogs, strings, icons, and version information
- `source/resource.h` - Resource identifiers
- `AltTab.chm`, `ReadMe.txt`, and `ReleaseNotes.txt` - Packaged user documentation

## Version Tracking

- **Format**: `MAJOR.MINOR.PATCH.BUILD`
- **Input**: `project(... VERSION ...)` in `CMakeLists.txt`
- **Generated output**: CMake generates `version.h` in the build tree
