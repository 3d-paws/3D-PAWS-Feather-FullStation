# System Health Bits
[←Top](../README.md)<BR>
> **Applies to:** All boards. The `N2S` and `FROM_N2S` bits apply to WiFi and LoRaWAN boards only.

A register is maintained where its individual bits correspond to various state information and sensor state. This register is reported in each observation as a decimal number with tag id "hth". A value of 0 means all OK. The bits are defined in `include/ssbits.h`.

| Name | Bit | Hex | Decimal | Meaning |
| --- | --- | --- | --- | --- |
| PWRON | bit 0 | 0x01 | 1 | Set at power on. Cleared after the first observation. |
| SD | bit 1 | 0x02 | 2 | Set if the SD card is missing at boot, or an SD write fails. Cleared after the next successful SD log, N2S or INFO.TXT write. |
| N2S | bit 2 | 0x04 | 4 | Set when Need to Send (N2S) entries exist on the SD card. Cleared when the N2S file is deleted after it has been sent. Always clear on Notecard boards, which do not use N2S. |
| FROM_N2S | bit 3 | 0x08 | 8 | Set on the copy of an observation saved to the N2S file, so when it is finally transmitted it can be told apart from a live observation (WiFi and LoRaWAN). |
| RTC | bit 4 | 0x10 | 16 | Set if the RTC is missing at boot, or an observation finds the clock's year invalid. Never cleared until the next reboot. |

Example "hth" values reported. This is often what people actually need when decoding logs:

| Decimal | Meaning |
| --- | --- |
| 0 | All OK |
| 1 | Just powered on |
| 3 | Power on + SD issue (1 + 2) |
| 5 | Power on + N2S pending (1 + 4) |
| 8 | Observation sent from the N2S file |
| 17 | Power on + RTC missing (1 + 16) |
| 20 | RTC missing + N2S pending (16 + 4) |
