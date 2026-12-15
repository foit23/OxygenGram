OxygenGram Windows x64 — experimental Debug build
==================================================

Extract the entire ZIP into a new directory. Start Start-OxygenGram.cmd.
Do not start bin\OxygenGram.exe directly. The launcher passes an isolated
working directory (%LOCALAPPDATA%\OxygenGram-Test\profile) and -noupdate.
Do not copy an existing Telegram tdata directory into this profile.
This unofficial client uses the Telegram Desktop core. Windows name, executable,
profile and primary shell IDs are separate; icons, translations and all OS
integration paths are not yet fully rebranded.
Close the official Telegram client before testing to avoid OS integration
conflicts. The binary is unsigned, not an installer and not a public release.
Auto-updates and crash reports are disabled at build time.

Uses upstream TEST ONLY API credentials. Login may be restricted or fail.
Use your own Telegram API credentials before any public deployment.
Never distribute this test build as a stable client.

Check Settings -> Chat Settings -> Oxygen Theme Studio. Test Default,
Windows 10, Windows 7 and Liquid Glass; avatar shapes; local photos;
Apply/Cancel/Reset; import/export; restart persistence. The current theme
engine is scoped to selected UI paint paths, not all controls.

BUILD-INFO.txt identifies the source commit and SHA256 of the executable.
Full Windows runtime smoke tests are still required.

Optional: run Measure-OxygenGram.ps1 after opening the client to record
CPU, working set and private bytes during a repeatable manual scenario.
