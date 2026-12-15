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

The four presets, accent, bubble radius, opacity and blur do not yet change the real Telegram UI globally. Blur/refraction are not implemented. The sample preview is not a real chat. Photo and ordinary avatar integration is source-level until a full client is built and exercised. Profile/branding isolation from official Telegram remains separate work.

## Validation

Standalone Qt 6 build:
```sh
cmake -S tools/oxygen-theme-studio -B build-oxygen -DCMAKE_BUILD_TYPE=Debug
cmake --build build-oxygen --parallel 2
ctest --test-dir build-oxygen --output-on-failure
```

Tests cover preset JSON round trips, shape geometry and mask pixels, high-DPI mask, invalid config, image bundle round trip and malformed JSON. The new GitHub Actions workflow builds and runs these on Ubuntu. It does not compile the full Telegram client. Full integration still needs a Debug client build and real UI checks: all five shapes, photo apply/clear, cancel, restart, multiple accounts, light/dark palette, scrolling/search, forum avatars and no-override baseline. Do not merge before those checks.

No Telegram protocol, account authorization, call, or storage-format changes.
