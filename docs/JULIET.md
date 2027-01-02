# Alpha 4 Juliet · v0.1.0-alpha.4j

Juliet uses SCPJ00410. It contains the full translated program and starts at the Classics CRT entry. It can also read SC_DATA under SCPF00406 or SCPC00404. It starts each session with the 848×480 city view enabled. Intros keep their source dimensions and menus stay at 640×480.

## Testing the wider view

1. Choose New Career Game and a city. Look for the extra horizontal view with the map on the right. The native 848×480 size keeps both full and half resolution scanlines aligned. It is slightly narrower than 16:9, so very slim side borders may appear.
2. To test standard width, relaunch and hold L2 and R2 at the main menu, then tap Cross once and release all buttons. The RSX transfer path shows WIDE OFF briefly. Each new button combination changes the selection once. Enter the same city and compare performance. The shortcut is disabled once the world loads.
3. Check runtime.log for the selected city projection and PACE records. A wider frame has 32.5% more pixels. The CPU scaling fallback fits the view within a 4:3 canvas and may show black bars.

The build applies tools/widescreen.py after the verified source split. The two hooks adjust world width and focal length. The link check requires both objects to reference sc_wide. To test the fallback with the desktop harness, add SC_TOGGLE_WIDE=1 to the flight check below.

## Install on HEN

1. Preserve any saves and configuration. You can leave other title IDs installed. Install the Juliet package from Package Manager with HEN enabled.
2. For USB, place SC_DATA directly at the root of a FAT32 drive and keep it connected. For HDD, put SC_DATA in /dev_hdd0/game/SCPJ00410/USRDIR/ after installing. Search order is Juliet HDD, USB000, USB001, then Foxtrot HDD and Delta HDD. Use one copy for a controlled test.
3. Check SC_DATA/INIT.DAT, STRINGS.DAT, VERSION.DAT and game/SIMCOPTER. Empty SC_DATA/CONFIG and TEMP are fine. Writable CONFIG and TEMP are created inside Juliet's USRDIR. Keep WIDESCREEN, CPU_SCALE and SCX_MODE.TXT absent for the first run.
4. Select the XMB title with Alpha 4 Juliet in its name. Let both intros play. Check Down and Up on the menu, then try a new career. Record the last screen and elapsed time. The guard attempts to exit after 120 seconds without a submitted frame. An idle screen may also trigger it.

## First run

Only EBOOT.BIN is installed under USRDIR. A priority-103 constructor attempts direct LV2 writes before main. The first two markers are PRE MAIN and MAIN ENTERED. The second write preserves the first successful write on each target. Check the timestamps before trusting logs from a previous run. An existing ENTERED directory can return a nonzero DIR value on later launches.

The detailed logger selects a writable destination during startup. The watchdog starts after a successful status write or detailed logger startup. A failure before the constructor or inaccessible storage may leave no logs.

## Release checks

Juliet retains the RSX transfer scaler and uses the existing aligned world surface. The build retains __sys_process_param, checks the LV2 ABI, import ranges, PPU descriptors, constructor registration, NPDRM metadata and SFO, extracts and compares the base package, runs package_finalize and checks the finalized package header and length. The SDK reader only supports extraction of the base package. Install JULIET.pkg. The PSL1GHT packaging and early logging approach was informed by https://github.com/kadorna1/DevilutionX-ps3/tree/ps3-port/Packaging/ps3.

## USB logs and frame timing

Plug in a writable FAT32 drive before launch. It can contain SC_DATA. Keep the drive connected until the game has exited to the XMB. Juliet tries these locations in order and shows the selected destination on the boot screen.

1. /dev_usb000/JULIET_LOGS/
2. /dev_usb001/JULIET_LOGS/
3. /dev_hdd0/game/SCPJ00410/USRDIR/logs/
4. /dev_hdd0/tmp/SCPJ00410-logs/

Send the USB folder and SCPJ00410.TXT from the USB root. The text file records early startup even if the detailed logger never opens. The HDD status file and step directories remain available as secondary diagnostics. File selection happens once at launch. Disconnecting the drive during play can lose logs or interrupt game data reads. Existing logs rotate to .previous on launch.

In runtime.log, STREAM identifies each movie, its source rate and whether read-ahead started. Juliet reads four 256 KiB chunks ahead per stream on a worker thread when resources allow. STREAM read times include the wait and memory copy. PACE summarizes 60 intervals between submitted frames with mean and maximum microseconds and a count above 55 ms. The first sample includes startup panels. Interpret results relative to source cadence. Intro frames are 50 ms apart and the menu background advances every 71 ms. The menu and game can submit frames independently of the background animation.

