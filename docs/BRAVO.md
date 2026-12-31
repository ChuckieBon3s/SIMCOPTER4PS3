# Alpha 4 Bravo hardware test

Version 0.1.0-alpha.4b reuses SCPC00004. Back up the existing USRDIR, including saves, CONFIG, logs and any internal SC_DATA, before installing. The PKG contains no external data. Use the same prepared Classics data as Alpha 4. Place SC_DATA/INIT.DAT directly under the USB root or use the internal path in the README. Older internal copies take priority over USB. Check the selected path in runtime.log.

The guest stays at 640×480. The console retains its selected output mode. The CPU fallback shares the startup RGB buffer and scales directly to the RSX display buffer. The indexed shader, FPS overlay and width toggle are disabled. Leave SCX_MODE.TXT absent for baseline testing. Both COPTER.CFG and INPUT.CFG map to USRDIR/CONFIG. An empty directory is valid on first launch.

Registry calls implement an empty registry. Unknown keys return file-not-found. There is no persistent registry or simulated installation key. Early function and API samples are more detailed. The guest allocator reports failures but retains its original allocation strategy.

## Test on HEN

1. Enable HEN, install the PKG and launch from XMB. Leave the intros running. Verify Down and Up at the menu.
2. If startup stalls, allow at least 120 seconds after the last submitted frame. A separate thread attempts process exit after 120 seconds without a frame. This can also trigger on a genuinely idle screen. The 10-second logger warning is diagnostic. A kernel lockup can prevent exit.
3. Before relaunching, copy boot.log and the entire logs directory from /dev_hdd0/game/SCPC00004/USRDIR/ including .tmp files. Check /dev_hdd0/tmp/SCPC00004.log and /dev_hdd0/tmp/SCPC00004-logs/ if needed. Report the last screen and whether XMB returned.
4. Compare RAM before and after graphics, the selected data path, WinMain and MENU FRAME markers. A missing CFG on first launch is expected.

## Build and validation

Use build.sh as documented in README. Set SC_ICON to an absolute path to your own PS3-compatible ICON0.PNG to include it. The private test package used the supplied icon and previously compiled game objects, with platform services rebuilt from this branch. A clean lift may differ from the cached objects. Re-run scripts/check-menu.sh with prepared data after building the host harness.

The host harness used accelerated movie timing. It reached MENU CHECK and produced different selection frames. The PPU symbol check matched 8062 functions. Hardware, the timeout exit, and sustained gameplay require further testing.
