#pragma once
#include <cstdint>
#include <string>
#include "Arduino.h"
class LiquidCrystal_I2C : public Print {
 public:
  LiquidCrystal_I2C(uint8_t, uint8_t, uint8_t) { clear(); }
  void init() {}
  void backlight() {}
  void clear() { for (auto& f : ram) f.assign(20, ' '); col = fila = 0; }
  void setCursor(uint8_t c, uint8_t f) { col = c; fila = f; }
  void createChar(uint8_t n, uint8_t*) { creados |= (1u << n); }
  size_t write(uint8_t c) override {
    if (col >= 20 || fila >= 4) { M.lcdFueraDeFila++; return 1; }
    ram[fila][col++] = (char)c;
    escrituras++;
    return 1;
  }
  std::string ram[4];
  uint8_t col = 0, fila = 0;
  unsigned creados = 0;
  unsigned long escrituras = 0;
};
