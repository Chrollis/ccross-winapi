# CCross

CCross is a Windows crosshair overlay with a C23 rendering core, a Win32 host,
and a Vue + Fluent UI settings interface running in WebView2.

## Requirements

- Windows 10 or newer
- Microsoft Edge WebView2 Runtime
- CMake 4.0+, Ninja, and Clang or MSVC
- Node.js and npm
- .NET SDK for MSI packaging

The first CMake configure downloads the WebView2 headers used by the pinned
`webview` submodule.

## Build

```powershell
npm install
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake builds the Vue workspace and copies its standard Vite output to
`build/src/app/ui`. At runtime the installed `ui` folder is mapped to
`https://ccross.local/`, and WebView2 opens
`https://ccross.local/index.html`. No development server or Node runtime is
needed.

Run the application:

```powershell
.\build\src\app\ccross_winapi.exe
```

Closing the main window hides it to the notification area. Use the tray icon
to reopen the settings window or choose `Exit` to stop the overlay process.

## Configuration

The INI file is stored in the per-user writable directory:

```text
%APPDATA%\Chrollis\CCross\ccross.ini
```

The file is created on first launch. Image paths are optional and default to
an empty string; CCross does not ship a default crosshair image. Selected
images are decoded with WIC.

## MSI

```powershell
.\packaging\build-msi.ps1
```

The installer is written to `build/packages/CCross-0.1.0-x64.msi`. It installs
the executable and the static `ui` directory for all users and creates a Start
menu shortcut.

## Layout

- `src/core`: surface, pixel blending, continuous antialiased rendering, vector
- `src/app`: Win32 host, overlay, target tracking, configuration, WebView bridge
- `ui`: Vue 3 + TypeScript + Fluent UI settings interface
- `tests`: core and Win32 behavior tests
- `packaging`: WiX MSI definition and build script
