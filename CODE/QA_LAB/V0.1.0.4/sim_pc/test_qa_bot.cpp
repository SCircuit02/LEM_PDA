// Simulador en PC del LEM QA Bot v0.1.0.4.
// Compila el .ino real contra mocks del core ESP8266, del bus I2C (INA219 e
// INA228 por registros), del ADS1115 y del LCD, y corre escenarios de prueba.
//
//   ./correr.sh            (o ver el comando dentro)

#include "../qa_bot_v0_1_0_4/qa_bot_v0_1_0_4.ino"

#include <algorithm>
#include <cstdlib>
#include <string>

// ---------------------------------------------------------------------
//  Mundo y mocks
// ---------------------------------------------------------------------
Mundo M;
SerialMock Serial;
TwoWire Wire;
WiFiMock WiFi;

static uint32_t semilla = 12345;
float ruido(float a) {   // uniforme en [-a, a], determinista
  semilla = semilla * 1103515245u + 12345u;
  return a * (((semilla >> 8) & 0xFFFF) / 32767.5f - 1.0f);
}

int analogRead(uint8_t) {
  const double rin = 320e3;
  double rb = (M.rId >= 1e11) ? rin : M.rId * rin / (M.rId + rin);
  double v = M.vccDet * rb / (rb + 10e3);
  double c = v * 100.0 / 320.0 / 1.0 * 1024.0 * M.a0Ganancia + ruido(2.0f);
  long r = lround(c);
  return (int)std::max(0L, std::min(1023L, r));
}

struct RegIna219 { uint16_t cfg = 0x399F; uint8_t ptr = 0; } simIna219;
struct RegIna228 { uint16_t cfg = 0; uint16_t adc = 0xFB68; uint8_t ptr = 0; } simIna228;

uint8_t TwoWire::endTransmission() {
  bool hay = (dir == 0x27 && M.hayLcd) || (dir == 0x40 && M.hayIna1) || (dir == 0x41 && M.hayIna2) ||
             (dir == 0x48 && M.hayAdsA1) || (dir == 0x49 && M.hayAdsA0);
  if (!hay) return 2;
  if (tx.empty()) return 0;
  uint16_t v = (tx.size() >= 3) ? (uint16_t)((tx[1] << 8) | tx[2]) : 0;
  if (dir == 0x40) {
    simIna219.ptr = tx[0];
    if (tx.size() >= 3 && tx[0] == 0x00) simIna219.cfg = v & 0x7FFF;
  } else if (dir == 0x41) {
    simIna228.ptr = tx[0];
    if (tx.size() >= 3 && tx[0] == 0x00) {
      if (v & 0x8000) { simIna228.cfg = 0; simIna228.adc = 0xFB68; }
      else simIna228.cfg = v & 0x3FF0;
    }
    if (tx.size() >= 3 && tx[0] == 0x01) simIna228.adc = v;
  }
  return 0;
}

uint8_t TwoWire::requestFrom(uint8_t a, uint8_t n) {
  rx.clear();
  uint32_t v = 0;
  int bytes = 2;
  if (a == 0x40 && M.hayIna1) {
    switch (simIna219.ptr) {
      case 0x00: v = simIna219.cfg; break;
      case 0x01: {
        int pg = (simIna219.cfg >> 11) & 3;
        long lim = 4000L << pg;
        long raw = lround(M.i1() * M.shunt1 / 10e-6);
        raw = std::max(-lim, std::min(lim, raw));
        v = (uint16_t)(int16_t)raw;
        break;
      }
      case 0x02: v = (uint16_t)(lround(M.vbus1() / 0.004) << 3); break;
      default: v = 0;
    }
  } else if (a == 0x41 && M.hayIna2) {
    switch (simIna228.ptr) {
      case 0x00: v = simIna228.cfg; break;
      case 0x01: v = simIna228.adc; break;
      case 0x3E: v = 0x5449; break;
      case 0x3F: v = 0x2281; break;
      case 0x04: {
        double lsb = (simIna228.cfg & 0x10) ? 78.125e-9 : 312.5e-9;
        long c = lround(M.i2() * M.shunt2 / lsb);
        c = std::max(-524288L, std::min(524287L, c));
        v = ((uint32_t)c & 0xFFFFFu) << 4;
        bytes = 3;
        break;
      }
      case 0x05: v = (uint32_t)lround(M.vbus2() / 195.3125e-6) << 4; bytes = 3; break;
      default: v = 0;
    }
  } else {
    return 0;
  }
  for (int k = bytes - 1; k >= 0; k--) rx.push_back((uint8_t)(v >> (8 * k)));
  rx.resize(n, 0);
  return n;
}

bool Adafruit_ADS1115::begin(uint8_t a) {
  dir = a;
  return (a == 0x49 && M.hayAdsA0) || (a == 0x48 && M.hayAdsA1);
}

int16_t Adafruit_ADS1115::readADC_SingleEnded(uint8_t ch) {
  static const float divA0[4] = {3.0f, 2.0f, 3.0f, 2.0f};
  M.t_ms += 9;   // conversion a 128 SPS
  int i = 3 - ch;
  float v = (dir == 0x49) ? M.vA0(i) / divA0[i] : M.vA1(i);
  v += ruido(M.ruidoAds_V);
  if (v < 0.0f) v = 0.0f;
  float fs = (gain == GAIN_ONE) ? 4.096f : 6.144f;
  long c = lround(v / fs * 32768.0f);
  return (int16_t)std::max(-32768L, std::min(32767L, c));
}