Routine log writes are buffered and flushed every two seconds by the watchdog thread. A hard reset may lose recent data. Startup messages and warnings flush immediately. The in-memory trace samples frequent translated calls and imports, skips repetitive timer samples after startup, and retains frame markers. Full trace snapshots are written on explicit flushes, serious errors, watchdog warnings and clean exit. File misses still appear in runtime.log and file_access.log.

Run bash scripts/test-juliet.sh to check target selection, rotation and watchdog behavior. Run bash tests/juliet_io.sh with prepared game data in build/full/pkg/USRDIR for byte comparisons of both intros and MENUSKY. The normal desktop build uses synchronous reads. Compile full/movie.c with -DSC_TEST_AHEAD to exercise the console buffering code on a host.

Run python3 tools/juliet-trace.py path/to/recent_trace.log to print the last events. The optional second argument is a local build/full/imports.inc for API names.

## Rebuilding

Use the root build instructions with your own authorized media. To include custom artwork set SC_ICON to an absolute path to a 320×176 PNG. Otherwise the SDK icon is used. Run bash scripts/test-juliet.sh for the logger and bash scripts/test-source.sh for source checks. For a local native source input, scripts/from-native.sh takes the original machine-generated gen directory, lift_stats.json and the matching Classics executable. It validates the split source against the manifest and compiles every unit in an empty build directory. Game data remains separate. Neither generated game source nor proprietary game objects are included here.

## Juliet startup evidence

Use one fresh install of SCPJ00410 for the game. No other title is required. Run python3 verify-data.py /path/to/SC_DATA to check all 672 files in this distribution. The two empty directories in the ZIP are optional. The build uses size optimization on every translated PPU unit.

Under USRDIR, steps/ contains empty directories marking startup progress. On launch the program tries to remove its previous empty markers. Capture the folder listing before restarting. A failed directory operation or old nonempty folder can leave incomplete or stale results.

| Marker | What the application reached |
| --- | --- |
| 01_MAIN | Entered main and created the first marker |
| 02_LOG | Finished attempting detailed logging |
| 03_RSX | About to initialize video |
| 04_VIDEO | Video initialization returned success |
| 05_DATA | Required data paths passed initial checks |
| 06_CRT | Initial data hash passed and game startup is about to run |
| 07_WINMAIN | Entered the original WinMain |
| 08_MENU | Reached the menu frame hook |
| 09_EXIT | The game runtime returned |
| ERROR | A handled error occurred |

The panel shows the stage and free system memory. HDD, TMP, USB0 and USB1 show 1 if any complete startup write succeeded on that target. LOG shows whether the detailed logger opened. HDD RC is the initial title-directory write result in hexadecimal. Zero means success. Without working video, the startup markers and logs may still exist.

## Host flight check

The included distribution has seven base conversions, the first large career introduction and ten MOVIE variants. Other cities may skip optional cinematics. Recreate the additional eleven conversions with python3 career-media.py after preparing the base data. Run python3 verify-data.py from the source root.

To reproduce the flight check, point build/full/pkg/USRDIR at a writable copy of the prepared data, run SC_FAST_MOVIES=1 bash build/full/host_all.sh from the source root, then run the following from build.

    SC_WAIT_WORLD=1 SC_TRY_GAME=enter SC_CONFIRM=1 SC_TIMED=1 SC_FAST_MOVIES=1 timeout 150 full/host_all full/pkg/USRDIR/INIT.DAT

This test waits until the world is active before sending the boarding command. It deliberately ends at GAME PROBE after holding collective for at least 16 seconds. The final image is full/hostlogs/air.ppm. Timing and performance are host-only. A failed read of XWHOA.WAV occurs on this disc and does not prevent flight.

## Pilot profile and career test

Press Triangle at the main menu for the native PS3 keyboard. Use up to 16 English letters or digits. Confirm, release all buttons, then press Triangle again to check the saved name. Cancel keeps the old profile. The name is stored in Juliet USRDIR/PILOT.TXT and shown at startup. This optional profile is separate from career save files. Keyboard events appear under PILOT in runtime.log.

Use Cross or Start to choose New Career Game. Select a city and confirm with Cross. Circle sends Escape and exits from the main menu. Select switches to flight bindings. The desktop test uses Cross twice, then Select, Triangle and R2. Run bash tests/pilot.sh for the keyboard lifecycle simulation. Hardware testing is required for system dialogs.
