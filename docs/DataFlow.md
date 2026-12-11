# Data Flow
[←Top](../README.md)

> **Applies to:** All boards. The network branch taken depends on the board and compile flags. See the [hardware table](../README.md#supported-hardware-and-connectivity).

This page shows where an observation and an INFO message go after they are made, and what happens when sending fails. The detailed rules are in the linked docs.

## Contents
- [Observations](#observations)
- [Resending stored observations (N2S)](#resending-stored-observations-n2s)
- [Station information (INFO)](#station-information-info)

## Observations

Every observation is written to the SD card log first. It is then sent over **one** network. If a Notecard is present it is used; otherwise LoRaWAN, then WiFi. With no network, the station only logs.

```mermaid
flowchart TD
    OBS["Observation taken<br/>(every obsi minutes)"] --> LOG["SD log<br/>/OBS/YYYYMMDD.log"]
    LOG --> NET{"Network?"}

    NET -->|Notecard| NC{"NTN method?<br/>cn / wn / wcn"}
    NC -->|No| NCJ["JSON note to obs.qo"]
    NC -->|Yes| NCT["Compact note to obs.qo<br/>(template, port 10)"]
    NCJ --> NCQ["Held on the Notecard<br/>until it syncs to Notehub"]
    NCT --> NCQ

    NET -->|LoRaWAN| LW["Send packet(s)"]
    LW -->|Sent| LWOK["OBS_Send_LW:SENT"]
    LW -->|Failed| N2S[("N2S file<br/>N2SOBS.TXT")]
    LWOK --> REPLAY["Resend stored lines<br/>(N2S replay)"]

    NET -->|WiFi| WF["HTTP GET to log server"]
    WF -->|2xx| WFOK["FS->PUB OK"]
    WF -->|"No reply or 500"| N2S
    WF -->|"400 / 413 / 414 / 422"| DROP["Dropped<br/>FS->PUB ERR:n<br/>(still in SD log)"]
    WFOK --> REPLAY

    NET -->|None| ONLY["Log only"]
```

Notes:
- The Notecard keeps unsent notes in its own flash, so Notecard boards have no N2S file.
- Notes sync right away only when `nc_mode=mm` or `nc_outbound=0`. Otherwise they go out on the Notecard's outbound schedule. See [INFO — Notecard](INFO_Notecard.md).
- A copy saved to N2S has the `FROM_N2S` health bit set. See [System Health Bits](SystemHealthBits.md).

## Resending stored observations (N2S)

Stored lines are resent only after a live observation has been sent, so the server is known to be up.

```mermaid
flowchart TD
    START["Live observation sent OK"] --> READ["Read next line from N2S file"]
    READ --> SEND{"Send result"}
    SEND -->|Sent| NEXT["Move to next line"]
    NEXT --> TIME{"Time left before<br/>next observation?"}
    TIME -->|Yes| READ
    TIME -->|No| STOP["Stop. Resume after<br/>the next live send"]
    SEND -->|"First 500 on this line"| STOP
    SEND -->|"Second 500 on same line"| SKIP["Skip line"]
    SEND -->|"Rejected (4xx)"| SKIP
    SEND -->|"No reply"| STOP
    SKIP --> NEXT
    READ -->|"End of file"| DEL["Delete N2S file"]
    READ -->|"Line ≥ 1536 bytes (BOR:ERR)"| DEL
```

The full rules (file size limit, LoRaWAN timing, INFO lines in the file, messages) are in [N2S — Store and Resend](N2S.md).

## Station information (INFO)

INFO is sent at boot and then every 6 hours. It is always written to `INFO.TXT` on the SD card, except on Notecard stations using an NTN method.

```mermaid
flowchart TD
    INFO["INFO built<br/>(boot, then every 6 h)"] --> NET{"Network?"}

    NET -->|Notecard| NTN{"NTN method?"}
    NTN -->|No| NCI["INFO.TXT written<br/>note to info.qo, sync now"]
    NTN -->|Yes| NONE["Not sent<br/>INFO.TXT not updated"]

    NET -->|LoRaWAN| LWI["INFO.TXT written"]
    LWI --> LWJ{"Joined and<br/>radio free?"}
    LWJ -->|Yes| LWS["Split into packets<br/>that fit the payload"]
    LWJ -->|"Radio busy"| LWB["INFO:LW BUSY<br/>retry in 1 minute"]
    LWJ -->|"Not joined / send failed"| N2S[("N2S file")]

    NET -->|WiFi| WFI["INFO.TXT written"]
    WFI --> SVR{"INFO server<br/>configured?"}
    SVR -->|No| NS["INFO:NO INFO SVR, NOT SENT"]
    SVR -->|Yes| WFS{"HTTP result"}
    WFS -->|2xx| OK["Sent"]
    WFS -->|"No reply or 500"| N2S
    WFS -->|"400 / 413 / 414 / 422"| DROPI["Dropped"]
```

Details: [INFO — WiFi](INFO_WiFi.md), [INFO — LoRaWAN](INFO_LoRa.md), [INFO — Notecard](INFO_Notecard.md), and [INFO Receiver](InfoReceiver.md) for the server side.
