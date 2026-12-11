# Voltaic Battery Voltage
[←Top](../README.md)<BR>
> **Applies to:** All boards; `op2=voltaic` (Feather pin A5).

The Voltaic Battery provides a battery cell voltage breakout on the USB-C port.

Newer V25/V50/V75 firmware (post-2023) moved this cell voltage signal to SBU pins (A8/B8) on USB-C for better USB
compliance. Older units used the D+ pin. Which conflicted with data transfer. Tying A8/B8 SBU pins together ensures compatibility regardless of USB-C cable orientation (flipped or not).

### Voltaic Battery Voltage Information
[Updated USB-C PD and Always On for V25, V50, V75 Batteries](https://blog.voltaicsystems.com/updated-usb-c-pd-and-always-on-for-v25-v50-v75-batteries/)

[Reading Charge Level of Voltaic USB Battery Packs](https://blog.voltaicsystems.com/reading-charge-level-of-voltaic-usb-battery-packs/)

### USB-C Breakout Parts
[Adafruit USB Type C Breakout Board - Downstream Connection](https://www.adafruit.com/product/4090)

[USB C Male to Male Cable](https://www.amazon.com/dp/B0DL698HQZ)

[USB C Male to Male Adapter](https://www.amazon.com/AreMe-Adapter-Coupler-Extender-Thunderbolt/dp/B0BN3LKKPQ)

### Notes
- Voltaic reports half the cell voltage.
- The expected voltage range on Voltaic V25's monitor pins (D+ on older firmware, SBU1 (A8) and SBU2 (B8) on newer) is 1.6V to 2.1V

### Wiring
Wire the SBU signal (A8/B8 tied together) to Feather pin A5, Option Pin 2 (OP2).

### Enabling Feature
To enable reading and reporting of Voltaic voltage, configure the OP2 pin. Either:
- Set `op2=voltaic` in CONFIG.TXT, or
- Use DoAction OP2VBV. This sets op2=voltaic, saves the configuration, and reboots.

Voltaic voltage and percent charge will be reported as (vbv and vpc). vbv is sent with 2 decimal places.

### Voltaic Cell Percent Charge
The firmware doubles the SBU voltage to get the cell voltage, then uses a straight line from 3.2V (0%) to 4.2V (100%). Below 3.2V is 0%, above 4.2V is 100%.
```
percent = (cell V - 3.2) / (4.2 - 3.2) × 100

Full charge:  4.2V cell → 2.1V  on SBU (100%)  
              3.95V cell → 1.975V on SBU (75%)  
              3.7V cell → 1.85V on SBU (50%)  
              3.45V cell → 1.725V on SBU (25%)  
Empty:        3.2V cell → 1.6V  on SBU (0%)
```
A Li-ion cell's voltage is flat in the middle of its charge, so this percent is only a rough guide.


