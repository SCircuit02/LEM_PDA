#pragma once
#include <cstdint>
typedef enum { GAIN_TWOTHIRDS = 0, GAIN_ONE = 0x0200 } adsGain_t;
class Adafruit_ADS1115 {
 public:
  bool begin(uint8_t addr);
  void setGain(adsGain_t g) { gain = g; }
  int16_t readADC_SingleEnded(uint8_t ch);
  uint8_t dir = 0;
  adsGain_t gain = GAIN_TWOTHIRDS;
};
