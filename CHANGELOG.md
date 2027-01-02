# Unreleased · Alpha 4 Juliet

- **Golf** reached the main menu on [PS3 hardware](docs/PS3-STATUS.md) and recorded controller input. The run ended during window cleanup.
- **Hotel** mapped Cross to confirm, added a local pilot profile with the PS3 keyboard and implemented missing exit handling.
- **India** added movie read-ahead, frame timing and direct USB logging with an internal storage fallback.
- **Juliet** added an experimental 848×480 city view and a 640×480 option. The desktop harness reached flight at both widths. PS3 gameplay testing is pending.

# v0.1.0-alpha.4

Independent HEN title SCPC00004. See [testing instructions](docs/HEN.md). This package reuses the verified alpha.3 lift and rebuilds the two affected game units and platform services. It does not include a Windows patcher or a modified game executable. The full source build applies patches/apply-scx.py after the widescreen hooks. SHA-256 and call-site counts guard against modifying another build.

## SimCopterX adaptations

Reference [SimCopterX Version4, GameData.cpp](https://github.com/jgottula/SimCopterX/blob/c66147e06263a6bc064a73430abb2fa9faa92e1d/SCXLauncher/GameData.cpp). The patches implement the observed behaviors in portable C. No upstream launcher or patcher code is bundled.

- CreateSleepFunction at 0x004309CE. All three lifted copies pause after the outer message poll, preserving the guest result. The delay is 1 ms for this test. SimCopterX allowed a configurable duration. Real time spent waiting is recorded.
- CreateDDrawPaletteFunction at 0x0041CD7F. Both copies force fallthrough to the existing GetSystemPaletteEntries route while retaining the original condition for telemetry and the disabled mode. The PS3 compatibility layer supplies palette entries.
- No other SimCopterX changes are applied. In particular this experiment does not address the emergency ramp, damage, Sims rendering or hardware startup. The referenced branch did not supply those fixes.

The host tests used accelerated movies and synthetic controls. The host city test exits at a scripted checkpoint. Neither benchmark estimates PS3 FPS. Original assets, the unmodified PC executable and game-derived build products remain local during compilation.

# v0.1.0-alpha.3

- Switched to RSX transfer scaling after the indexed shader produced vertical stripes in RPCS3 OpenGL. Leave RSX_INDEXED absent from USRDIR for normal use.
- Added version identification to boot checkpoints, runtime log, XMB title and setup screen. Title ID SCPC00001 is unchanged.
- Log directional and face button changes to help diagnose input issues.
- Added scripts/check-menu.sh. It tests the desktop controls and menu, including the change in selection lamps.
- Reuse the prepared Classics SC_DATA from alpha.2. USB is read directly. This version does not automatically install the folder.

## Build details

The distributed test package links the 110 cached PPU game objects with rebuilt platform services. The desktop test uses cached host game objects with the updated runtime. Neither build repeats the x86 lift. See docs/history/v0.1.0-alpha.3 for evidence.

## Menu verification

RPCS3 0.0.44-20806 with 4.93 firmware, PPU static interpreter and Mesa llvmpipe OpenGL displayed the menu at 1280x720 using internal SC_DATA. The emulator keyboard handler on controller port 1 received Down and Up. The selection moved from New Career Game to Open Career Game and back. Runtime reached the menu at about 43 seconds after main. Both movie streams completed. The audio device failed to open. Missing first-run CFG files and XWHOA.WAV did not prevent the menu. Available RAM after graphics initialization was 7464 KiB. The run ended after input verification. No physical console, USB, real gamepad, career play or clean shutdown result is claimed.
