# Oxygen Theme Engine v1 — integration draft

## Try the integrated editor

In a built OxygenGram client, open Settings → Chat Settings → Oxygen Theme Studio. The editor opens with the locally active bundle. Changes are staged in the sample preview until Apply theme; Cancel does not replace the active bundle. Reset to defaults followed by Apply removes the overrides. The editor uses English strings in this draft.

Implemented source paths:
- Four preset configurations (Default, Windows 10, Windows 7, Liquid Glass) and live sample preview.
- Five ordinary peer avatar shapes through Ui::ValidateUserpicCache, including empty initials. Existing forum/monoforum shapes are preserved. Other avatar painters (video avatars, special system icons, and direct image generation paths) are not yet covered.
- Local chat photo override in the shared SectionWidget background painter. The image covers the chat area and is local-only; clearing the override restores the original Telegram background, including any per-chat theme.
- Sidebar photo via a tinted cached texture brush in Dialogs::InnerWidget. The 640-logical-pixel tile repeats vertically; active/selected rows retain the original palette. Row scroll caching is bypassed while the photo is active and cleared when the theme revision changes.
- Active theme is written atomically to tdata/oxygen-active.oxygen-theme under the working profile directory; invalid or missing files fall back to defaults. The theme is shared across accounts in that local profile. It is not encrypted, synced, or sent to Telegram.
- Versioned .oxygen-theme JSON with embedded images; not ZIP and not a released compatibility promise.

## Deliberate limitations

The four presets now also drive a scoped CPU material renderer in the real chat UI: dialog list/chrome, header, composer/reply background, main menu background, ordinary solid bubbles, active-dialog accent marker, and the normal send button. Default with no overrides keeps the original painter. Bubble radius is applied to individual solid bubble corners and clamped to piece dimensions; pattern and torn-edge masks deliberately keep the original renderer. Outgoing bubble tint and opacity are bounded for existing text contrast; selected bubble colors are retained. The material surface uses a cached downsample/upsample blur of LOCAL photographs, tinted gradients and bounded opacity, not live OS backdrop capture or GPU refraction. Popup menus, system window chrome, other buttons, media masks, and global Telegram palette are not replaced. The sample preview is not a real chat. Integration is source-level until a full client is built and exercised. Profile/branding isolation from official Telegram remains separate work.

## Validation

Standalone Qt 6 build:
```sh
cmake -S tools/oxygen-theme-studio -B build-oxygen -DCMAKE_BUILD_TYPE=Debug
cmake --build build-oxygen --parallel 2
ctest --test-dir build-oxygen --output-on-failure
```

Tests cover preset JSON round trips, avatar mask pixels and high DPI, invalid config, bundle round trip, malformed JSON, default passthrough, distinct material textures, surface and geometry cache reuse/invalidation, bubble contrast, local photo blur and bounded corner geometry. The new GitHub Actions workflow builds and runs these on Ubuntu. It does not compile the full Telegram client. Full integration still needs a Debug client build and real UI checks: all five shapes, photo apply/clear, cancel, restart, multiple accounts, light/dark palette, scrolling/search, forum avatars and no-override baseline. Do not merge before those checks.

No Telegram protocol, account authorization, call, or storage-format changes.

## Material engine review checklist

- Compare Default with no overrides to upstream, and switch all four presets without restart.
- Check incoming/outgoing, selected, grouped, short and RTL messages; pattern/torn bubbles must keep upstream appearance.
- Test photo and no-photo sidebar, search, active rows, main menu, send button, header and reply/compose panels at 100–200% scaling.
- Check theme revisions, window resizing and memory/CPU while scrolling. Each surface cache is capped at 1536×1536 pixels; effects are recomputed on cache miss only. The bubble renderer caches 32 local geometry/shadow paths and 12 palette-aware colors.
- The blur slider is a downsample/upsample approximation; low opacity requests are clamped for readability. Full Qt client compilation and UI verification remain required.

## Windows x64 test build

The OxygenGram Windows workflow uses one AMD64 Debug configuration on a standard GitHub-hosted Windows runner instead of the upstream six-job matrix/Depot PR runner. It uses upstream dependency preparation and TEST ONLY API credentials. Auto-update and crash reporting are disabled for this fork's test package. The artifact is published only after the full client build and PE AMD64 validation succeed. It includes the executable, adjacent DLLs (if any), a launcher that passes a separate local working directory and -noupdate, license notices and source revision/hash information. Extract and use Start-OxygenGram.cmd, not the inner Telegram.exe. Close the official client first; full branding and OS integration isolation are not complete. This is not a public release, login is not guaranteed with test credentials, and runtime validation is still required. No test artifact has yet been confirmed available as of the workflow change.

## Source review hardening

Theme import now checks PNG/JPEG signatures before choosing a decoder, caps both dimensions and pixel count, rejects oversized base64 before decoding, rejects non-opaque accent values, and strips image metadata on import. Export can fall back to JPEG for opaque large images or downscale transparent images within the existing per-asset cap. Apply reloads the stored representation so restart is consistent. Surface caches are released on theme apply and Default passthrough. Empty-avatar cache resets the image format/DPR before painting. Added regression checks. These are source-review findings, not claims of observed full-client compiler errors.

## OxygenGram CI policy

During the Windows bring-up, full Windows x64 and standalone Theme Studio run automatically on pull requests and relevant pushes to dev, with branch-scoped concurrency. The feature branch push no longer creates a duplicate build. Linux, macOS, macOS Packaged, and Snap full builds are manual opt-in, with standard GitHub-hosted runners and six-hour timeouts. Manual dispatch requires the workflow to exist on the default branch. The inherited Telegram release/signing/publishing, specialized Depot gates, and repository maintenance jobs are guarded against execution in foit23/OxygenGram. This intentionally pauses those upstream services; restore or replace them only when OxygenGram-specific infrastructure is ready. Base-branch event workflows (e.g. pull_request_target, schedules and release events) keep using the existing default branch definition until these changes are merged. Existing queued runs are not retroactively cancelled by editing workflow files. Cancel obsolete runs in Actions manually if necessary; keep the latest Windows x64 and Theme Studio jobs. Windows cache keys no longer restore arbitrary old dependency versions and the Visual Studio installation metadata is retained. The official upstream release workflow is not part of this test build. No secrets or repository-wide settings were changed.

## Windows branding and validation

The Windows desktop executable is now OxygenGram.exe; name, version resource, app GUID, single-instance GUID, primary AppUserModelID, shortcuts and default profile are separate. Existing Telegram portable/legacy folders are not migrated and Windows URL protocol registration is disabled to avoid taking over Telegram/TON links. The launcher continues to pass a separate test profile and -noupdate. Icons, localized text, all remaining OS integration, and other OS branding are not complete. Use test API credentials only for local testing, not distribution. The original protocol/core remains upstream.

The standalone CTest persistence executable runs four fresh child processes (write, read, reset, default) in a temporary directory to check serialized config and photos across process restarts. This is not a full client restart test. The synthetic benchmark paints 300 iterations per style, verifies surface/geometry cache reuse, reports wall/CPU time and cumulative peak RSS on Linux, and uploads a CSV in CI. Peak RSS is cumulative across styles and cannot be interpreted as per-style application RAM. The Windows ZIP includes Measure-OxygenGram.ps1 for sampling real process CPU (percentage of one logical core), working set and private bytes during a repeatable manual scenario. Run each style separately, with the same window and chat data, for 60 seconds; choose a different output filename for each style. No real measurements or full-client runtime validation are claimed before builds execute.