// ---------------------------------------------------------------------
//  Utilidades de prueba
// ---------------------------------------------------------------------
static int fallas = 0, pruebas = 0;
#define CHECK(cond, ...)                                     \
  do {                                                       \
    pruebas++;                                               \
    if (!(cond)) {                                           \
      fallas++;                                              \
      printf("  FALLA %s:%d  %s  -> ", __FILE__, __LINE__, #cond); \
      printf(__VA_ARGS__);                                   \
      printf("\n");                                          \
    }                                                        \
  } while (0)

std::vector<std::string> logSerial;

void correr(uint32_t ms) {
  uint32_t fin = M.t_ms + ms;
  while (M.t_ms < fin) loop();
}

void apretar(int pin, uint32_t dur = 120) {
  M.pulsos.push_back({pin, M.t_ms, M.t_ms + dur});
  correr(dur + 80);
}

std::string filaLcd(int f) {
  std::string s = lcd.ram[f];
  for (auto& c : s) {
    if (c == '\x01') c = 'v';
    else if (c == '\x02') c = 'x';
    else if (c == (char)0xFF) c = '#';
  }
  return s;
}

bool lcdContiene(const std::string& t) {
  for (int f = 0; f < 4; f++)
    if (filaLcd(f).find(t) != std::string::npos) return true;
  return false;
}

void mostrar(const char* titulo) {
  printf("  +--------------------+  %s\n", titulo);
  for (int f = 0; f < 4; f++) printf("  |%s|\n", filaLcd(f).c_str());
  printf("  +--------------------+\n");
}

bool lcdIgualFb() {
  for (int f = 0; f < 4; f++)
    if (lcd.ram[f] != std::string(fb[f], 20)) return false;
  return true;
}

bool logContiene(const std::string& t) {
  for (auto& l : logSerial)
    if (l.find(t) != std::string::npos) return true;
  return false;
}

void conectar(float r) {
  M.rId = r;
  correr(900);   // 5 confirmaciones de 100 ms + margen
}

// ---------------------------------------------------------------------
//  Modelos de placas
// ---------------------------------------------------------------------
// Placa mininodo buena. Valores medidos en el tester real:
//   pila llena (4,09 V): el cargador no carga, I1 = 2,10 mA, Vin - Vsys = 0,21 V.
//   pila a 3,78 V: con Vin carga a ~157 mA, la pila sube a 4,06 V, Vin - Vsys = 0,34 V,
//   e I2 marca -14 uA con Vin y 454 uA solo con BAT.
struct ModeloMininodo {
  float vin = 9.06f, vbat = 4.09f, diodo = 0.21f, vcc = 3.28f;
  float caidaVin = 0.21f, caidaVinCargando = 0.34f;
  float vinFuga = 0.48f;          // A0_0 con rele Vin abierto y BAT cerrado
  float adbRazon = 0.157f;        // divisor de ADCBAT
  float i1mA = 2.10f;             // consumo del nodo desde Vin
  float iCargaMA = 157.0f;        // corriente del cargador si la pila no esta llena
  float vbatRecarga = 4.05f;      // el cargador carga bajo esta tension
  float subeCargando = 0.28f;     // la tension en bornes sube mientras carga
  float i2uAconVin = 480.0f, i2uAconVinCargando = -14.0f, i2uAsoloBat = 423.0f;
  bool diodoAbierto = false, diodoCorto = false;
} mm;

// Placa de las fotos del 10-12-2026: buena, con la pila medio descargada.
ModeloMininodo mininodoDescargado() {
  ModeloMininodo m;
  m.vin = 8.95f;
  m.vbat = 3.78f;
  m.i2uAsoloBat = 454.0f;
  return m;
}

bool mnCargandoSim() { return releVinOn() && releBatOn() && mm.vbat < mm.vbatRecarga; }
float mnVbatBornes() { return mm.vbat + (mnCargandoSim() ? mm.subeCargando : 0.0f); }

float mnVsys() {
  if (releVinOn()) return mm.vin - (mnCargandoSim() ? mm.caidaVinCargando : mm.caidaVin);
  if (releBatOn() && !mm.diodoAbierto) return mm.vbat - (mm.diodoCorto ? 0.0f : mm.diodo);
  return 0.0f;
}

void cargarMininodo() {
  M.vA0 = [](int i) -> float {
    float vin = releVinOn() ? mm.vin : (releBatOn() ? mm.vinFuga : 0.0f);
    float vsys = mnVsys();
    float vcc = (vsys > 3.45f) ? mm.vcc : std::max(0.0f, vsys - 0.15f);
    switch (i) {
      case 0: return vin;
      case 1: return mnVbatBornes();
      case 2: return vsys;
      default: return vcc;
    }
  };
  M.vA1 = [](int i) -> float { return (i == 3) ? mnVbatBornes() * mm.adbRazon : 0.0f; };
  M.i1 = []() -> float {
    if (!releVinOn()) return ruido(3e-6f);
    return (mm.i1mA + (mnCargandoSim() ? mm.iCargaMA : 0.0f)) * 1e-3f + ruido(20e-6f);
  };
  M.i2 = []() -> float {
    if (!releBatOn()) return ruido(0.3e-6f);
    float uA = !releVinOn() ? mm.i2uAsoloBat : (mnCargandoSim() ? mm.i2uAconVinCargando : mm.i2uAconVin);
    return uA * 1e-6f + ruido(2e-6f);
  };
  M.vbus1 = []() -> float { return releVinOn() ? mm.vin : 0.0f; };
  M.vbus2 = []() -> float { return mnVbatBornes(); };
  M.ruidoAds_V = 0.0005f;
}

struct ModeloHidro {
  float rango = 10.0f;      // mH2O del hidro bajo prueba
  float ganancia = 1.0f;    // error de ganancia
  float offset_m = 0.0f;    // error de cero [m]
  float curva = 0.0f;       // comba cuadratica [fraccion del FS en la mitad]
  bool abiertoHid = false, abiertoRef = false;   // lazo cortado
  std::vector<float> niveles;   // escalones de presion [m]
  uint32_t t0 = 0, hold = 4000, rampa = 1500;
} mh;

float hiPresion(uint32_t t) {
  if (mh.niveles.empty()) return 0.0f;
  uint32_t dt = t - mh.t0, paso = mh.hold + mh.rampa;
  size_t k = dt / paso;
  if (k + 1 >= mh.niveles.size()) return mh.niveles.back();
  uint32_t r = dt % paso;
  if (r < mh.hold) return mh.niveles[k];
  float a = (r - mh.hold) / (float)mh.rampa;
  return mh.niveles[k] + a * (mh.niveles[k + 1] - mh.niveles[k]);
}

// Placa hija del hidro: resistencia de 165 Ohm a GND en cada lazo (V = I x 165 Ohm).
// mh.abiertoHid / mh.abiertoRef simulan un lazo cortado (0 mA).
void cargarHidro() {
  M.vA1 = [](int i) -> float {
    float p = hiPresion(M.t_ms);
    if (i == 1) {
      if (mh.abiertoRef) return 0.0f;
      float I = 4.0f + 16.0f * p / (10.0f * 10.19716f);
      I = std::max(3.8f, std::min(20.8f, I));
      return I * 0.165f;
    }
    if (i == 0) {
      if (mh.abiertoHid) return 0.0f;
      float u = p / mh.rango;
      float y = u * mh.ganancia + mh.offset_m / mh.rango + mh.curva * 4.0f * u * (1.0f - u);
      float I = std::max(3.8f, std::min(20.8f, 4.0f + 16.0f * y));
      return I * 0.165f;
    }
    return 0.0f;
  };
  M.vA0 = [](int) -> float { return 0.0f; };
  M.i1 = []() -> float { return 0.0f; };
  M.i2 = []() -> float { return 0.0f; };
  M.ruidoAds_V = 0.0003f;
}

// Lleva el hidro a CONFIG con el rango pedido y arranca la medicion.
void hidroIniciar(float rango, std::vector<float> niveles) {
  mh.rango = rango;
  mh.niveles = {0.0f};
  while (hiEstado != HI_CONFIG) apretar(PIN_BTN_OK);
  while (hiRango > rango) apretar(PIN_BTN_DOWN);
  while (hiRango < rango) apretar(PIN_BTN_UP);
  correr(1500);
  mh.niveles = niveles;
  apretar(PIN_BTN_OK);
  mh.t0 = M.t_ms;
}

void hidroCorrerPerfil() {
  correr((uint32_t)mh.niveles.size() * (mh.hold + mh.rampa) + 2000);
}

// ---------------------------------------------------------------------
//  Escenarios
// ---------------------------------------------------------------------
void arrancar() {
  Serial.log = &logSerial;
  setup();
  correr(1200);
}

void pruebaArranque() {
  printf("\n== Arranque y sin placa ==\n");
  CHECK(hwAdsA0 && hwAdsA1 && hwIna1 && hwIna2, "hw %d %d %d %d", hwAdsA0, hwAdsA1, hwIna1, hwIna2);
  CHECK(INA2_RANGO_FINO, "INA228 deberia quedar en rango fino");
  CHECK(simIna228.cfg == 0x0010, "INA228 CONFIG = 0x%04X", simIna228.cfg);
  CHECK(simIna228.adc == 0xBB6B, "INA228 ADC_CONFIG = 0x%04X", simIna228.adc);
  CHECK(simIna219.cfg == 0x3FFF, "INA219 CONFIG = 0x%04X", simIna219.cfg);
  CHECK(M.pinOut[PIN_RELE_VIN] == HIGH && M.pinOut[PIN_RELE_BAT] == HIGH, "reles deben partir OFF");
  CHECK(lcd.creados == 0x6, "caracteres propios 1 y 2");
  CHECK(perfilActual() == PERF_SIN_PLACA && placaActual == N_PLACAS - 1, "placa %d", placaActual);
  CHECK(lcdContiene("Conecte placa hija"), "pantalla sin placa");
  mostrar("sin placa");
  apretar(PIN_BTN_DOWN);
  correr(600);
  mostrar("sin placa, pagina 2 (ADS)");
  apretar(PIN_BTN_DOWN);
  correr(600);
  mostrar("sin placa, pagina 3 (INA y chips)");
  CHECK(lcdContiene("A49v A48v I40v I41v"), "estado de chips");
  apretar(PIN_BTN_DOWN);
}

void pruebaDeteccion() {
  printf("\n== Deteccion de placas (R +-2 %%, ganancia ADC 0,94..1,06, Vcc 3,25..3,35) ==\n");
  const float ganancias[] = {0.94f, 1.0f, 1.06f};
  const float tolR[] = {0.98f, 1.0f, 1.02f};
  const float vccs[] = {3.25f, 3.35f};
  int casos = 0;
  for (uint8_t k = 0; k < N_PLACAS; k++) {
    for (float g : ganancias)
      for (float tr : tolR)
        for (float vc : vccs) {
          M.a0Ganancia = g;
          M.vccDet = vc;
          float r = (PLACAS[k].rId >= R_INF) ? 1e12f : PLACAS[k].rId * tr;
          conectar(r);
          casos++;
          CHECK(placaActual == (int8_t)k, "%s con g=%.2f R=%.0f Vcc=%.2f -> %s", PLACAS[k].nombre, g, r, vc,
                placaActual >= 0 ? PLACAS[placaActual].nombre : "?");
          CHECK(M.pinOut[PIN_RELE_VIN] == HIGH && M.pinOut[PIN_RELE_BAT] == HIGH, "reles OFF al cambiar");
        }
  }
  M.a0Ganancia = 1.0f;
  M.vccDet = 3.3f;
  printf("  %d combinaciones probadas\n", casos);
  // Margen relativo real entre placas (sin contar el corto)
  float margen = 1e9f;
  for (uint8_t k = 1; k + 1 < N_PLACAS; k++) {
    float c = detCuentasEsperadas(PLACAS[k].rId);
    float lo = detUmbral[k - 1], hi = detUmbral[k];
    margen = std::min(margen, std::min(c / lo - 1.0f, 1.0f - c / hi) * 100.0f);
  }
  printf("  margen minimo entre placas: +-%.1f %% de la lectura\n", margen);
  CHECK(margen > 10.0f, "margen %.1f %%", margen);
  conectar(2200.0f);
  correr(400);
  mostrar("SOIL-ADAPT (sin test propio)");
  CHECK(lcdContiene("Test no definido aun"), "generico");
  conectar(0.0f);
  mostrar("DET en corto");
  conectar(1e12f);
}

void pruebaMininodoBueno() {
  printf("\n== Mininodo bueno (pila llena) ==\n");
  mm = ModeloMininodo();
  cargarMininodo();
  conectar(1000.0f);
  CHECK(perfilActual() == PERF_MININODO, "perfil");
  CHECK(simIna219.cfg == 0x27FF, "INA219 debe pasar a PGA 40 mV: 0x%04X", simIna219.cfg);
  correr(300);
  mostrar("mininodo en espera");
  CHECK(filaLcd(0) == "Placa MININODO      " && filaLcd(1) == "UP: carga bateria   " &&
        filaLcd(2) == std::string(20, ' ') && filaLcd(3) == "OK: iniciar prueba  ", "pantalla de inicio");
  logSerial.clear();
  apretar(PIN_BTN_OK);
  correr(1500);
  mostrar("paso 2 (BAT)");
  CHECK(releBatOn() && !releVinOn(), "paso 2: solo BAT");
  correr(3000);
  mostrar("paso 3 (BAT + Vin)");
  CHECK(releBatOn() && releVinOn(), "paso 3: BAT y Vin");
  correr(4000);
  CHECK(mnEstado == MN_FIN, "estado %d", mnEstado);
  CHECK(mnAprobado, "debe aprobar");
  CHECK(!releBatOn() && !releVinOn(), "reles OFF al terminar");
  CHECK(lcdIgualFb(), "LCD = framebuffer");
  mostrar("resultado pag 1");
  CHECK(lcdContiene("APROBADO"), "texto aprobado");
  float i2 = mnMed[MF_BAT][MV_I2];
  float i1 = mnMed[MF_BAT_VIN][MV_I1];
  printf("  I1 = %.3f mA (real 2,100)   I2 solo BAT = %.1f uA (real 423,0)\n", i1, i2);
  CHECK(fabsf(i1 - 2.10f) < 0.06f, "I1 %.3f", i1);
  CHECK(fabsf(i2 - 423.0f) < 8.0f, "I2 %.1f", i2);
  CHECK(lcdContiene("I2  42"), "la pagina 1 muestra I2 del paso 2 (~423 uA)");
  CHECK(fabsf(mnMed[MF_BAT][MV_VSYS] - 3.88f) < 0.01f, "Vsys sin Vin %.3f", mnMed[MF_BAT][MV_VSYS]);
  CHECK(mnEval[CK_ADB_1] && mnOk[CK_ADB_1] && mnOk[CK_ADB_2], "ADCBAT/Vbat evaluado y bueno");
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("resultado pag 2");
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("resultado pag 3");
  apretar(PIN_BTN_DOWN);
  correr(300);
  CHECK(pagina == 0, "vuelve a pag 1");
  CHECK(logContiene("[MININODO] APROBADO"), "log serie");
  for (auto& l : logSerial)
    if (l.find("[MININODO] APROBADO") != std::string::npos) printf("  serie: %s", l.c_str());
  apretar(PIN_BTN_UP);
  correr(300);
  CHECK(mnEstado == MN_ESPERA && lcdContiene("UP: carga bateria"), "UP en la pagina 1 vuelve al inicio");

  printf("\n== Mininodo bueno con la pila medio descargada (fotos del tester) ==\n");
  mm = mininodoDescargado();
  apretar(PIN_BTN_OK);
  correr(9000);
  const float* b = mnMed[MF_BAT];
  const float* c = mnMed[MF_BAT_VIN];
  printf("  solo BAT: Vbat %.2f Vsys %.2f Vcc %.2f I2 %.0f uA | BAT+Vin: Vin %.2f Vbat %.2f Vsys %.2f I1 %.1f mA I2 %.0f uA\n",
         b[MV_VBAT], b[MV_VSYS], b[MV_VCC], b[MV_I2], c[MV_VIN], c[MV_VBAT], c[MV_VSYS], c[MV_I1], c[MV_I2]);
  CHECK(mnEstado == MN_FIN && mnAprobado, "la placa de las fotos debe aprobar");
  for (uint8_t k = 0; k < CK_N; k++) CHECK(!mnEval[k] || mnOk[k], "prueba %u fallo", k);
  mostrar("pila 3,78 V, pag 1 (foto 1)");
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("pila 3,78 V, pag 2 (foto 2)");
}

bool mnCorrerTest() {
  apretar(PIN_BTN_OK);
  correr(9000);
  return mnEstado == MN_FIN && mnAprobado;
}

void pruebaMininodoFallas() {
  printf("\n== Mininodo con fallas ==\n");
  mm = ModeloMininodo(); mm.vcc = 3.05f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VCC_2], "Vcc baja debe rechazar");
  mostrar("Vcc 3,05 V");
  mm = ModeloMininodo(); mm.i2uAsoloBat = 900.0f;
  CHECK(!mnCorrerTest() && !mnOk[CK_I2] && mnOk[CK_I1], "I2 alta (solo BAT) debe rechazar");
  mostrar("I2 900 uA solo BAT");
  mm = ModeloMininodo(); mm.diodoAbierto = true;
  CHECK(!mnCorrerTest() && !mnOk[CK_VSYS_1] && mnOk[CK_VSYS_2], "diodo abierto debe rechazar");
  mostrar("diodo abierto, pag 1");
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("diodo abierto, pag 2");
  mm = ModeloMininodo(); mm.diodoCorto = true;
  CHECK(!mnCorrerTest() && !mnOk[CK_VSYS_1], "diodo en corto (Vsys = Vbat) debe rechazar");
  mm = ModeloMininodo(); mm.caidaVin = 0.9f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VSYS_2], "caida Vin - Vsys de 0,9 V debe rechazar");
  mm = ModeloMininodo(); mm.vin = 7.5f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VIN_ON], "Vin baja debe rechazar");
  mm = ModeloMininodo(); mm.vbat = 3.30f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VBAT_1], "pila bajo 3,40 V debe rechazar");
  mostrar("pila a 3,30 V");
  mm = ModeloMininodo(); mm.vbat = 4.30f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VBAT_1] && !mnOk[CK_VBAT_2], "pila sobre 4,25 V debe rechazar");
  mm = ModeloMininodo(); mm.vinFuga = 1.5f;
  CHECK(!mnCorrerTest() && !mnOk[CK_VIN_OFF], "Vin sin rele sobre 1 V debe rechazar");
  mm = ModeloMininodo(); mm.adbRazon = 0.180f;   // divisor equivocado (+15 %)
  CHECK(!mnCorrerTest() && !mnOk[CK_ADB_1] && !mnOk[CK_ADB_2], "divisor ADCBAT malo debe rechazar");
  mostrar("divisor ADCBAT +15 %");
  mm = ModeloMininodo(); mm.i1mA = 0.5f;
  CHECK(!mnCorrerTest() && !mnOk[CK_I1], "I1 bajo el consumo minimo debe rechazar");
  mm = ModeloMininodo(); mm.vbat = 3.6f; mm.iCargaMA = 300.0f;
  CHECK(!mnCorrerTest() && !mnOk[CK_I1], "I1 sobre 250 mA debe rechazar");
  mm = ModeloMininodo(); mm.i1mA = 600.0f;   // satura el INA219 en PGA 40 mV
  CHECK(!mnCorrerTest() && !mnOk[CK_I1], "I1 saturada debe rechazar");
  mostrar("I1 saturada (600 mA)");

  printf("\n== Mininodo: la pila puede estar a cualquier carga ==\n");
  for (float v : {3.45f, 3.60f, 3.78f, 3.95f, 4.09f, 4.20f}) {
    mm = mininodoDescargado();
    mm.vbat = v;
    bool ok = mnCorrerTest();
    printf("  Vbat %.2f V: Vsys %.2f Vcc %.2f, con Vin I1 %.1f mA -> %s\n", v, mnMed[MF_BAT][MV_VSYS],
           mnMed[MF_BAT][MV_VCC], mnMed[MF_BAT_VIN][MV_I1], ok ? "APROBADO" : "RECHAZADO");
    CHECK(ok, "pila a %.2f V debe aprobar", v);
  }

  printf("\n== Mininodo: bordes de tolerancia (+-4 %% pasa, +-6 %% falla) ==\n");
  for (float f : {0.96f, 1.04f, 0.94f, 1.06f}) {
    bool debe = (f > 0.95f && f < 1.05f);
    mm = ModeloMininodo(); mm.vin *= f; mm.caidaVin *= f;   // Vin y Vsys con Vin se mueven juntos
    CHECK(mnCorrerTest() == debe, "Vin x%.2f", f);
    mm = ModeloMininodo(); mm.vcc *= f;
    CHECK(mnCorrerTest() == debe, "Vcc x%.2f", f);
    mm = ModeloMininodo(); mm.adbRazon *= f;
    CHECK(mnCorrerTest() == debe, "ADCBAT/Vbat x%.2f", f);
  }
  for (float f : {0.85f, 1.15f, 0.75f, 1.25f}) {
    bool debe = (f > 0.8f && f < 1.2f);
    mm = ModeloMininodo(); mm.i2uAsoloBat = MN_REF_I2_UA * f;
    CHECK(mnCorrerTest() == debe, "I2 x%.2f", f);
  }
  for (float f : {0.85f, 0.75f}) {
    mm = ModeloMininodo(); mm.i1mA = MN_REF_I1_MA * f;
    CHECK(mnCorrerTest() == (f > 0.8f), "I1 x%.2f", f);
  }
  mm = ModeloMininodo();
  CHECK(mnCorrerTest(), "vuelve a aprobar");

  printf("\n== Mininodo: cancelar con OK y retirar la placa ==\n");
  apretar(PIN_BTN_OK);
  correr(3000);
  CHECK(releBatOn(), "en curso");
  apretar(PIN_BTN_OK);
  correr(200);
  CHECK(mnEstado == MN_ESPERA && !releBatOn() && !releVinOn(), "OK cancela y apaga reles");
  apretar(PIN_BTN_OK);
  correr(5000);
  CHECK(releBatOn() && releVinOn(), "paso 3 en curso");
  M.rId = 1e12f;
  correr(700);
  CHECK(!releBatOn() && !releVinOn(), "reles OFF al retirar la placa");
  CHECK(perfilActual() == PERF_SIN_PLACA, "sin placa");
}

