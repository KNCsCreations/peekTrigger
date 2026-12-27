# peekTrigger

> Have a TV connected to your PC that's turned off, and your app somehow wandered off into the blackness? Now you can use **peekTrigger** to find and retrieve your lost window quicker and easier than ever before.

A lightweight, native Windows Picture-in-Picture (PiP) overlay that shows a live mirror of any monitor in the bottom-right corner at the press of a global hotkey.

Built with pure Win32, Direct3D 11, and DXGI Desktop Duplication — no heavy runtimes, no bloat, and zero CPU/GPU usage while hidden.

## Download

Grab the latest standalone **`peekTrigger.exe`** from the **[Releases](https://github.com/KNCsCreations/peekTrigger/releases)** page.

No installation is required — just run `peekTrigger.exe`. It sits quietly in your system tray until you trigger it.

## Features

- **Global hotkey toggle** — Defaults to `Ctrl + Alt + M`. Fully customizable from Settings (`Ctrl`, `Alt`, `Shift`, `Win`, and `F1–F24` supported).
- **Low overhead** — Completely idle when hidden. Uses GPU-accelerated **DXGI Desktop Duplication + Direct3D 11** with a 4-tap supersampling shader for sharp downscaled text, and falls back to GDI automatically if DXGI is unavailable.
- **True click-through mode** — Let mouse clicks pass straight through the overlay to windows or games underneath (`WS_EX_LAYERED` + `WS_EX_TRANSPARENT` using a compatible `DXGI_SWAP_EFFECT_DISCARD` swap chain).
- **Smart multi-monitor support** — Detects display positions (`left`, `right`, `top`, `bottom`), preserves aspect ratio (including portrait/rotated monitors), and lets you display the preview on your primary monitor, the monitor under your cursor, or a specific screen.
- **No hall-of-mirrors loop** — Excludes the overlay itself from screen capture (`WDA_EXCLUDEFROMCAPTURE`).
- **Tabbed Settings & multi-language UI** — Clean **Preview** and **Settings** tabs, defaulting to English with built-in support for 12 languages (English, Čeština, Deutsch, Español, Français, Italiano, Polski, Português, Русский, Українська, 日本語, 中文).
- **Customizable appearance** — Adjustable width (`160–1280 px`), corner margin, opacity (`25–100%`), FPS cap (`15 / 30 / 60`), cursor indicator, always-on-top toggle, and rounded corners on Windows 11.
- **Clean AppData config & optional autostart** — Saves settings in `%APPDATA%\peekTrigger\settings.ini` (keeps the executable folder clean) and supports optional launch on Windows sign-in.
- **Per-Monitor DPI v2 aware** — Crisp rendering across mixed-DPI setups.

## Controls

| Action | Behavior |
| --- | --- |
| `Ctrl + Alt + M` *(configurable)* | Show / hide the live preview |
| **Tray icon left-click** | Show / hide the live preview |
| **Tray icon right-click** | Open quick menu (monitor, size, click-through, Settings, Exit) |
| **Mouse wheel on preview** | Resize while keeping the bottom-right corner anchored |
| **Drag preview** | Temporarily reposition anywhere on screen |
| **Double-click preview** | Hide the preview |
| **Right-click preview** | Open quick menu |

*(Mouse interactions on the preview are disabled while click-through mode is enabled — use the tray icon or hotkey instead.)*

## Command-Line Flags

- `--settings` — Open the Settings window immediately on launch
- `--show` — Show the live preview immediately on launch
- `--selftest` — Run diagnostics (monitor detection, capture backend, click-through & opacity checks)

## Building from Source

Requires **MinGW-w64 (UCRT x86_64)** with `g++` and `windres` in `PATH`:

```bat
build.bat
```

This produces a standalone, statically linked `peekTrigger.exe`.

## License

Licensed under the [MIT License](LICENSE). Feel free to open an issue or pull request if you run into a bug or want to suggest an improvement.
