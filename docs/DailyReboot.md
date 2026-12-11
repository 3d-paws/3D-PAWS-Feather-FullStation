# Daily Reboot
[←Top](../README.md)<BR>
> **Applies to:** All boards; `daily_reboot` > 0. A hard (power-cycle) reboot needs the [WatchDog board](WatchDog.md).

The weather station will perform a daily reboot. This will be a hard reboot if a Watch Dog board is connected. The reboot will hopefully clear any issues with the station and bring back online any missing sensors. The reboot occurs based on the setting from the configuration file.

```
# Number of hours between daily reboots
# A value of 0 disables this feature
daily_reboot=22
```

Valid values are 0 through 24. Any other value is reset to the default of 22.

We chose 22 hours from station power on. From station power on provides a random time so all stations deployed are not rebooting at the same time.  The 22 hours will move the reboot around the clock dial to not reboot the same time each day.

## How the Reboot Is Done
- The timer starts during boot, right after the configuration is loaded.
- When the time is reached the station reports `Daily Reboot/OBS`. If the clock is valid, a final observation is taken and sent first, so the rain counted since the last observation is not lost.
- The station then reports `Rebooting` and holds the WatchDog trigger pin (A0) HIGH for 5 seconds. The [WatchDog board](WatchDog.md) cuts power, giving a cold boot.
- If no WatchDog board is connected, the station does a software reset about 7 seconds after starting the trigger.
- The reboot will generate an INFO to be sent.
