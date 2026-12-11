/*
 * ======================================================================================================================
 *  sensor_wind.h - Wind Sensor Definations
 * ======================================================================================================================
 */

 /*
 * ======================================================================================================================
 *  Wind Related Setup
 * 
 *  NOTE: With interrupts tied to the anemometer rotation we are essentually sampling all the time.  
 *        We record the interrupt count, ms duration and wind direction every second.
 *        One revolution of the anemometer results in 2 interrupts. There are 2 magnets on the anemometer.
 * 
 *        Station observations are logged every minute
 *        Wind and Direction are sampled every second producing 60 samples 
 *        The one second wind speed sample are produced from the interrupt count and ms duration.
 *        Wind Observations a 
 *        Reported Observations
 *          Wind Speed = Time weighted average of the 60 samples (total distance / total time).
 *          Wind Direction = Average of the 60 vectors from Direction and Speed, weighted by sample time.
 *          Samples are normally 1s. When the main loop is blocked (sending an observation, network waits)
 *          the next sample covers the whole gap, so each sample is weighted by its length in ms.
 *          Wind Gust = Highest 3 consecutive samples from the 60 samples. The 3 samples are then averaged.
 *          Wind Gust Direction = Average of the 3 Vectors from the Wind Gust samples.
 * 
 * Distance Sensors
 * The 5-meter sensors (MB7360, MB7369, MB7380, and MB7389) use a scale factor of (Vcc/5120) per 1-mm.
 * Particle 12bit resolution (0-4095),  Sensor has a resolution of 0 - 5119mm,  Each unit of the 0-4095 resolution is 1.25mm
 * Feather has 10bit resolution (0-1023), Sensor has a resolution of 0 - 5119mm, Each unit of the 0-1023 resolution is 5mm
 * 
 * The 10-meter sensors (MB7363, MB7366, MB7383, and MB7386) use a scale factor of (Vcc/10240) per 1-mm.
 * Particle 12bit resolution (0-4095), Sensor has a resolution of 0 - 10239mm, Each unit of the 0-4095 resolution is 2.5mm
 * Feather has 10bit resolution (0-1023), Sensor has a resolution of 0 - 10239mm, Each unit of the 0-1023 resolution is 10mm
 * ======================================================================================================================
 */
#define ANEMOMETER_IRQ_PIN  A2
#define WIND_READINGS       60       // One minute of 1s Samples

typedef struct {
  int direction;
  float speed;
  uint32_t ms;          // Length of this sample in ms. Normally ~1000, longer when the main loop was blocked
} WIND_BUCKETS_STR;

typedef struct {
  WIND_BUCKETS_STR bucket[WIND_READINGS];
  int bucket_idx;
  float gust;
  int gust_direction;
} WIND_STR;

extern bool AS5600_exists;
extern int AS5600_ADR;
extern volatile unsigned int anemometer_interrupt_count;
extern unsigned long anemometer_interrupt_stime;

// Function prototype
void anemometer_interrupt_handler();

float Wind_SampleSpeed(unsigned long &delta_ms);
int Wind_SampleDirection();
int Wind_DirectionVector();
float Wind_SpeedAverage();
float Wind_Gust();
int Wind_GustDirection();
void Wind_GustUpdate();
void Wind_TakeReading();
void Wind_obs_do(int &sidx);
void Wind_info(char *rest, int size, const char *&comma);
void as5600_initialize();

void Wind_Distance_Air_Initialize();
