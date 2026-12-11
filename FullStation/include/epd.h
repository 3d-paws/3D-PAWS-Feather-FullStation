/*
 * ======================================================================================================================
 * epd.h - ePaper Display File Definations
 * ======================================================================================================================
 */
#include "features.h"
#if ENABLE_EPD

#include <Adafruit_ThinkInk.h>
 /*
    2.66" 296x152 Tri-Color eInk SSD1680Z / ePaper - Bare Display    https://www.adafruit.com/product/6393 $12.95
                  Black / White / Red
    3.52" 384x180 Quad-Color eInk JD79667 / ePaper - Bare Display    https://www.adafruit.com/product/6414 $19.95
                  Black / White / Red / Yellow
    24-pin eInk / ePaper Extension Cable 0.5mm Pitch - 25cm Long     https://www.adafruit.com/product/4230 $1.50
    24-pin 0.5mm FFC / FPC Extender                                  https://www.adafruit.com/product/4524 $0.95
    Addon Board: Adafruit eInk Feather Friend                        https://www.adafruit.com/product/4446 $8.95
 */


#define EPD_DC 5        // Pin 10 moved to Pin 5
#define EPD_CS 9
#define EPD_BUSY -1     // can set to -1 to not use a pin (will wait a fixed delay)
#define EPD_RESET -1    // can set to -1 and share with microcontroller Reset!
#define EPD_SPI &SPI    // primary SPI

#define SRAM_CS 6

// Extern variables
extern bool epd_valid;
extern ThinkInk_352_Quadcolor_AJHE5 *epd;

// Function prototypes
void epd_initialize();

 #endif // ENABLE_EPD
