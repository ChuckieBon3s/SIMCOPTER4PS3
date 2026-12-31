# Tools, source history and attribution

This project packages the local SimCopter PS3 game-test work at commit `d7af5f4` with a new disc reader and build automation. The source is assembled from supplied snapshots. Archive comments supply the upstream revision IDs below. The original Git histories are separate.

## Included code

| Source | Use and licensing |
| --- | --- |
| [FlapjackRetro](https://github.com/FlapjackRetro), supplied simcopter-recomp-master.zip, revision `d7ec25fbc6952004973fd443720078ae5ec3a933` | SimCopter catalog and lift driver in upstream/simcopter. [MIT license](upstream/simcopter/LICENSE) and [original notice](upstream/simcopter/NOTICE) |
| [PCRecomp by sp00nz](https://github.com/sp00nznet/pcrecomp), revision `a21419f672449b719a658c2edcc6c2bac198eaab` | Selected x86 disassembler, PE reader, generator and lift modules. Also the basis for recomp_types.h, sdl2lite and the PS3 backend. [MIT license](upstream/pcrecomp/LICENSE), [upstream notice](upstream/pcrecomp/NOTICE) and [port license copy](ps3_platform/LICENSE-PCRECOMP.txt). The upstream notice describes the larger repository |
| [Streets of SimCity recompilation](https://github.com/sp00nznet/streetsofsimcity) by sp00nz | Predecessor of the SimCopter catalog and driver, credited in the preserved MIT notice |
| theheroGAC, 2ship2harkinian, ps3/ps3_hw.c, revision `d7af11c559c5f78569cb0d863535a7bfb6ecc3e7` | Memory query and watchdog stages adapted in ps3_platform/source/screen.c. [CC0 1.0](ps3_platform/source/HERO-CC0.txt) |
| linksawakening-portable, platform_psl1ght.c | RSX setup reference credited in the PCRecomp backend source |

Local work includes the ISO and resource pipeline, splitting and integrity checks, PS3-specific memory changes, Win32 compatibility layer, controller mapping, media bridges, tests, logging and packaging. Upstream descriptions of Windows playability do not describe this PS3 test.

## External tools

- [Capstone](https://www.capstone-engine.org/) 5.0.9 decodes x86 instructions. [pefile](https://github.com/erocarrera/pefile) 2024.8.26 reads PE structures. Install both via requirements.txt.
- [FFmpeg and ffprobe](https://ffmpeg.org/) prepare selected Smacker videos and audio locally.
- [GNU GCC](https://gcc.gnu.org/) and [binutils](https://www.gnu.org/software/binutils/) build the host test and inspect symbols. Bash, GNU coreutils, findutils and Python orchestrate the build.
- [ps3dev](https://github.com/ps3dev/ps3dev), [PSL1GHT](https://github.com/ps3dev/PSL1GHT) and [ps3libraries](https://github.com/ps3dev/ps3libraries) supply the PowerPC toolchain, libraries, linking and packaging tools. See [the installed SDK revision record](docs/toolchain.txt).
- [SDL2](https://www.libsdl.org/) is optional for interactive desktop display. The PS3 build links sdl2lite and a PSL1GHT backend.

## Game materials

SimCopter is a Maxis game, now associated with Electronic Arts. This is an independent experimental port. The third-party software licenses apply to their respective code. Supply your own authorized game files and keep generated game code, data and packages private. No external game files are downloaded.

