# WatchDog Board
[←Top](../README.md)<BR>
> **Applies to:** All boards with the optional 3D-PAWS WatchDog board (Feather pins A0, A1).

The WatchDog is a external device that can turn off power to your weather station's microcontroller and sensors. Power remains off for 10 seconds. Ways the WatchDog can be triggered to turn off power
- If the weather station microcontroller's heartbeat pulse stops for 5 minutes.
- If a trigger pulse is sent from the weather station's microcontroller to the WatchDog.
- Weather station software does a daily reboot and will send a trigger pulse. See [Daily Reboot](DailyReboot.md).

## Connections
| Feather Pin | WatchDog Signal | Description |
| --- | --- | --- |
| A0 | Trigger | Held LOW in normal operation. Set HIGH for 5 seconds to request a power cycle. |
| A1 | Heartbeat | A 250 ms HIGH pulse about once a second, during each background pass of the main loop. |

For more information see GitHub Site [3d-paws/3D-PAWS-WatchDog](https://github.com/3d-paws/3D-PAWS-WatchDog/blob/master/README.md).
