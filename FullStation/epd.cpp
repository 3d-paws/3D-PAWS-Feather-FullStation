/*
 * ======================================================================================================================
 * epd.cpp - ePaper Display File Functions
 * ======================================================================================================================
 */
#include "include/features.h"
#if ENABLE_EPD

#include "include/output.h"
#include "include/epd.h"

/*
 * ======================================================================================================================
 * Variables and Data Structures
 * =======================================================================================================================
 */

// Pointer only: no object is constructed at compile/static-init time

// 2.13" Quadcolor EPD with JD79661 chipset
// ThinkInk_213_Quadcolor_AJHE5 *epd = nullptr;

// 3.52" Quadcolor EPD with JD79667 chipset
ThinkInk_352_Quadcolor_AJHE5 *epd = nullptr;

bool epd_valid=false;

/*
 * ======================================================================================================================
 * Fuction Definations
 * =======================================================================================================================
 */

/* 
 * =======================================================================================================================
 * epd_sramPresent()
 * =======================================================================================================================
 */
bool epd_sramPresent(int8_t csPin, SPIClass &spi = SPI) {
  const uint8_t CMD_READ = 0x03, CMD_WRITE = 0x02;
  const uint8_t patterns[] = {0xA5, 0x5A, 0x00, 0xFF};
  const uint16_t TEST_ADDR = 0x7F00;   // inside 32KB, away from low addresses

  pinMode(csPin, OUTPUT);
  digitalWrite(csPin, HIGH);
  spi.begin();

  bool ok = true;
  for (uint8_t i = 0; i < sizeof(patterns) && ok; i++) {
    uint16_t addr = TEST_ADDR + i;

    spi.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(csPin, LOW);
    spi.transfer(CMD_WRITE);
    spi.transfer(addr >> 8);
    spi.transfer(addr & 0xFF);
    spi.transfer(patterns[i]);
    digitalWrite(csPin, HIGH);
    spi.endTransaction();

    spi.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(csPin, LOW);
    spi.transfer(CMD_READ);
    spi.transfer(addr >> 8);
    spi.transfer(addr & 0xFF);
    uint8_t got = spi.transfer(0x00);
    digitalWrite(csPin, HIGH);
    spi.endTransaction();

    if (got != patterns[i]) ok = false;
  }
  return ok;
}

/* 
 * =======================================================================================================================
 * epd_testdrawtext()
 * =======================================================================================================================
 */
 void epd_testdrawtext(const char *text, uint16_t color) {
  epd->setCursor(0, 0);
  epd->setTextColor(color);
  epd->setTextWrap(true);
  epd->print(text);
}

/* 
 * =======================================================================================================================
 * epd_demo()
 * =======================================================================================================================
 */
void epd_demo() {
  epd->clearBuffer();
  epd->setTextSize(3);
  epd->setCursor((epd->width() - 144) / 2, (epd->height() - 24) / 2);
  String text = "QuadColor";
  uint16_t colors[] = {EPD_BLACK, EPD_RED, EPD_YELLOW};
  
  for (int i = 0; i < text.length(); i++) {
    // Change color for every character (0: BLACK, 1: RED, 2: YELLOW, 3: BLACK, etc.)
    epd->setTextColor(colors[i % 3]);
    epd->print(text.charAt(i));
  }
  epd->display();
  
  delay(15000);

  Serial.println("Color quadrant demo");
  epd->clearBuffer();
  // Top-left quadrant - EPD_BLACK
  epd->fillRect(0, 0, epd->width() / 2, epd->height() / 2, EPD_BLACK);
  // Top-right quadrant - EPD_RED  
  epd->fillRect(epd->width() / 2, 0, epd->width() / 2, epd->height() / 2, EPD_RED);
  // Bottom-left quadrant - EPD_YELLOW
  epd->fillRect(0, epd->height() / 2, epd->width() / 2, epd->height() / 2, EPD_YELLOW);
  // Bottom-right quadrant - assume you have a 4th color like EPD_WHITE or another color
  epd->fillRect(epd->width() / 2, epd->height() / 2, epd->width() / 2, epd->height() / 2, EPD_WHITE);

  epd->display();

  delay(15000);

  Serial.println("Text demo");
  // large block of text
  epd->clearBuffer();
  epd->setTextSize(1);
  epd_testdrawtext(
      "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Curabitur "
      "adipiscing ante sed nibh tincidunt feugiat. Maecenas enim massa, "
      "fringilla sed malesuada et, malesuada sit amet turpis. Sed porttitor "
      "neque ut ante pretium vitae malesuada nunc bibendum. Nullam aliquet "
      "ultrices massa eu hendrerit. Ut sed nisi lorem. In vestibulum purus a "
      "tortor imperdiet posuere. ",
      EPD_BLACK);
  epd->display();

  delay(15000);

  epd->clearBuffer();
  for (int16_t i = 0; i < epd->width(); i += 4) {
    epd->drawLine(0, 0, i, epd->height() - 1, EPD_BLACK);
  }
  for (int16_t i = 0; i < epd->height(); i += 4) {
    epd->drawLine(epd->width() - 1, 0, 0, i, EPD_RED);
  }
  for (int16_t i = 0; i < epd->width(); i += 4) {
     epd->drawLine(epd->width()/2, epd->height()-1, i, 0, 
                      EPD_YELLOW);
  }
  
  epd->display();
}


 /* 
  * =======================================================================================================================
  * epd_initialize()
  * =======================================================================================================================
  */
void epd_initialize() {
  Output ("EPD:INIT");
  if (epd_sramPresent(SRAM_CS)) {
    // Constructed at runtime
    epd = new ThinkInk_352_Quadcolor_AJHE5(EPD_DC, EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY, EPD_SPI);
    epd->begin(THINKINK_QUADCOLOR);
    epd_valid=true;
    Output ("EPD:OK");

    epd_demo();
  }
  else {
    Output ("EPD:NF");
    epd_valid=false;
  }
}

 #endif // ENABLE_EPD
