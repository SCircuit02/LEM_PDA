#pragma once
#include <cstdint>
#include <vector>

class TwoWire {
 public:
  void begin(int, int) {}
  void setClock(uint32_t) {}
  void beginTransmission(uint8_t a) { dir = a; tx.clear(); }
  size_t write(uint8_t b) { tx.push_back(b); return 1; }
  uint8_t endTransmission();
  uint8_t requestFrom(uint8_t a, uint8_t n);
  int read() { if (rx.empty()) return -1; int v = rx.front(); rx.erase(rx.begin()); return v; }
  int available() { return (int)rx.size(); }
 private:
  uint8_t dir = 0;
  std::vector<uint8_t> tx, rx;
};
extern TwoWire Wire;
