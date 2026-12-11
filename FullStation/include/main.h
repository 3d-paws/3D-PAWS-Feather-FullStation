/*
 * ======================================================================================================================
 *  main.h - Main Code Definations
 * ======================================================================================================================
 */
#include <stdint.h>

 /*
 * ======================================================================================================================
 *  Relay Power Control Pin
 * ======================================================================================================================
 */
#define REBOOT_PIN        A0  // Connect to WatchDog Trigger
#define HEARTBEAT_PIN     A1  // Connect to WatchDog Heartbeat

#define MAX_MSGBUF_SIZE   1536            // Used to hold messages
#define INFO_MSG_SIZE     MAX_MSGBUF_SIZE // INFO message buffer. N2S lines are read into obsbuf (MAX_OBS_SIZE 1536),
                                          // keep MAX_OBS_SIZE >= INFO_MSG_SIZE (info_wifi.cpp skips longer lines)
#define RTC_UPDATE_INTERVAL 4                // 4 Hours from boot


// Extern variables
extern char versioninfo[];
extern bool JustPoweredOn;              // Used to clear SystemStatusBits set during power on device discovery

extern char msgbuf[MAX_MSGBUF_SIZE];    // Used to hold messages
extern char *msgp;                      // Pointer to message text
extern char Buffer32Bytes[32];          // General storage

extern unsigned long Time_of_obs;       // unix time of observation
extern uint32_t Time_of_next_obs;       // time of next observation

extern unsigned long nextinfo;          // Time of Next INFO transmit
extern unsigned long nextTimeRefresh;   // Time of Next RTC refresh (rtc_Update_Check())
extern uint32_t DailyRebootStart;       // millis() when the daily reboot timer started (DailyReboot_Check())

// Function prototypes
unsigned long time_to_next_obs();
void HeartBeat();
void BackGroundWork();

