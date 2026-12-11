/*
 * ======================================================================================================================
 *  obs.h - Observation Definations
 * ====================================================================================================================== 
 */
#include <time.h>  // defines time_t

#define OBSERVATION_INTERVAL      60   // Seconds
#define MAX_SENSORS         48
#define MAX_OBS_SIZE  1536   // Same as INFO_MSG_SIZE, so a failed WiFi INFO fits in an N2S line

typedef enum {
  F_OBS, 
  I_OBS, 
  U_OBS
} OBS_TYPE;

typedef struct {
  char          id[10];      // Observation name, up to 9 characters (e.g. "tsmvwc-10")
  int           type;
  float         f_obs;
  int           i_obs;
  unsigned long u_obs;
  bool          inuse;
} SENSOR;

typedef struct {
  bool            inuse;                // Set to true when an observation is stored here         
  time_t          ts;                   // TimeStamp
  float           bv;                   // Lipo Battery Voltage
  unsigned long   hth;                  // System Status Bits
  SENSOR          sensor[MAX_SENSORS+1];  // +1 is a scratch slot used once full, never output
} OBSERVATION_STR;

// Extern variables
extern OBSERVATION_STR obs;
extern char obsbuf[MAX_OBS_SIZE];

// Function prototypes
void OBS_Clear();
void OBS_Next(int &sidx);
int  OBS_Decimals(const char *id);
bool OBS_AppendSensors(char *buf, size_t size, bool url);
void OBS_LOG_Add();
void OBS_Take();
bool OBS_Build_JSON();
void OBS_Do();
void OBS_Check(bool force = false);

