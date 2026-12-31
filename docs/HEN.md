# SimCopter PS3 v0.1.0-alpha.4 • HEN comparison

Install the PKG from the root of a FAT32 drive using HEN Package Manager → Install Package Files → Standard. Keep alpha.3 installed. Both builds use the same prepared Classics data. Alpha.4 checks its own SC_DATA, then alpha.3's internal SC_DATA, then USB000, USB001 and the full v12 install. No game data is included. Verify the selected path in both logs.

## Two runs

1. Start alpha.3 (SCPC00001), let both intros finish, press Down once, then Up once. Wait 10 seconds, then quit via the XMB if responsive. Note any freeze or display fault.
2. Repeat exactly on alpha.4 (SCPC00004) with the same settings and assets. Keep 4:3 and avoid skipping videos. The two titles have independent configuration files. If you can reach a city, repeat with the same city and actions on both.
3. After each run copy boot.log and the entire logs folder from /dev_hdd0/game/TITLE_ID/USRDIR/ to a separate folder named for that run. Save before relaunching. If there is no main log check /dev_hdd0/tmp/TITLE_ID.log. Replace TITLE_ID with the nine-character ID above.
4. Compare runtime.log files with the supplied tools/compare-logs.py using Python 3, or send both folders together. Compare each last startup marker, menu time, pad events, memory and any stop. The first launch may differ due to configuration creation. Repeat any difference before attributing it to a patch.

## Isolate an effect

For a tighter comparison use alpha.4 throughout. Put one ASCII digit in /dev_hdd0/game/SCPC00004/USRDIR/SCX_MODE.TXT before launching. Use plain text without a byte order mark. Remove the file for default operation.

| Digit | Behavior |
| --- | --- |
| 0 | Original logic with counters |
| 1 | Poll delay only |
| 2 | Palette change only |
| 3 | Both enabled, default |

The SCX boot line confirms the mode. polls counts outer message polls, messages counts nonempty results at this site, sleep_us is cumulative measured delay in microseconds. palette_hits counts visits. palette_overrides counts occasions where the original code would have taken a different path. Zero overrides means no branch changed through that sample. A missing SCX boot line means no evidence the runtime reached the patches. They begin after graphics and data selection. A hang earlier cannot be diagnosed as a timing improvement by this test.
