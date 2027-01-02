# PS3 hardware test status

**The furthest confirmed point on a physical PS3 is the main menu.** Alpha 4 Golf reached it on a PS3 Super Slim running HEN. The tester reported sluggish playback and distorted audio. The next milestone is a repeatable flight on the console.

## Golf hardware run

The following observations come from the console’s startup and runtime logs.

| Checkpoint | Observed result |
| --- | --- |
| Game data | Loaded from `/dev_usb000/SC_DATA/` |
| Startup | Reached the Classics entry point and `WinMain` |
| Intros | Both streams processed through their final frames |
| Menu | Startup marker `08 menu frame` recorded |
| Controller | Two Cross presses followed by Circle |
| Exit | Stopped at the missing `DestroyWindow` call, address `0062B7B4` |

The run ended before city loading. A desktop replay reproduced the exit path. Later builds added window cleanup and changed Cross to confirm. Those fixes still need verification on the console.

## Juliet desktop tests

The desktop harness loaded a career city and reached flight in both 848×480 and 640×480. The career selection screen stayed at 640×480 in both runs. These tests do not establish PS3 frame rates, audio quality or stability.

## Next hardware test

Follow the [Juliet guide](JULIET.md). Confirm that New Career Game opens city selection, then load a city, board the helicopter, take off and land. Repeat at standard width to compare performance. After exiting, check `JULIET_LOGS/runtime.log` on USB for the city projection and frame timing records. Review logs for private information before sharing.

The project will remain source-only on GitHub until the game is playable on PS3.
