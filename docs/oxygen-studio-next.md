# Oxygen Theme Studio — next iteration

This feature branch is stacked on PR #1. It is not a replacement for the current Windows build. No new PR is opened until the first build has finished and this branch has been reviewed.

## Editor and themes

The native Qt dialog has separate Style, Layout, Colors, Photos and Library tabs, a live sample chat, numeric slider labels and Apply/Cancel/Reset. The library stores up to 64 independently named snapshots in the current profile's tdata/oxygen-themes directory (standalone studio uses its own app-local directory). It uses UUID filenames, an atomic index, bounded thumbnails, favorites, explicit loading, duplication and confirmed deletion. Writes are serialized by a lock; a malformed index is not overwritten. Saving to the library is independent of Apply; Cancel does not undo a saved library snapshot. Import loads a draft, export saves that draft. Nothing is uploaded. Russian and English are selected from the system locale or OXYGEN_LANGUAGE=ru/en before opening the app.

Version 2 themes retain version 1 read compatibility. Old v1-only clients cannot read v2 exports. The new font family/size, padding and avatar dimensions are intentionally sample-preview-only, pending integration with Telegram's layout metrics. Incoming/outgoing bubble colors, shadow strength and border are connected to the existing normal solid-bubble paint path; selected/patterned/torn bubbles retain upstream colors/masks. Sidebar/header tints are restrained to avoid drastic palette changes. Existing photo, shape and material overrides are retained.

## Brand

Oxygen mark: rounded midnight square, cyan/blue open oxygen orbit, bright dot. Includes scalable SVG, native Qt painter, 16–128 px multi-resolution Windows ICO, window icon, branded welcome cover and title. The real startup splash, all tray icons, installer, remaining translations and macOS/Linux application identifiers are not implemented. Avoid forcing a splash into initialization before runtime validation.

## Local Windows x64 build

Install Git, Python 3, a current CMake version supporting Visual Studio 2026, Visual Studio 2026 with Desktop development with C++, MSVC 14.44 and Windows SDK 10.0.26100.0. Use a short local checkout path in a dedicated build folder with sufficient free disk space. Upstream preparation downloads/builds third-party libraries beside the checkout; it can be time-consuming. No global installation or disk cleanup is performed by the script.

```powershell
git clone --branch feature/oxygen-studio-next --recursive https://github.com/foit23/OxygenGram.git
cd OxygenGram
powershell -NoProfile -File tools/oxygen-windows-test/Build-OxygenGram.ps1 -Jobs 2
```

If local execution policy blocks it, review the script and run it using a permitted local PowerShell policy. Use -SkipPrepare only when compatible libraries have already been built. The script configures Debug with test API credentials, disabled updater/crash reports and LTO off; it checks the native command exit codes and prints the executable SHA256. The expected binary is out/Debug/OxygenGram.exe. Use a dedicated test profile; do not copy Telegram tdata. Test credentials are limited, not for distribution.

## Verification

New standalone CTest exercises v1 compatibility, v2 config validation, library save/load/duplicate/favorites/reopen/delete and malformed-index protection, thumbnails and invalid IDs, and both locale paths. Full native compile and GUI checks remain required. This branch is not pushed through a new PR or workflow dispatch while PR #1 is building. The local environment does not contain Qt SDK or Windows/MSVC, so compilation and PowerShell execution are not claimed.
