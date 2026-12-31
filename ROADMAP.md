# Development roadmap

| Stage | Status | Evidence needed |
| --- | --- | --- |
| Source preparation | Implemented | Pass disc-reader tests and platform staging in a clean checkout. |
| Alpha.4 startup | Awaiting hardware results | Compare two cold starts per version using the [HEN procedure](docs/HEN.md). Record the last startup marker and whether menu input responds. |
| Career and flight | Planned | Load the same city twice, take off, land, save, reload and exit. Record failures separately for hardware and RPCS3. |
| Widescreen | Experimental | Compare menu alignment, HUD and world geometry with the same 4:3 view. |
| RSX performance | Planned | Capture CPU and RSX timings on a repeatable flight. Compare median and 95th percentile frame times with the 16.7 ms target for 60 FPS. |

A successful source check alone makes no claim about game performance. Track changes in the [changelog](CHANGELOG.md).
