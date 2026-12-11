# Connecting a Device to The Things Network (TTN)
[←Top](../README.md)<BR>
> **Applies to:** LoRaWAN boards without a Notecard (`BOARD:M0 LoRaWAN`), `ENABLE_LORAWAN=1`, using The Things Network.

The below describes how to connect a Feather FullStation LoRaWAN board to The Things Network (TTN).<BR>

Note: Another option that could be used in place of TTN is [ChirpStack](https://www.chirpstack.io/docs/). 
- ChirpStack is an open-source LoRaWAN Network Server which can be used to setup private or public LoRaWAN networks. 
- We may look into this in the future. But for now it is TTN.

These TTN instructions assume:
- You have an account with TTN.
- You know how to login and access the US or EU consoles.
- You have an Application already defined at TTN under the console region.

TTN Consoles https://console.cloud.thethings.network/
- Regions
  - EU  https://eu1.cloud.thethings.network/console
  - US  https://nam1.cloud.thethings.network/console
  - AU (Australia 1)  https://au1.cloud.thethings.network/console

### Over The Air Activation Method.
Connecting to TTN will provide us the 3 required settings for the CONFIG.TXT file. CONFIG.TXT must also have `lw_mode=OTAA`, or the OTAA keys are not used.
```
lw_mode=OTAA

# Note: JoinEUI formerly called AppEUI    
# This key is in little endian format      
otaa_joineui=

# This key is in little endian format
otaa_deveui=

# This key is in big endian format
otaa_appkey=
```
Login to TTN. Go to the console region. Select the Applications button. Select your Application from the list or create a new one.<br>
<img src="images/TTNSelectApplication.png" alt="TTN Select Application" width="300" height="270"><br>
Select End Devices and then Select Register end device button.<br>
<img src="images/TTNSelectRegisterDevice.png" alt="TTN Select Register Device" width="600" height="200"><br>
The below shows what to select. The JoinEUI can be the same for all devices. Select Confirm.<br> 
<br>
TTN enforces that only one end device can be registered per unique DevEUI + JoinEUI combination across tenants. Using the same JoinEUI for multiple devices with distinct DevEUIs allows them to join under that application while avoiding registration conflicts if any device was previously registered elsewhere.<br>
<br>
<img src="images/TTNRegisterJoin.png" alt="TTN Register Join" width="500" height="600"><br>
After selecting Confirm you will see a new section appear below the above form called "Provisioning information".<br>
- Under DevEUI select Generate
- Under AppKey select Generate
- Under End device ID enter "eui-" followed by the DevEUI converted to lowercase.
- Select Register End Device
<br>

<img src="images/TTNRegisterProvision.png" alt="TTN Register Provision" width="500" height="600"><br>
At this point the device is created. We need to set a End Device Name.<br>
- Select setting in the upper right.
- Under "End Device Name" fill in a device name. This should include the site name and occurrence number. Also consider adding Join Method (OTAA), Region (US,EU). Perhaps EU_OTAA_SiteName-01. 
- Under End device description, add information that is useful for maintaining this device entry.

<img src="images/TTNRegisterName.png" alt="TTN Register Name" width="500" height="600"><br>

Update CONFIG.TXT file's OTAA section with newly generated TTN device information. Reversing the byte order where required for little endian format.
```
lw_mode=OTAA

# Note: JoinEUI formerly called AppEUI    
# This key is in little endian format 
# 0000000000000001 -> 0100000000000000
otaa_joineui=0100000000000000

# This key is in little endian format
# 70B3D57ED0075D18 -> 185D07D05ED3B370
otaa_deveui=185D07D05ED3B370

# This key is in big endian format
otaa_appkey=5756EEDBE60489881898B8CA6BFF297F
```