void pruebaMininodoCarga() {
  printf("\n== Mininodo: modo carga ==\n");
  mm = mininodoDescargado();
  cargarMininodo();
  conectar(1000.0f);
  CHECK(mnEstado == MN_ESPERA, "inicio");
  // Mantener UP 2 s: abre el modo carga, pero no arranca la carga (sin repeticion)
  M.pulsos.push_back({PIN_BTN_UP, M.t_ms, M.t_ms + 2000});
  correr(2300);
  CHECK(mnEstado == MN_CARGA && !mnCargando && !releBatOn() && !releVinOn(),
        "mantener UP no arranca la carga");
  mostrar("modo carga, antes de cargar");
  CHECK(filaLcd(0) == "UP:cargar  DN:stop  " && lcdContiene("Ponga el mininodo y") &&
        lcdContiene("apriete los pernos") && lcdContiene("OFF"), "pantalla antes de cargar");
  apretar(PIN_BTN_OK);
  CHECK(mnEstado == MN_CARGA && !releBatOn(), "OK no hace nada en el modo carga");
  apretar(PIN_BTN_UP);
  correr(5000);
  CHECK(mnCargando && releBatOn() && releVinOn(), "UP carga: rele BAT y rele Vin ON");
  mostrar("cargando (pila a 3,78 V)");
  CHECK(lcdContiene("Vbat  4.06V") && lcdContiene("I1 Vin  159.1 mA") && lcdContiene("I2   -1"),
        "Vbat, I1 e I2 en pantalla");
  CHECK(lcdContiene("00:05"), "tiempo de carga");
  correr(120000);
  CHECK(lcdContiene("02:05"), "tiempo de carga a los 2 min");
  apretar(PIN_BTN_DOWN);
  correr(300);
  CHECK(mnEstado == MN_ESPERA && !mnCargando && !releBatOn() && !releVinOn(), "DN apaga todo y vuelve al inicio");
  CHECK(logContiene("[MININODO] carga detenida"), "log de carga");

  // Pila llena: el cargador termina, I1 baja al consumo del nodo -> LLENA
  mm = ModeloMininodo(); mm.vbat = 4.12f;
  apretar(PIN_BTN_UP);
  apretar(PIN_BTN_UP);
  correr(1500);
  CHECK(lcdContiene("LLENA"), "pila llena");
  mostrar("pila llena");
  apretar(PIN_BTN_DOWN);

  // Proteccion: Vbat sobre 4,30 V corta la carga
  mm = ModeloMininodo(); mm.vbat = 4.35f;
  apretar(PIN_BTN_UP);
  apretar(PIN_BTN_UP);
  correr(1000);
  CHECK(mnCargaCorte && !mnCargando && !releBatOn() && !releVinOn(), "corte por Vbat alta");
  mostrar("corte por Vbat alta");
  apretar(PIN_BTN_DOWN);
  CHECK(mnEstado == MN_ESPERA, "DN vuelve al inicio despues del corte");

  // Retirar la placa mientras carga: reles OFF
  mm = mininodoDescargado();
  apretar(PIN_BTN_UP);
  apretar(PIN_BTN_UP);
  correr(500);
  CHECK(mnCargando && releBatOn(), "cargando");
  M.rId = 1e12f;
  correr(700);
  CHECK(!releBatOn() && !releVinOn() && perfilActual() == PERF_SIN_PLACA, "reles OFF al retirar la placa cargando");
}

