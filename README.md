# Portal 2 Online

A modernisation layer for **Portal 2** (Valve, 2011), used with the TwoFly launcher.
It sits on top of your own Steam copy of Portal 2 and never changes the game files.

> Status: **early skeleton (v0.1.0-dev)**. The launcher works; the plugin features are still stubs.

## Requirements
- Windows 10/11
- Steam, with **Portal 2 (AppID 620)** installed. Steam must be running: Portal 2 has Steam DRM,
  and this mod does not bypass it.

## What it does
- **Launcher** (`launcher/portal-2.exe`): finds Portal 2 through your Steam libraries
  (`appmanifest_620.acf`) or a folder you give it, and starts it with your window mode
  (windowed / borderless / fullscreen) and resolution. The launcher is DPI-aware (PerMonitorV2).
- **Settings** are kept in `Documents\My Games\Portal 2\config\launcher.cfg`;
  logs go to `Documents\My Games\Portal 2\logs\`.
- **Server plugin** (`portal2-online.dll`, 32-bit): the base for the game-side fixes.

Planned (stubs now): FOV/ultrawide fix, frame cap above 300, HUD/crosshair scaling,
version label in the main menu, saves/config in My Games, Host/Join with friends-only lobbies,
auto-update from GitHub releases.

## Launcher options
```
portal-2.exe [options] [-- extra portal2.exe arguments]

  --mode windowed|borderless|fullscreen   window mode (saved)
  --width N --height N                    resolution (saved; default = desktop)
  --game-dir PATH                         Portal 2 folder (saved; default = Steam library)
  --direct                                start portal2.exe directly, not via steam -applaunch
  --dry-run                               only print what would be started
  --test                                  windowed, muted, no input capture, 1280x720, nothing saved
  --version, --help
```

## Building
Needs Visual Studio 2022 (C++ desktop workload) and CMake 3.20+. Portal 2 is 32-bit, so build Win32:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release
```

## License
MIT, see [LICENSE](LICENSE). Portal 2 is © Valve Corporation; this project is not affiliated with Valve.
See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
