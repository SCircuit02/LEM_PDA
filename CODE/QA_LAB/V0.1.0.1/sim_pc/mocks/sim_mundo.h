// Mundo simulado: tiempo, pines, placa conectada y modelos de senales.
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

struct Pulso { int pin; uint32_t desde; uint32_t hasta; };

struct Mundo {
  uint32_t t_ms = 0;
  int  pinOut[18] = {0};
  int  pinModo[18] = {0};
  std::vector<Pulso> pulsos;            // botones apretados [desde, hasta)
  float rId = 1.0e12f;                  // R_ID de la placa conectada (1e12 = sin placa)
  float a0Ganancia = 1.0f;              // error de ganancia del ADC del ESP
  float vccDet = 3.3f;                  // tension real del pull-up
  bool hayLcd = true, hayAdsA0 = true, hayAdsA1 = true, hayIna1 = true, hayIna2 = true;
  float shunt1 = 0.100f, shunt2 = 0.015f;   // shunts fisicos
  // Modelos de la placa: tensiones en el conector y corrientes [A]
  std::function<float(int)> vA0 = [](int) { return 0.0f; };
  std::function<float(int)> vA1 = [](int) { return 0.0f; };
  std::function<float()> i1 = [] { return 0.0f; };
  std::function<float()> i2 = [] { return 0.0f; };
  std::function<float()> vbus1 = [] { return 0.0f; };
  std::function<float()> vbus2 = [] { return 0.0f; };
  float ruidoAds_V = 0.0f;              // ruido uniforme +- en el pin del ADS
  int lcdFueraDeFila = 0;               // escrituras despues de la columna 19
};

extern Mundo M;
inline bool releVinOn() { return M.pinOut[0] == 0; }
inline bool releBatOn() { return M.pinOut[2] == 0; }
float ruido(float a);