void pruebaMininodoSinIna228() {
  printf("\n== Mininodo sin INA228 ==\n");
  M.hayIna2 = false;
  M.pulsos.push_back({PIN_BTN_OK, M.t_ms + 2500, M.t_ms + 2700});
  setup();
  correr(1500);
  CHECK(!hwIna2, "INA228 ausente");
  cargarMininodo();
  mm = ModeloMininodo();
  conectar(1000.0f);
  CHECK(!mnCorrerTest() && !mnOk[CK_I2], "sin INA228 debe rechazar");
  mostrar("sin INA228");
  CHECK(lcdContiene("I2 ----uA"), "muestra ----");
  conectar(1e12f);
  M.hayIna2 = true;
  M.pulsos.clear();
  setup();
  correr(1500);
  CHECK(hwIna2, "INA228 de vuelta");
}

void pruebaHidro() {
  printf("\n== Hidroestatico ==\n");
  cargarHidro();
  mh = ModeloHidro();
  conectar(4700.0f);
  CHECK(perfilActual() == PERF_HIDRO, "perfil hidro");
  correr(500);
  mostrar("hidro config");

  // Cero con 165 Ohm: 4 mA = 0,66 V debe leerse como 0 m (antes daba 20 % del rango)
  CHECK(fabsf(hiVref - 0.660f) < 0.002f && fabsf(hiVhid - 0.660f) < 0.002f,
        "0,66 V a presion cero: Vref %.4f Vhid %.4f", hiVref, hiVhid);
  CHECK(fabsf(hiXm) < 0.05f && fabsf(hiYm) < 0.05f, "0 m a presion cero: ref %.3f hid %.3f", hiXm, hiYm);
  CHECK(fabsf(hiIhid - 4.0f) < 0.01f && fabsf(hiIref - 4.0f) < 0.01f, "4 mA a presion cero");
  CHECK(lcdContiene("Vref0.660 Vhid0.660"), "tensiones crudas en pantalla");
  // Tabla de transformacion: 3,3 V = X, 1,98 V = X/2
  for (unsigned r : {10u, 100u, 200u}) {
    hiRango = (uint16_t)r;
    CHECK(fabsf(metrosDesdeMA(mAdesdeV(3.300f, HI_V_4MA_HID, HI_V_20MA_HID), r) - r) < 1e-3f, "3,3 V = %u m", r);
    CHECK(fabsf(metrosDesdeMA(mAdesdeV(1.980f, HI_V_4MA_HID, HI_V_20MA_HID), r) - r / 2.0f) < 1e-3f, "1,98 V = %u/2 m", r);
    CHECK(fabsf(metrosDesdeMA(mAdesdeV(0.660f, HI_V_4MA_HID, HI_V_20MA_HID), r)) < 1e-4f, "0,66 V = 0 m");
  }
  hiRango = HI_RANGO_MIN;
  // Medio rango real: 50 m en un hidro de 100 m
  mh = ModeloHidro();
  mh.rango = 100.0f;
  mh.niveles = {50.0f};
  hiRango = 100;
  correr(400);
  CHECK(fabsf(hiYm - 50.0f) < 0.05f && fabsf(hiXm - 50.0f) < 0.05f && fabsf(hiIhid - 12.0f) < 0.01f,
        "50 m: hid %.3f ref %.3f I %.3f", hiYm, hiXm, hiIhid);
  mostrar("config, 50 m en hidro de 100 m");
  mh = ModeloHidro();
  hiRango = HI_RANGO_MIN;
  correr(400);
  // Repeticion de UP: mantener 4 s llega al maximo
  M.pulsos.push_back({PIN_BTN_UP, M.t_ms, M.t_ms + 4000});
  correr(4200);
  CHECK(hiRango == HI_RANGO_MAX, "rango con repeticion: %u", hiRango);
  apretar(PIN_BTN_UP);
  CHECK(hiRango == HI_RANGO_MAX, "no pasa de 200");
  M.pulsos.push_back({PIN_BTN_DOWN, M.t_ms, M.t_ms + 4000});
  correr(4200);
  CHECK(hiRango == HI_RANGO_MIN, "rango baja a 10: %u", hiRango);

  struct Caso { const char* nombre; float rango; float gan; float off; float curva; std::vector<float> niv; bool aprueba; HiVeredicto v; };
  std::vector<Caso> casos = {
    {"10 m bueno", 10, 1.0f, 0.0f, 0.0f, {0, 2, 4, 6, 8, 10, 5, 0}, true, HV_APROBADO},
    {"100 m bueno", 100, 1.0f, 0.0f, 0.0f, {0, 20, 40, 60, 80, 100, 0}, true, HV_APROBADO},
    {"200 m bueno (presostato llega a 102 m)", 200, 1.0f, 0.0f, 0.0f, {0, 20, 40, 60, 80, 100}, true, HV_APROBADO},
    {"100 m ganancia +3 %", 100, 1.03f, 0.0f, 0.0f, {0, 20, 40, 60, 80, 100}, false, HV_RECHAZADO_ERR},
    {"100 m cero +2 m", 100, 1.0f, 2.0f, 0.0f, {0, 20, 40, 60, 80, 100}, false, HV_RECHAZADO_ERR},
    {"100 m comba 1 % (dentro de tolerancia)", 100, 1.0f, 0.0f, 0.010f, {0, 20, 40, 60, 80, 100}, true, HV_APROBADO},
    {"100 m comba 3 %", 100, 1.0f, 0.0f, 0.030f, {0, 20, 40, 60, 80, 100}, false, HV_RECHAZADO_ERR},
    {"10 m comba 4 % (error < tol, R2 bajo)", 10, 1.0f, 0.0f, 0.040f, {0, 2, 4, 6, 8, 10}, false, HV_RECHAZADO_R2},
    {"100 m pocos puntos", 100, 1.0f, 0.0f, 0.0f, {0, 50, 100}, false, HV_FALTAN_PTOS},
    {"100 m poco recorrido", 100, 1.0f, 0.0f, 0.0f, {0, 6, 12, 18, 24, 30}, false, HV_FALTA_RANGO},
    // Presostato de 10 bar (101,97 m) conectado como hidro, con rango 100 m: 2 % de ganancia
    {"presostato 10 bar como hidro, hasta 100 m", 100, 100.0f / 101.97f, 0.0f, 0.0f, {0, 20, 40, 60, 80, 100}, false, HV_RECHAZADO_ERR},
    {"presostato 10 bar como hidro, hasta 60 m", 100, 100.0f / 101.97f, 0.0f, 0.0f, {0, 12, 24, 36, 48, 60}, true, HV_APROBADO},
  };
  for (auto& c : casos) {
    mh = ModeloHidro();
    mh.ganancia = c.gan;
    mh.offset_m = c.off;
    mh.curva = c.curva;
    hidroIniciar(c.rango, c.niv);
    hidroCorrerPerfil();
    printf("  %-40s ptos=%u R2=%.6f emax=%.3f m tol=%.3f m -> %s\n", c.nombre, hiNPtos, hiR2Ok ? hiR2 : -1.0f,
           hiErrMax, hiTolerancia(), hiVeredicto == HV_APROBADO ? "APROBADO" : "no aprobado");
    CHECK(hiVeredicto == c.v, "%s: veredicto %d, esperado %d", c.nombre, hiVeredicto, c.v);
    mostrar(c.nombre);
    if (c.aprueba) {
      CHECK(lcdIgualFb(), "LCD = framebuffer");
    }
  }

  // Paginas de puntos
  mh = ModeloHidro();
  hidroIniciar(100, {0, 20, 40, 60, 80, 100});
  hidroCorrerPerfil();
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("puntos 1-3");
  apretar(PIN_BTN_DOWN);
  correr(300);
  mostrar("puntos 4-6");
  apretar(PIN_BTN_DOWN);
  correr(300);
  CHECK(pagina == 0, "vuelve a la pagina principal");

  // Lazo abierto: 0 V con 165 Ohm = 0 mA. Avisa y no toma puntos.
  for (int lado = 0; lado < 2; lado++) {
    mh = ModeloHidro();
    hidroIniciar(10, {0, 5, 10});
    if (lado == 0) mh.abiertoHid = true; else mh.abiertoRef = true;
    bool aviso = false;
    for (int k = 0; k < 40; k++) {
      correr(200);
      if (lcdContiene(lado == 0 ? "Hidro fuera 4-20mA" : "Ref fuera 4-20mA")) aviso = true;
    }
    CHECK(aviso, "aviso de lazo abierto (%s)", lado == 0 ? "hidro" : "ref");
    CHECK(hiNPtos == 0, "sin puntos con lazo abierto (%s): %u", lado == 0 ? "hidro" : "ref", hiNPtos);
    CHECK(lado == 0 ? hiFuera : hiRefFuera, "bandera de lazo abierto");
    for (int k = 0; k < 8 && !lcdContiene("fuera 4-20mA"); k++) correr(200);
    mostrar(lado == 0 ? "lazo del hidro abierto" : "lazo del presostato abierto");
  }

  // Sobrepresion en un hidro de 10 m
  mh = ModeloHidro();
  hidroIniciar(10, {0, 5, 15, 15});
  hidroCorrerPerfil();
  bool vioAviso = false;
  for (int k = 0; k < 8; k++) {
    correr(200);
    if (lcdContiene("SOBREPRESION")) vioAviso = true;
  }
  CHECK(vioAviso, "aviso de sobrepresion");
  CHECK(hiNPtos == 2, "no agrega puntos sobre el rango: %u", hiNPtos);
  for (int k = 0; k < 8 && !lcdContiene("SOBREPRESION"); k++) correr(200);
  mostrar("sobrepresion (10 m a 15 m)");

  // OK reinicia para otro sensor
  apretar(PIN_BTN_OK);
  correr(300);
  CHECK(hiEstado == HI_CONFIG && hiNPtos == 0 && hiRango == 10, "OK reinicia y conserva el rango");
  mostrar("reinicio");
}

int main(int argc, char** argv) {
  Serial.eco = (argc > 1 && std::string(argv[1]) == "-v");
  arrancar();
  pruebaArranque();
  pruebaDeteccion();
  pruebaMininodoBueno();
  pruebaMininodoFallas();
  pruebaMininodoCarga();
  pruebaMininodoSinIna228();
  pruebaHidro();
  CHECK(M.lcdFueraDeFila == 0, "escrituras fuera de la fila: %d", M.lcdFueraDeFila);
  printf("\n%d pruebas, %d fallas\n", pruebas, fallas);
  return fallas ? 1 : 0;
}
