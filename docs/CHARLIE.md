# Alpha 4 Charlie · v0.1.0-alpha.4c

Charlie uses SCPC00403. It contains the full translated program and starts at the Classics CRT entry. It does not search the storage directories of other titles. It runs at a fixed 640×480 game resolution and retains the configured PS3 display mode. The CPU fallback shares the startup buffer. The build omits the wide and SCX source patches.

## Install on HEN

1. Preserve any saves and configuration. You can leave other title IDs installed. Install the Charlie package from Package Manager with HEN enabled.
2. For USB, place SC_DATA directly at the root of a FAT32 drive and keep it connected. For HDD, put SC_DATA in /dev_hdd0/game/SCPC00403/USRDIR/ after installing. Search order is Charlie HDD, USB000, USB001. Use one copy for a controlled test.
3. Check SC_DATA/INIT.DAT, STRINGS.DAT, VERSION.DAT and game/SIMCOPTER. Empty SC_DATA/CONFIG and TEMP are fine. Writable CONFIG and TEMP are created inside Charlie's USRDIR. Keep WIDESCREEN, CPU_SCALE and SCX_MODE.TXT absent for the first run.
4. Select the XMB title with Alpha 4 Charlie in its name. Let both intros play. Check Down and Up on the menu, then try a new career. Record the last screen and elapsed time. The guard attempts to exit after 120 seconds without a submitted frame. An idle screen may also trigger it.

## Collect before another launch

- /dev_hdd0/game/SCPC00403/USRDIR/boot.log and logs/ including .tmp and .previous files
- /dev_hdd0/tmp/SCPC00403.log and /dev_hdd0/tmp/SCPC00403-logs/ if present
- SCPC00403.log at the root of either connected USB drive

The first line should identify SCPC00403 and Alpha 4 Charlie. Boot logs are recreated on launch on writable targets. A missing first marker means either entry was never reached or no marker write succeeded. The app cannot record a loader failure before main. The 10-second warning measures heartbeat gaps separately from the 120-second guard. A process or OS lock can prevent logging or exit.

## Reading the trace

runtime.log contains boot stages, data selection, RAM, the first 64 calls through the import bridge, profile reads, and runtime errors. The registry reports absent keys. Optional files can be missing on first launch. The initial sampled trace is followed by numbered Charlie events. The recorder observes each translated function entry, import bridge entry and result, COM dispatch in the high address range, successful guest allocation and submitted flip. It retains the first 256 and most recent 2048 events, periodically refreshing the trace and recording errors and stage changes. Sequence gaps are expected. A crash can lose the last changes. Use the .tmp file if it contains a later snapshot. No per-instruction or continuous disk trace is claimed.

Run python3 tools/charlie-trace.py path/to/recent_trace.log to print the last events. The optional second argument is a local build/full/imports.inc for API names.

## Rebuilding

Use the root build instructions with your own authorized media. To include custom artwork set SC_ICON to an absolute path to a 320×176 PNG. Otherwise the SDK icon is used. Run bash scripts/test-charlie.sh for the logger and bash scripts/test-source.sh for source checks. For a local native source input, scripts/from-native.sh takes the original machine-generated gen directory, lift_stats.json and the matching Classics executable. It validates the split source against the manifest and compiles every unit in an empty build directory. Game data remains separate. Neither generated game source nor proprietary game objects are included here.
