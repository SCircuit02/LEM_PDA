#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <math.h>
#include "sim_mundo.h"

#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x00
#define OUTPUT 0x01
#define A0 17
#define F(s) (s)

inline uint32_t millis() { return M.t_ms; }
inline void delay(uint32_t ms) { M.t_ms += ms; }
inline void yield() {}
inline void pinMode(uint8_t p, uint8_t m) { M.pinModo[p] = m; }
inline void digitalWrite(uint8_t p, uint8_t v) { M.pinOut[p] = v; }
inline int digitalRead(uint8_t p) {
  for (auto& q : M.pulsos)
    if (q.pin == p && M.t_ms >= q.desde && M.t_ms < q.hasta) return HIGH;
  return LOW;
}
int analogRead(uint8_t p);

class Print {
 public:
  virtual size_t write(uint8_t) = 0;
  virtual ~Print() {}
};

struct SerialMock {
  bool eco = false;
  std::vector<std::string>* log = nullptr;
  void begin(unsigned long) {}
  void emitir(const char* s) {
    if (eco) fputs(s, stdout);
    if (log) log->push_back(s);
  }
  void println(const char* s) { std::string t(s); t += "\n"; emitir(t.c_str()); }
  void print(const char* s) { emitir(s); }
  int printf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    emitir(b);
    return n;
  }
};
extern SerialMock Serial;
