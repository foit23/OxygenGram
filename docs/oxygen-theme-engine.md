# Oxygen Theme Engine v1 — foundation

This draft keeps Telegram's networking, authentication, storage and calls untouched.

Implemented in this slice:
- Four preset configurations (Default, Windows 10, Windows 7, Liquid Glass).
- Five vector avatar shapes.
- Local PNG/JPEG photo loading with byte/pixel limits.
- A versioned single-file .oxygen-theme bundle (JSON with embedded PNG assets).
- A standalone Qt Widgets preview component.

The JSON bundle is intentionally used for the initial prototype instead of ZIP: no archive extraction or external paths. This is a draft format, not a released compatibility promise.

Not yet wired into Telegram: settings navigation, persistence, palette application, actual avatar cache invalidation, chat/sidebar painters, editor controls, blur and GPU effects. Preview is a simplified rendering, not the real chat UI. Photos stay local. No claim of compilation or runtime validation.

Next: add a standalone build/test target, wire the settings editor, integrate the real rendering paths and validate Default against upstream. Test malformed bundles, oversized images, all shapes, DPI, theme switching and restart persistence before merge.
