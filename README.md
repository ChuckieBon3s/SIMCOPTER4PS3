# SIMCOPTER4PS3

![SimCopter PS3 helicopter over a neon skyline](docs/logo.png)

[Roadmap](ROADMAP.md) · [Contributing](CONTRIBUTING.md) · [Build history](CHANGELOG.md) · [Credits](CREDITS.md)

> **No game assets are included in this source repository. Bring your own game data.**  
> You need your own authorized copy of **SimCopter Classics 1.0.1.4**. The build tools read your local disc image and never download the game.

This experimental port translates the original PC executable from x86 instructions into C on your computer, then compiles that code for the PS3’s PowerPC processor. The installed application reads a separate `SC_DATA` folder from USB or internal storage.

**v0.1.0-alpha.4** targets PS3 HEN under title ID `SCPC00004`. This is a hardware test build. Startup, sustained gameplay and frame rate on a real console remain unverified.

## What belongs on GitHub

Publish the source, build scripts, tests and documentation. Keep your disc image, original executable, extracted cities, models, textures, sounds, movies and entire `SC_DATA` folder private. Generated game code, `EBOOT.BIN`, locally built PKGs and hardware-test ZIPs also stay out of commits, releases and issue attachments.

## Build on Linux or WSL

Use a fresh checkout on a Linux filesystem. Install Bash, GNU coreutils and findutils, Python 3.10+ with venv, FFmpeg and ffprobe. Install the PS3 toolchain with PSL1GHT and packaging tools. Check [the recorded toolchain versions](docs/toolchain.txt) if your setup differs.

From the repository root, adjust the SDK and ISO paths for your machine.

```bash
export PS3DEV=/usr/local/ps3dev
export PSL1GHT="$PS3DEV"
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PATH"
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
JOBS=2 bash build.sh "/path/to/SimCopter.iso"
```

If the disc lacks the matching executable, append the path to your own `SimCopter.exe` as the second argument. The build writes a PKG to the repository root and prepares `SC_DATA`. It preserves an existing data folder, so check that folder before testing a different disc.

**Already built the application?** Run `python3 prepare-assets.py "/path/to/SimCopter.iso"` to prepare data separately. On Windows, with Python, FFmpeg and ffprobe available, drag the ISO onto `Prepare-Windows.cmd`.

## Install and test on HEN

1. Back up existing saves and configuration before reinstalling alpha.4. Copy the locally built PKG and the whole `SC_DATA` folder to the root of a FAT32 USB drive.
2. Check that `SC_DATA/INIT.DAT` and `SC_DATA/game/SIMCOPTER/` exist directly under that root. Preserve filename case and avoid nesting a second `SC_DATA` folder inside the first.
3. Enable HEN and choose **Package Manager → Install Package Files → Standard**. Install your PKG and leave the USB drive connected.
4. Launch from the XMB. For the first test, use 4:3, let both intros finish and try moving through the menu before starting a career.

For internal storage, copy the entire folder to `/dev_hdd0/game/SCPC00004/USRDIR/SC_DATA/`. The loader checks alpha.4 internal data first, then alpha.3 internal data, USB000, USB001 and finally a legacy v12 installation. Check `runtime.log` to confirm which copy loaded.

### Menu controls

| Controller | Action |
| --- | --- |
| D-pad or left stick | Navigate |
| Cross | Space |
| Triangle | Enter |
| Circle or Start | Escape |
| Select | Switch between menu and flight controls |
| L2 + R2 + Cross in menu mode | Toggle the wider world view |

## GitHub projects and their roles

### Source and build tools

| Project | How this port uses it |
| --- | --- |
| [FlapjackRetro](https://github.com/FlapjackRetro) · `simcopter-recomp` | The supplied snapshot provides the SimCopter function catalog and translation driver in `upstream/simcopter`. |
| [sp00nznet/pcrecomp](https://github.com/sp00nznet/pcrecomp) | Provides x86 decoding and C generation modules, compatibility types and the foundation for the lightweight SDL interface and PS3 backend. |
| [Capstone](https://github.com/capstone-engine/capstone) and [pefile](https://github.com/erocarrera/pefile) | Decode x86 instructions and read Windows executable structures during the local build. |
| [ps3dev/ps3dev](https://github.com/ps3dev/ps3dev) | Supplies the cross-compilation toolchain used to build code for the PS3 processor. |
| [ps3dev/PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3dev/ps3libraries](https://github.com/ps3dev/ps3libraries) | Provide the homebrew SDK, platform libraries and tools for linking and packaging the PS3 application. |
| [FFmpeg](https://github.com/FFmpeg/FFmpeg) | FFmpeg and ffprobe inspect and convert selected movies and audio from your own disc. |
| [theheroGAC](https://github.com/theheroGAC) · `2ship2harkinian` | The port adapts memory checks and startup watchdog stages from `ps3/ps3_hw.c`. |
| [actions/checkout](https://github.com/actions/checkout) | Checks out the source for GitHub Actions. The workflow runs source tests without an SDK or game files. |

### References and testing

| Project | Purpose |
| --- | --- |
| [sp00nznet/streetsofsimcity](https://github.com/sp00nznet/streetsofsimcity) | Earlier work behind the SimCopter catalog and translation driver. |
| [Gadega/ship-of-gadeguion](https://github.com/Gadega/ship-of-gadeguion) | Inspired the repository layout and staged build. SimCopter uses its own runtime and data format. |
| [jgottula/SimCopterX](https://github.com/jgottula/SimCopterX/blob/c66147e06263a6bc064a73430abb2fa9faa92e1d/SCXLauncher/GameData.cpp) | Inspired two alpha.4 experiments, a 1 ms pause after polling messages and a change to palette handling. The Windows launcher and patcher are excluded. |
| [RPCS3](https://github.com/RPCS3/rpcs3) | Used for emulator graphics testing. Future comparisons can help isolate display issues that also appear on hardware. |

The PCRecomp backend also credits `linksawakening-portable/platform_psl1ght.c` for RSX setup. See [credits and licenses](CREDITS.md) for snapshot revisions, notices and attribution.

## Next tests and contributions

- Compare alpha.3 and alpha.4 with the same data, display settings and controller inputs. Follow the [HEN comparison procedure](docs/HEN.md) to isolate the timing and palette changes.
- Check widescreen rendering against 4:3 in the same city. Measure frame times on hardware before evaluating further RSX work toward the 60 FPS goal.
- Run `bash scripts/test-source.sh` before submitting a change. This runs the same source checks as [GitHub Actions](.github/workflows/source.yml).

If startup hangs, **copy the logs before relaunching**. Look under `/dev_hdd0/game/SCPC00004/USRDIR/` for `boot.log` and the `logs/` folder. If the main log is missing, check `/dev_hdd0/tmp/SCPC00004.log`. Include the console model, firmware, HEN version, storage location, last visible screen and steps to reproduce. Review logs for private information before posting.

See the [changelog](CHANGELOG.md) for known limitations. This is an independent fan project unaffiliated with Maxis or Electronic Arts. Third-party licenses cover their respective code and grant no rights to the original game assets.
