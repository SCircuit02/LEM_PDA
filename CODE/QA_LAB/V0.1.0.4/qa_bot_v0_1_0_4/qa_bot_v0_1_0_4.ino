/*
 * =====================================================================
 *  LEM QA Bot · Tester de laboratorio · v0.1.0.4
 * =====================================================================
 *  Placa     : ESP8266 (NodeMCU o Wemos D1 mini). Core esp8266 3.x.
 *  Pantalla  : LCD 20x4 I2C (PCF8574, 0x27).
 *  Botones   : UP, OK, DOWN (activos en HIGH, pull-down externo).
 *  Medicion  : ADS1115 0x49 (canales A0_x) y ADS1115 0x48 (canales A1_x).
 *              INA219 0x40 (INA1) e INA228 0x41 (INA2, reemplaza al 2o INA219).
 *  Reles     : rele Vin (GPIO0) y rele BAT (GPIO2), activos en LOW.
 *
 *  El tester lee la resistencia R_ID de la placa hija en el pin DET y
 *  entra solo al test de esa placa. No hay menu.
 *
 *  Librerias : "Adafruit ADS1X15" (instala tambien "Adafruit BusIO").
 *              "LiquidCrystal I2C" (Frank de Brabander).
 *  INA219 e INA228 usan un driver propio por registros, sin libreria.
 * =====================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP8266WiFi.h>
#include <Adafruit_ADS1X15.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// =====================================================================
//  1. VERSION
// =====================================================================
#define FW_VERSION "0.1.0.4"
const char FW_FIRMA[] = "v0.1.0.4  Ian Wolter";   // 20 caracteres, fila 4 del arranque

// =====================================================================
//  2. PINES DEL ESP8266
// =====================================================================
const uint8_t I2C_PIN_SDA  = 4;    // D2
const uint8_t I2C_PIN_SCL  = 5;    // D1
const uint8_t PIN_BTN_UP   = 12;   // D6
const uint8_t PIN_BTN_OK   = 13;   // D7
const uint8_t PIN_BTN_DOWN = 14;   // D5
const uint8_t PIN_RELE_VIN = 0;    // D3  (RELAY1 en la v0.0.4)
const uint8_t PIN_RELE_BAT = 2;    // D4  (RELAY2 en la v0.0.4)
// DET (deteccion de placa) entra por A0.

const uint8_t BTN_ACTIVO = HIGH;   // boton apretado = HIGH
const uint8_t RELE_ON    = LOW;    // modulo de reles activo en LOW
const uint8_t RELE_OFF   = HIGH;   // GPIO0 y GPIO2 deben estar en HIGH al arrancar

// Direcciones I2C
const uint8_t I2C_LCD    = 0x27;
const uint8_t I2C_ADS_A0 = 0x49;   // canales A0_0..A0_3
const uint8_t I2C_ADS_A1 = 0x48;   // canales A1_0..A1_3
const uint8_t I2C_INA1   = 0x40;   // INA219
const uint8_t I2C_INA2   = 0x41;   // INA228

/*
 * =====================================================================
 *  3. CONECTOR DE SALIDA A PLACAS HIJAS  (IDC 2x12, 24 pines)
 * =====================================================================
 *  PROPUESTA: si el PCB ya tiene otra numeracion, cambiar solo la
 *  columna "Pin". Las senales y su destino en el tester son fijos.
 *
 *  Pin  Senal     Va a (tester)                   Rango / uso
 *   1   GND       GND comun
 *   2   GND       GND comun
 *   3   +3V3      3V3 del ESP8266                 solo logica, < 100 mA
 *   4   VFUENTE   fuente de prueba del tester     9 V hacia INA1+ (mininodo)
 *   5   DET       A0 del ESP8266 + 10k a 3V3      R_ID de la placa hija entre DET y GND
 *   6   GND       GND comun (retorno analogico)
 *   7   A0_0      ADS 0x49 AIN3, divisor /3       0 a 9,9 V   mininodo: Vin
 *   8   A0_1      ADS 0x49 AIN2, divisor /2       0 a 6,6 V   mininodo: Vbat
 *   9   A0_2      ADS 0x49 AIN1, divisor /3       0 a 9,9 V   mininodo: Vsys
 *  10   A0_3      ADS 0x49 AIN0, divisor /2       0 a 6,6 V   mininodo: Vcc
 *  11   A1_0      ADS 0x48 AIN3, directo          0 a 3,3 V   hidro: sensor a probar
 *  12   A1_1      ADS 0x48 AIN2, directo          0 a 3,3 V   hidro: presostato guia
 *  13   A1_2      ADS 0x48 AIN1, directo          0 a 3,3 V   libre
 *  14   A1_3      ADS 0x48 AIN0, directo          0 a 3,3 V   mininodo: ADCBAT
 *  15   INA1+     INA219 0x40 VIN+                lado fuente
 *  16   INA1-     INA219 0x40 VIN-                lado carga
 *  17   INA2+     INA228 0x41 IN+                 lado fuente
 *  18   INA2-     INA228 0x41 IN-                 lado carga
 *  19   RLV_COM   rele Vin, comun                 GPIO0 (D3)
 *  20   RLV_NO    rele Vin, normal abierto
 *  21   RLB_COM   rele BAT, comun                 GPIO2 (D4)
 *  22   RLB_NO    rele BAT, normal abierto
 *  23   GND       GND comun
 *  24   NC        reservado
 *
 *  - Los rangos de A0_x suponen VDD del ADS = 3,3 V. Ningun pin del ADS
 *    puede pasar VDD + 0,3 V. Con VDD = 5 V el limite es el fondo de
 *    escala: 4,096 V x divisor.
 *  - La placa hija decide como conectar en serie fuente, INA y rele.
 *    Mininodo: VFUENTE -> INA1 -> rele Vin -> Vin del DUT, y
 *              bateria  -> INA2 -> rele BAT -> BAT del DUT.
 */

/*
 * =====================================================================
 *  4. RESISTENCIAS R_ID (identifican la placa hija)
 * =====================================================================
 *  El tester tiene 10 kOhm de 3V3 a DET. DET va directo al A0 del ESP.
 *  La R_ID va en la placa hija, de DET a GND. (Si va de DET a 3V3 queda
 *  en paralelo con los 10k y DET marca siempre 3,3 V.)
 *
 *    V_DET = 3,3 V x R_ID / (R_ID + 10k)
 *
 *  El A0 de la placa NodeMCU/D1 mini tiene un divisor 220k/100k: el ADC
 *  llega a 1023 con 3,2 V y carga a DET con 320k. El firmware lo incluye.
 *
 *   R_ID (E12, 1 %)  V_DET    Cuentas   Placa
 *   0 Ohm (puente)   0,00 V      0      error: DET en corto
 *   1,0 k            0,30 V     96      MININODO
 *   1,5 k            0,43 V    137      SENSE-ADAPT
 *   2,2 k            0,59 V    189      SOIL-ADAPT
 *   3,3 k            0,81 V    260      WEATHER-ADAPT
 *   4,7 k            1,05 V    334      HIDROESTATICO
 *   6,8 k            1,32 V    422      LEMBOX
 *   12 k             1,77 V    566      LEMCONTROL
 *   27 k             2,35 V    753      reservada
 *   sin R_ID         3,20 V   1023      sin placa
 *
 *  Los valores siguen una escala logaritmica: el error del ADC del ESP8266
 *  es proporcional a la lectura. Cada placa ocupa la ventana hasta la media
 *  geometrica con sus vecinas. El margen minimo es de +-11 % de la lectura.
 */

// Perfil de test que abre cada placa
enum Perfil : uint8_t { PERF_SIN_PLACA, PERF_CORTO, PERF_GENERICO, PERF_MININODO, PERF_HIDRO };

struct Placa {
  const char* nombre;   // maximo 16 caracteres
  float       rId;      // ohm (R_INF = sin resistencia)
  Perfil      perfil;
};

const float R_INF = 1.0e12f;

// Orden obligatorio: R_ID de menor a mayor.
const Placa PLACAS[] = {
  {"DET EN CORTO",  0.0f,     PERF_CORTO},
  {"MININODO",      1000.0f,  PERF_MININODO},
  {"SENSE-ADAPT",   1500.0f,  PERF_GENERICO},
  {"SOIL-ADAPT",    2200.0f,  PERF_GENERICO},
  {"WEATHER-ADAPT", 3300.0f,  PERF_GENERICO},
  {"HIDROESTATICO", 4700.0f,  PERF_HIDRO},
  {"LEMBOX",        6800.0f,  PERF_GENERICO},
  {"LEMCONTROL",    12000.0f, PERF_GENERICO},
  {"RESERVADA 27k", 27000.0f, PERF_GENERICO},
  {"SIN PLACA",     R_INF,    PERF_SIN_PLACA},
};
const uint8_t N_PLACAS = sizeof(PLACAS) / sizeof(PLACAS[0]);

const float    DET_VCC        = 3.3f;       // tension del pull-up de DET
const float    DET_R_PULLUP   = 10000.0f;   // R del tester, de 3V3 a DET
const float    A0_R_ARRIBA    = 220000.0f;  // divisor de la placa ESP
const float    A0_R_ABAJO     = 100000.0f;
const float    A0_VREF        = 1.0f;       // fondo de escala del ADC interno
const uint8_t  DET_MUESTRAS   = 8;          // promedio por lectura
const uint8_t  DET_CONFIRMAR  = 5;          // lecturas iguales seguidas para cambiar de placa
const uint16_t DET_PERIODO_MS = 100;

// =====================================================================
//  5. CANALES ANALOGICOS (ADS1115 con GAIN_ONE: +-4,096 V, 125 uV/cuenta)
// =====================================================================
//  A0_i esta en el ADS 0x49, canal AIN(3 - i).
//  A1_i esta en el ADS 0x48, canal AIN(3 - i).  (Igual que la v0.0.4.)
const float ADS_V_POR_CUENTA = 0.000125f;
const float DIV_A0[4] = {3.0f, 2.0f, 3.0f, 2.0f};   // divisores del tester en A0_0..A0_3
const float DIV_A1[4] = {1.0f, 1.0f, 1.0f, 1.0f};   // A1_x van directo

// =====================================================================
//  6. MEDIDORES DE CORRIENTE
// =====================================================================
//  INA1 = INA219 0x40. Resolucion real: 10 uV / R_shunt (0,1 mA con 0,1 Ohm).
//  INA2 = INA228 0x41. 20 bit. Resolucion: 78 nV / R_shunt (rango fino).
const float INA1_SHUNT_OHM = 0.100f;   // R100 del modulo INA219
const float INA2_SHUNT_OHM = 0.015f;   // R015 del modulo Adafruit INA228. Ver README.
const float INA2_IMAX_A    = 2.0f;     // corriente maxima en INA2; elige el rango del ADC
// Rango fino (+-40,96 mV) si la caida maxima cabe. Si no, rango normal (+-163,84 mV).
const bool  INA2_RANGO_FINO = (INA2_IMAX_A * INA2_SHUNT_OHM) <= 0.04096f;

// INA219: BRNG = 32 V, BADC = SADC = 128 promedios (68 ms), modo shunt + bus continuo.
const uint16_t INA219_CFG_BASE  = (1u << 13) | (0xFu << 7) | (0xFu << 3) | 0x7u;
const uint8_t  INA219_PGA_40MV  = 0;   // +-40 mV  -> 400 mA con 0,1 Ohm (mininodo)
const uint8_t  INA219_PGA_320MV = 3;   // +-320 mV -> 3,2 A con 0,1 Ohm (resto)

// INA228: MODE = 0xB (shunt + bus continuo), VBUSCT = VSHCT = 1052 us, AVG = 64.
// Entrega un dato nuevo cada ~135 ms.
const uint16_t INA228_ADC_CFG = (0xBu << 12) | (5u << 9) | (5u << 6) | (5u << 3) | 3u;

// =====================================================================
//  7. CRITERIOS DEL MININODO (editar aqui)
// =====================================================================
//  Pantalla de inicio: OK inicia el test, UP abre el modo carga.
//
//  Secuencia al apretar OK:
//    Paso 1  reles OFF     -> mide la corriente de reposo (informativo)
//    Paso 2  rele BAT ON   -> sin Vin: Vsys sale de la bateria por el diodo
//    Paso 3  + rele Vin ON -> con la fuente de 9 V (si la pila no esta llena, carga)
//    Fin     reles OFF y resultado
//
//  La bateria puede estar a cualquier carga entre MN_VBAT_MIN y MN_VBAT_MAX.
//  Vsys y Vcc se comparan con lo que corresponde a la Vbat y la Vin medidas,
//  con +-MN_TOL_V. Las referencias salen de 2 placas buenas en este tester:
//  una con la pila a 4,09 V y otra a 3,78 V (4,06 V cargando).
//
//  Bateria (A0_1), pasos 2 y 3
const float MN_VBAT_MIN    = 3.40f;    // [V] bajo esto: cargar la pila antes del test
const float MN_VBAT_MAX    = 4.25f;    // [V] sobre esto: sobrecarga
//  Paso 2: solo BAT (sin Vin)
const float MN_CAIDA_BAT   = 0.21f;    // Vsys esperado = Vbat - 0,21 V (diodo Schottky)
const float MN_VIN_OFF_MAX = 1.00f;    // A0_0 sin rele Vin: maximo [V]. Fuga normal ~0,48 V.
const float MN_REF_I2_UA   = 440.0f;   // INA228 [uA]. Placas buenas: 423 y 454 uA.
//  Paso 3: BAT + Vin
const float MN_REF_VIN     = 9.06f;    // A0_0 [V]
const float MN_CAIDA_VIN   = 0.21f;    // Vsys esperado = Vin - 0,21 V (0,34 V cargando la pila)
const float MN_REF_I1_MA   = 2.10f;    // INA219 [mA]: consumo del nodo con la pila llena
const float MN_I1_MAX_MA   = 250.0f;   // INA219 [mA]: consumo + carga (159 mA con la pila a 3,78 V)
//  Vcc (A0_3), pasos 2 y 3
const float MN_REF_VCC     = 3.28f;    // [V]
const float MN_LDO_CAIDA   = 0.15f;    // con Vsys baja, Vcc esperado = Vsys - 0,15 V
//  Tolerancias
const float MN_TOL_V       = 0.05f;    // +-5 % en cada tension
const float MN_TOL_I       = 0.20f;    // +-20 % en I2 y en el minimo de I1
//  ADCBAT (A1_3): divisor de la bateria en el nodo. Da 0,644 V con 4,1 V:
//  razon 0,157, o sea R_arriba = 5,37 x R_abajo. Se revisa en los pasos 2 y 3.
const float MN_ADB_RAZON   = 0.157f;   // ADCBAT / Vbat. 0 = solo mostrar.
const float MN_ADB_TOL     = 0.05f;    // +-5 % de esa razon
const bool  MN_RESTAR_REPOSO  = false;   // true: resta la corriente del paso 1 (cero)
const uint16_t MN_T_REPOSO_MS  = 800;
const uint16_t MN_T_ESTAB_MS   = 2000;   // espera despues de cada rele
const uint16_t MN_T_MEDIR_MS   = 1500;   // ventana de promedio
const uint16_t MN_T_MUESTRA_MS = 150;
//  Modo carga (UP en la pantalla de inicio)
const float    MN_CARGA_VBAT_CORTE = 4.30f;   // corta la carga si Vbat pasa esto [V]
const float    MN_CARGA_VBAT_LLENA = 4.10f;   // "LLENA": Vbat sobre esto...
const float    MN_CARGA_I_LLENA_MA = 10.0f;   // ...e I1 bajo esto (el cargador termino)
const uint16_t MN_CARGA_MUESTRA_MS = 300;

// =====================================================================
//  8. CRITERIOS DEL HIDROESTATICO (editar aqui)
// =====================================================================
//  A1_0 = hidro a probar (4-20 mA = 0..X mH2O, X = rango elegido con UP/DOWN).
//  A1_1 = presostato guia (4-20 mA = 0..10 bar = 0..101,97 mH2O).
//  Los 2 canales van al ADS 0x48, sin divisor. La placa hija convierte la
//  corriente con una resistencia de 165 Ohm a GND: V = I x 165 Ohm.
//
//  Tabla de transformacion (teorica):
//    V en A1_x   Corriente   % del rango   Columna de agua
//    0,660 V      4 mA          0 %         0
//    1,320 V      8 mA         25 %         X / 4
//    1,980 V     12 mA         50 %         X / 2
//    2,640 V     16 mA         75 %         3X / 4
//    3,300 V     20 mA        100 %         X
//
//    columna [m] = (V - 0,66) / (3,30 - 0,66) x X
//
//  Si un canal no da justo 0,66 V con 4 mA (tolerancia de la resistencia),
//  medir V con 4 mA y con 20 mA y copiar esos valores aqui.
const float    HI_V_4MA_HID       = 0.660f;  // V en A1_0 con 4 mA  (4 mA x 165 Ohm)
const float    HI_V_20MA_HID      = 3.300f;  // V en A1_0 con 20 mA (20 mA x 165 Ohm)
const float    HI_V_4MA_REF       = 0.660f;  // V en A1_1 con 4 mA
const float    HI_V_20MA_REF      = 3.300f;  // V en A1_1 con 20 mA
const float    HI_PRESO_FS_BAR    = 10.0f;   // fondo de escala del presostato
const float    HI_PRESO_EXACT_PCT = 0.5f;    // exactitud del presostato [% de su FS]
const float    HI_TOL_PCT_FS      = 1.0f;    // error admitido del hidro [% de su rango]
const float    HI_R2_MIN          = 0.999f;  // linealidad minima
const uint8_t  HI_PTOS_MIN        = 5;       // puntos estables minimos
const float    HI_SPAN_MIN_PCT    = 50.0f;   // recorrido minimo [% del rango comparable]
const float    HI_SEP_PCT         = 5.0f;    // separacion entre puntos [% del rango comparable]
const float    HI_ESTAB_PCT_FS    = 0.3f;    // variacion maxima en la ventana [% FS de cada sensor]
const uint8_t  HI_VENTANA         = 8;       // muestras para decidir "estable"
const uint16_t HI_T_MUESTRA_MS    = 100;
const uint16_t HI_RANGO_MIN       = 10;      // mH2O
const uint16_t HI_RANGO_MAX       = 200;
const uint16_t HI_RANGO_PASO      = 10;
const uint8_t  HI_MAX_PTOS        = 24;
const float    M_H2O_POR_BAR      = 10.19716f;   // 1 bar = 10,197 mH2O (4 C, g normal)

// =====================================================================
//  9. TIPOS
// =====================================================================
enum Evento : uint8_t { EV_NADA, EV_UP, EV_OK, EV_DOWN };

struct Boton {
  uint8_t  pin;
  bool     estable;    // estado sin rebote (true = apretado)
  bool     crudo;      // ultima lectura
  uint32_t tCrudo;     // ultimo cambio de la lectura
  uint32_t tRepite;    // proxima repeticion al mantener
};

// Valores que mide el test del mininodo
enum MnValor : uint8_t { MV_VIN, MV_VBAT, MV_VSYS, MV_VCC, MV_ADB, MV_I1, MV_I2, MV_N };
// Fases donde se guardan
enum MnFase : uint8_t { MF_REPOSO, MF_BAT, MF_BAT_VIN, MF_N };
enum MnEstado : uint8_t { MN_ESPERA, MN_CARGA, MN_REPOSO, MN_BAT_ESTAB, MN_BAT_MEDIR,
                          MN_VIN_ESTAB, MN_VIN_MEDIR, MN_FIN };
// Pruebas: _1 = paso 2 (solo BAT), _2 = paso 3 (BAT + Vin)
enum MnCheck : uint8_t { CK_VIN_OFF, CK_VBAT_1, CK_VSYS_1, CK_VCC_1, CK_ADB_1,
                         CK_VIN_ON, CK_VBAT_2, CK_VSYS_2, CK_VCC_2, CK_ADB_2,
                         CK_I1, CK_I2, CK_N };

struct Acum {
  double   suma[MV_N];
  uint16_t n[MV_N];
};

enum HiEstado : uint8_t { HI_CONFIG, HI_MIDIENDO };
enum HiVeredicto : uint8_t { HV_ESPERA, HV_FALTAN_PTOS, HV_FALTA_RANGO,
                             HV_RECHAZADO_ERR, HV_RECHAZADO_R2, HV_APROBADO, HV_NINGUNO };

struct HiPunto {
  double   sx;   // suma de presion de referencia [mH2O]
  double   sy;   // suma de presion del hidro [mH2O]
  uint16_t n;
};

// =====================================================================
//  10. ESTADO GLOBAL
// =====================================================================
LiquidCrystal_I2C lcd(I2C_LCD, 20, 4);
Adafruit_ADS1115  adsA0;   // 0x49
Adafruit_ADS1115  adsA1;   // 0x48

bool hwAdsA0 = false, hwAdsA1 = false, hwIna1 = false, hwIna2 = false;
uint8_t ina1Pga = INA219_PGA_320MV;

// Pantalla: se dibuja en fb y lcdVolcar() escribe solo lo que cambio.
char fb[4][21];
char lcdVisto[4][20];
uint8_t CAR_OK[8]  = {0x00, 0x01, 0x03, 0x16, 0x1C, 0x08, 0x00, 0x00};   // visto bueno
uint8_t CAR_MAL[8] = {0x00, 0x1B, 0x0E, 0x04, 0x0E, 0x1B, 0x00, 0x00};   // cruz
const char C_OK     = '\x01';
const char C_MAL    = '\x02';
const char C_BLOQUE = (char)0xFF;
const uint16_t LCD_PERIODO_MS = 200;

Boton btnUp   = {PIN_BTN_UP,   false, false, 0, 0};
Boton btnOk   = {PIN_BTN_OK,   false, false, 0, 0};
Boton btnDown = {PIN_BTN_DOWN, false, false, 0, 0};
const uint16_t BTN_ANTIRREBOTE_MS = 30;
const uint16_t BTN_REPITE_INI_MS  = 600;
const uint16_t BTN_REPITE_MS      = 150;

// Deteccion de placa
float   detUmbral[N_PLACAS - 1];
float   detCuentas     = 1023.0f;
int8_t  placaActual    = -1;   // -1 = todavia sin decidir
int8_t  placaCandidata = -1;
uint8_t placaRepite    = 0;
uint8_t pagina         = 0;

// Mininodo
MnEstado mnEstado   = MN_ESPERA;
uint32_t mnT0       = 0;
uint32_t mnTInicio  = 0;
uint32_t mnTMuestra = 0;
Acum     mnAcum;
float    mnMed[MF_N][MV_N];
bool     mnOk[CK_N];
bool     mnEval[CK_N];
bool     mnAprobado = false;
// Modo carga
bool     mnCargando = false;
bool     mnCargaCorte = false;
uint32_t mnTCarga = 0;
uint32_t mnTCargaMuestra = 0;
float    mnCVbat = NAN, mnCI1 = NAN, mnCI2 = NAN;

// Hidroestatico
HiEstado    hiEstado    = HI_CONFIG;
uint16_t    hiRango     = HI_RANGO_MIN;
HiPunto     hiPtos[HI_MAX_PTOS];
uint8_t     hiNPtos     = 0;
float       hiVx[HI_VENTANA];
float       hiVy[HI_VENTANA];
uint8_t     hiVn = 0, hiVi = 0;
float       hiIhid = NAN, hiIref = NAN, hiXm = NAN, hiYm = NAN;
bool        hiEstable = false, hiSobre = false, hiFuera = false, hiRefFuera = false;
float       hiVhid = NAN, hiVref = NAN;   // tension cruda en A1_0 y A1_1
float       hiR2 = 0.0f, hiPend = 0.0f, hiOffset = 0.0f;
bool        hiR2Ok = false;
float       hiErrMax = 0.0f, hiSpan = 0.0f;
int8_t      hiPeor = -1;
HiVeredicto hiVeredicto = HV_ESPERA;
HiVeredicto hiVeredictoLog = HV_NINGUNO;
uint32_t    hiTMuestra = 0;

// Vista generica (placas sin test propio y diagnostico)
float    genA0[4] = {NAN, NAN, NAN, NAN};
float    genA1[4] = {NAN, NAN, NAN, NAN};
float    genI1 = NAN, genV1 = NAN, genI2 = NAN, genV2 = NAN;
uint32_t tGen = 0;

uint32_t tDet = 0, tDibujo = 0;

// =====================================================================
//  11. I2C DE BAJO NIVEL
// =====================================================================
bool i2cPresente(uint8_t dir) {
  Wire.beginTransmission(dir);
  return Wire.endTransmission() == 0;
}

bool i2cEscribir16(uint8_t dir, uint8_t reg, uint16_t v) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  Wire.write((uint8_t)(v >> 8));
  Wire.write((uint8_t)(v & 0xFF));
  return Wire.endTransmission() == 0;
}

bool i2cLeer(uint8_t dir, uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(dir, n) != n) return false;
  for (uint8_t k = 0; k < n; k++) buf[k] = (uint8_t)Wire.read();
  return true;
}

bool i2cLeer16(uint8_t dir, uint8_t reg, uint16_t* v) {
  uint8_t b[2];
  if (!i2cLeer(dir, reg, b, 2)) return false;
  *v = (uint16_t)(((uint16_t)b[0] << 8) | b[1]);
  return true;
}

bool i2cLeer24(uint8_t dir, uint8_t reg, uint32_t* v) {
  uint8_t b[3];
  if (!i2cLeer(dir, reg, b, 3)) return false;
  *v = ((uint32_t)b[0] << 16) | ((uint32_t)b[1] << 8) | b[2];
  return true;
}

// =====================================================================
//  12. INA219 (INA1, 0x40)
// =====================================================================
bool ina219Configurar(uint8_t pga) {
  uint16_t cfg = (uint16_t)(INA219_CFG_BASE | ((uint16_t)pga << 11));
  uint16_t leido = 0;
  if (!i2cEscribir16(I2C_INA1, 0x00, cfg)) return false;
  if (!i2cLeer16(I2C_INA1, 0x00, &leido)) return false;
  if (leido != cfg) return false;
  ina1Pga = pga;
  return true;
}

// Corriente en mA. NAN si no hay INA219. +-1e9 si el shunt esta saturado.
float ina1Corriente_mA() {
  if (!hwIna1) return NAN;
  uint16_t r = 0;
  if (!i2cLeer16(I2C_INA1, 0x01, &r)) return NAN;
  int16_t raw = (int16_t)r;                       // LSB = 10 uV
  int16_t lim = (ina1Pga == INA219_PGA_40MV) ? 3990 : 31990;
  if (raw >= lim) return 1.0e9f;
  if (raw <= -lim) return -1.0e9f;
  return (raw * 0.01f) / INA1_SHUNT_OHM;          // mV / Ohm = mA
}

float ina1Bus_V() {
  if (!hwIna1) return NAN;
  uint16_t r = 0;
  if (!i2cLeer16(I2C_INA1, 0x02, &r)) return NAN;
  return (r >> 3) * 0.004f;                       // LSB = 4 mV
}

// =====================================================================
//  13. INA228 (INA2, 0x41)
// =====================================================================
bool ina228Iniciar() {
  uint16_t fab = 0, dev = 0, l0 = 0, l1 = 0;
  if (!i2cLeer16(I2C_INA2, 0x3E, &fab) || fab != 0x5449) return false;      // "TI"
  if (!i2cLeer16(I2C_INA2, 0x3F, &dev) || (dev >> 4) != 0x228) return false;
  i2cEscribir16(I2C_INA2, 0x00, 0x8000);                                     // reset
  delay(3);
  uint16_t cfg = INA2_RANGO_FINO ? 0x0010 : 0x0000;                          // ADCRANGE
  if (!i2cEscribir16(I2C_INA2, 0x00, cfg)) return false;
  if (!i2cEscribir16(I2C_INA2, 0x01, INA228_ADC_CFG)) return false;
  if (!i2cLeer16(I2C_INA2, 0x00, &l0) || !i2cLeer16(I2C_INA2, 0x01, &l1)) return false;
  return l0 == cfg && l1 == INA228_ADC_CFG;
}

// Corriente en uA. NAN si no hay INA228. +-1e9 si el shunt esta saturado.
float ina2Corriente_uA() {
  if (!hwIna2) return NAN;
  uint32_t r = 0;
  if (!i2cLeer24(I2C_INA2, 0x04, &r)) return NAN;      // VSHUNT, 20 bit con signo
  int32_t v = (int32_t)(r >> 4);
  if (v & 0x80000L) v -= 0x100000L;
  if (v >= 0x7FFFFL) return 1.0e9f;
  if (v <= -0x80000L) return -1.0e9f;
  float uV = v * (INA2_RANGO_FINO ? 0.078125f : 0.3125f);
  return uV / INA2_SHUNT_OHM;                          // uV / Ohm = uA
}

float ina2Bus_V() {
  if (!hwIna2) return NAN;
  uint32_t r = 0;
  if (!i2cLeer24(I2C_INA2, 0x05, &r)) return NAN;      // VBUS, LSB = 195,3125 uV
  return (r >> 4) * 195.3125e-6f;
}

// =====================================================================
//  14. ADS1115
// =====================================================================
// Tension en el conector (ya multiplicada por el divisor). NAN si no hay ADS.
float adsLeer(Adafruit_ADS1115* ads, bool hay, uint8_t i, float divisor) {
  if (!hay) return NAN;
  int16_t c = (int16_t)ads->readADC_SingleEnded((uint8_t)(3 - i));
  return c * ADS_V_POR_CUENTA * divisor;
}

float leerA0(uint8_t i) { return adsLeer(&adsA0, hwAdsA0, i, DIV_A0[i]); }
float leerA1(uint8_t i) { return adsLeer(&adsA1, hwAdsA1, i, DIV_A1[i]); }

// =====================================================================
//  15. RELES
// =====================================================================
void releVin(bool on) { digitalWrite(PIN_RELE_VIN, on ? RELE_ON : RELE_OFF); }
void releBat(bool on) { digitalWrite(PIN_RELE_BAT, on ? RELE_ON : RELE_OFF); }
void relesApagar()    { releVin(false); releBat(false); }

// =====================================================================
//  16. PANTALLA
// =====================================================================
void fbLimpiar() {
  for (uint8_t f = 0; f < 4; f++) {
    memset(fb[f], ' ', 20);
    fb[f][20] = 0;
  }
}

void fbTexto(uint8_t col, uint8_t fila, const char* s) {
  if (fila > 3) return;
  while (*s && col < 20) fb[fila][col++] = *s++;
}

void fbPrintf(uint8_t col, uint8_t fila, const char* fmt, ...) __attribute__((format(printf, 3, 4)));
void fbPrintf(uint8_t col, uint8_t fila, const char* fmt, ...) {
  char b[48];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  fbTexto(col, fila, b);
}

void fbCar(uint8_t col, uint8_t fila, char c) {
  if (fila < 4 && col < 20) fb[fila][col] = c;
}

void lcdRedibujar() {
  lcd.clear();
  memset(lcdVisto, ' ', sizeof(lcdVisto));
}

// Escribe en el LCD solo los caracteres que cambiaron. Evita el parpadeo.
void lcdVolcar() {
  for (uint8_t f = 0; f < 4; f++) {
    uint8_t c = 0;
    while (c < 20) {
      if (fb[f][c] == lcdVisto[f][c]) { c++; continue; }
      lcd.setCursor(c, f);
      while (c < 20 && fb[f][c] != lcdVisto[f][c]) {
        lcd.write((uint8_t)fb[f][c]);
        lcdVisto[f][c] = fb[f][c];
        c++;
      }
    }
  }
}

// Escribe v en 'ancho' caracteres, a la derecha, con hasta maxDec decimales.
// Quita decimales si no cabe. NAN -> "----". Fuera de rango -> "####".
void fmtNum(char* out, float v, uint8_t ancho, uint8_t maxDec, bool signo) {
  if (isnan(v)) {
    memset(out, '-', ancho);
    out[ancho] = 0;
    return;
  }
  char tmp[32];
  for (int8_t d = (int8_t)maxDec; d >= 0; d--) {
    float lim = 0.5f;
    for (int8_t k = 0; k < d; k++) lim *= 0.1f;
    float w = (fabsf(v) < lim) ? 0.0f : v;           // evita "-0.00"
    int n = snprintf(tmp, sizeof(tmp), signo ? "%+*.*f" : "%*.*f", (int)ancho, (int)d, (double)w);
    if (n > 0 && n <= ancho) {
      memcpy(out, tmp, (size_t)n + 1);
      return;
    }
  }
  memset(out, '#', ancho);
  out[ancho] = 0;
}

// Resistencia en texto corto (max. 6): "330", "4.70k", "22.0k", "sin R".
void fmtR(char* out, float r) {
  if (r >= 1.0e6f)      snprintf(out, 8, "sin R");
  else if (r < 1000.0f) snprintf(out, 8, "%.0f", (double)r);
  else if (r < 1.0e4f)  snprintf(out, 8, "%.2fk", (double)(r / 1000.0f));
  else if (r < 1.0e5f)  snprintf(out, 8, "%.1fk", (double)(r / 1000.0f));
  else                  snprintf(out, 8, "%.0fk", (double)(r / 1000.0f));
}

char marca(bool evaluado, bool ok) {
  if (!evaluado) return ' ';
  return ok ? C_OK : C_MAL;
}

// Celda de 9 caracteres: etiqueta(3) + valor(5) + marca(1). Ej.: "Vin 9.02v"
void fbCelda(uint8_t col, uint8_t fila, const char* etq, float v, char m) {
  char n[8];
  fmtNum(n, v, 5, 2, false);
  fbTexto(col, fila, etq);
  fbTexto(col + 3, fila, n);
  fbCar(col + 8, fila, m);
}

// Celda de corriente de 10 caracteres: etiqueta(2) + espacio + valor(4) + unidad(2) + marca.
// Ej.: "I1 3.40mA", "I2  500uA". En uA, sobre 999 uA pasa a mA.
void fbCorrienteMA(uint8_t col, uint8_t fila, const char* etq, float mA, char m) {
  char n[8];
  fmtNum(n, mA, 4, 2, false);
  fbPrintf(col, fila, "%s %smA", etq, n);
  fbCar(col + 9, fila, m);
}

void fbCorrienteUA(uint8_t col, uint8_t fila, const char* etq, float uA, char m) {
  char n[8];
  if (!isnan(uA) && fabsf(uA) >= 999.5f) {
    fmtNum(n, uA / 1000.0f, 4, 2, false);
    fbPrintf(col, fila, "%s %smA", etq, n);
  } else {
    fmtNum(n, uA, 4, 1, false);
    fbPrintf(col, fila, "%s %suA", etq, n);
  }
  fbCar(col + 9, fila, m);
}

// =====================================================================
//  17. BOTONES
// =====================================================================
// true en el flanco de apretar. Con 'repite', tambien al mantener apretado.
bool botonEvento(Boton* b, bool repite) {
  uint32_t ahora = millis();
  bool lectura = (digitalRead(b->pin) == BTN_ACTIVO);
  if (lectura != b->crudo) {
    b->crudo = lectura;
    b->tCrudo = ahora;
  }
  if (b->estable != b->crudo && ahora - b->tCrudo >= BTN_ANTIRREBOTE_MS) {
    b->estable = b->crudo;
    if (b->estable) {
      b->tRepite = ahora + BTN_REPITE_INI_MS;
      return true;
    }
  }
  if (repite && b->estable && (int32_t)(ahora - b->tRepite) >= 0) {
    b->tRepite = ahora + BTN_REPITE_MS;
    return true;
  }
  return false;
}

void botonSincronizar(Boton* b) {
  b->crudo = b->estable = (digitalRead(b->pin) == BTN_ACTIVO);
  b->tCrudo = millis();
  b->tRepite = millis() + BTN_REPITE_INI_MS;
}

// Espera que se apriete y suelte OK (solo en el arranque).
void esperarOk() {
  while (digitalRead(PIN_BTN_OK) == BTN_ACTIVO) delay(10);
  while (digitalRead(PIN_BTN_OK) != BTN_ACTIVO) delay(10);
  delay(BTN_ANTIRREBOTE_MS);
  while (digitalRead(PIN_BTN_OK) == BTN_ACTIVO) delay(10);
}

// =====================================================================
//  18. DETECCION DE PLACA
// =====================================================================
float detCuentasEsperadas(float rId) {
  const float rIn = A0_R_ARRIBA + A0_R_ABAJO;
  float rb = (rId >= R_INF) ? rIn : (rId * rIn) / (rId + rIn);
  float v = DET_VCC * rb / (rb + DET_R_PULLUP);
  float c = v * (A0_R_ABAJO / rIn) / A0_VREF * 1024.0f;
  return (c > 1023.0f) ? 1023.0f : c;
}

float detVoltios(float cuentas) {
  return cuentas / 1024.0f * A0_VREF * (A0_R_ARRIBA + A0_R_ABAJO) / A0_R_ABAJO;
}

// R_ID estimada a partir de la lectura (solo para mostrar).
float detResistencia(float cuentas) {
  const float rIn = A0_R_ARRIBA + A0_R_ABAJO;
  float v = detVoltios(cuentas);
  if (v <= 0.0f) return 0.0f;
  if (v >= DET_VCC) return R_INF;
  float rb = DET_R_PULLUP * v / (DET_VCC - v);
  float inv = 1.0f / rb - 1.0f / rIn;
  if (inv <= 0.0f) return R_INF;
  return 1.0f / inv;
}

void detPrepararUmbrales() {
  // Umbral = media geometrica entre vecinas (error proporcional a la lectura).
  // Entre el corto (0 cuentas) y la primera placa se usa la mitad.
  for (uint8_t k = 0; k + 1 < N_PLACAS; k++) {
    float a = detCuentasEsperadas(PLACAS[k].rId);
    float b = detCuentasEsperadas(PLACAS[k + 1].rId);
    detUmbral[k] = (a > 0.0f) ? sqrtf(a * b) : 0.5f * b;
  }
}

int8_t detDecodificar(float cuentas) {
  int8_t i = 0;
  while (i < (int8_t)(N_PLACAS - 1) && cuentas > detUmbral[i]) i++;
  return i;
}

void detImprimirTabla() {
  Serial.println(F("[DET] Placa            R_ID      cuentas  ventana"));
  for (uint8_t k = 0; k < N_PLACAS; k++) {
    float lo = (k == 0) ? 0.0f : detUmbral[k - 1];
    float hi = (k + 1 == N_PLACAS) ? 1023.0f : detUmbral[k];
    Serial.printf("[DET] %-16s %8.0f  %7.1f  %6.1f..%6.1f\n", PLACAS[k].nombre,
                  (double)(PLACAS[k].rId >= R_INF ? -1.0f : PLACAS[k].rId),
                  (double)detCuentasEsperadas(PLACAS[k].rId), (double)lo, (double)hi);
  }
}

Perfil perfilActual() {
  if (placaActual < 0) return PERF_SIN_PLACA;
  return PLACAS[placaActual].perfil;
}

// =====================================================================
//  19. PERFIL MININODO
// =====================================================================
void acumLimpiar(Acum* a) { memset(a, 0, sizeof(Acum)); }

void acumMuestra(Acum* a) {
  float v[MV_N];
  v[MV_VIN]  = leerA0(0);
  v[MV_VBAT] = leerA0(1);
  v[MV_VSYS] = leerA0(2);
  v[MV_VCC]  = leerA0(3);
  v[MV_ADB]  = leerA1(3);
  v[MV_I1]   = ina1Corriente_mA();
  v[MV_I2]   = ina2Corriente_uA();
  for (uint8_t k = 0; k < MV_N; k++) {
    if (!isnan(v[k])) {
      a->suma[k] += v[k];
      a->n[k]++;
    }
  }
}

void acumPromedio(const Acum* a, float* destino) {
  for (uint8_t k = 0; k < MV_N; k++) {
    destino[k] = a->n[k] ? (float)(a->suma[k] / a->n[k]) : NAN;
  }
}

// true si v esta a +-tol (fraccion) de ref. NAN -> false.
bool cercaDe(float v, float ref, float tol) { return fabsf(v - ref) <= fabsf(ref) * tol; }
bool enRango(float v, float lo, float hi) { return v >= lo && v <= hi; }   // NAN -> false

// Vcc esperado: 3,28 V, o Vsys - 0,15 V si Vsys queda baja (regulador sin margen).
float mnVccEsperado(float vsys) {
  float e = vsys - MN_LDO_CAIDA;
  return (e < MN_REF_VCC) ? e : MN_REF_VCC;
}

void mnReiniciar() {
  relesApagar();
  mnEstado = MN_ESPERA;
  mnAprobado = false;
  mnCargando = false;
  mnCargaCorte = false;
  for (uint8_t f = 0; f < MF_N; f++)
    for (uint8_t k = 0; k < MV_N; k++) mnMed[f][k] = NAN;
  for (uint8_t k = 0; k < CK_N; k++) { mnOk[k] = false; mnEval[k] = false; }
}

void mnPaso(MnEstado e) {
  mnEstado = e;
  mnT0 = millis();
  mnTMuestra = mnT0 - MN_T_MUESTRA_MS;   // primera muestra de inmediato
  acumLimpiar(&mnAcum);
}

void mnIniciar() {
  mnReiniciar();
  mnTInicio = millis();
  pagina = 0;
  mnPaso(MN_REPOSO);
  Serial.println(F("[MININODO] test iniciado"));
}

void mnEvaluar() {
  float* b = mnMed[MF_BAT];
  float* c = mnMed[MF_BAT_VIN];
  if (MN_RESTAR_REPOSO) {
    for (uint8_t k = MV_I1; k <= MV_I2; k++) {
      float cero = mnMed[MF_REPOSO][k];
      if (!isnan(cero)) { b[k] -= cero; c[k] -= cero; }
    }
  }
  for (uint8_t k = 0; k < CK_N; k++) mnEval[k] = true;
  // Paso 2: solo BAT. Vsys y Vcc segun la Vbat medida.
  mnOk[CK_VIN_OFF] = b[MV_VIN] <= MN_VIN_OFF_MAX;
  mnOk[CK_VBAT_1]  = enRango(b[MV_VBAT], MN_VBAT_MIN, MN_VBAT_MAX);
  mnOk[CK_VSYS_1]  = cercaDe(b[MV_VSYS], b[MV_VBAT] - MN_CAIDA_BAT, MN_TOL_V);
  mnOk[CK_VCC_1]   = cercaDe(b[MV_VCC], mnVccEsperado(b[MV_VSYS]), MN_TOL_V);
  mnOk[CK_I2]      = cercaDe(b[MV_I2], MN_REF_I2_UA, MN_TOL_I);
  // Paso 3: BAT + Vin. Vsys segun la Vin medida. I1 incluye la carga de la pila.
  mnOk[CK_VIN_ON]  = cercaDe(c[MV_VIN], MN_REF_VIN, MN_TOL_V);
  mnOk[CK_VBAT_2]  = enRango(c[MV_VBAT], MN_VBAT_MIN, MN_VBAT_MAX);
  mnOk[CK_VSYS_2]  = cercaDe(c[MV_VSYS], c[MV_VIN] - MN_CAIDA_VIN, MN_TOL_V);
  mnOk[CK_VCC_2]   = cercaDe(c[MV_VCC], mnVccEsperado(c[MV_VSYS]), MN_TOL_V);
  mnOk[CK_I1]      = enRango(c[MV_I1], MN_REF_I1_MA * (1.0f - MN_TOL_I), MN_I1_MAX_MA);
  bool adb = MN_ADB_RAZON > 0.0f;
  mnEval[CK_ADB_1] = adb;
  mnEval[CK_ADB_2] = adb;
  mnOk[CK_ADB_1]   = !adb || cercaDe(b[MV_ADB] / b[MV_VBAT], MN_ADB_RAZON, MN_ADB_TOL);
  mnOk[CK_ADB_2]   = !adb || cercaDe(c[MV_ADB] / c[MV_VBAT], MN_ADB_RAZON, MN_ADB_TOL);
  mnAprobado = true;
  for (uint8_t k = 0; k < CK_N; k++) {
    if (mnEval[k] && !mnOk[k]) mnAprobado = false;
  }
}

void mnLog() {
  const float* r = mnMed[MF_REPOSO];
  const float* b = mnMed[MF_BAT];
  const float* c = mnMed[MF_BAT_VIN];
  Serial.printf("[MININODO] %s;Vin=%.3f;Vin_off=%.3f;Vbat=%.3f;Vbat_bat=%.3f;Vsys=%.3f;"
                "Vsys_bat=%.3f;Vcc=%.3f;Vcc_bat=%.3f;ADCBAT=%.4f;ADCBAT_bat=%.4f;"
                "I1_mA=%.3f;I2_uA=%.1f;I1_bat_mA=%.3f;I2_bat_uA=%.1f;"
                "I1_reposo_mA=%.3f;I2_reposo_uA=%.1f\n",
                mnAprobado ? "APROBADO" : "RECHAZADO",
                (double)c[MV_VIN], (double)b[MV_VIN], (double)c[MV_VBAT], (double)b[MV_VBAT],
                (double)c[MV_VSYS], (double)b[MV_VSYS], (double)c[MV_VCC], (double)b[MV_VCC],
                (double)c[MV_ADB], (double)b[MV_ADB], (double)c[MV_I1], (double)c[MV_I2],
                (double)b[MV_I1], (double)b[MV_I2], (double)r[MV_I1], (double)r[MV_I2]);
  static const char* const NOMBRE_CK[CK_N] = {
    "Vin sin rele", "Vbat sin Vin", "Vsys sin Vin", "Vcc sin Vin", "ADCBAT/Vbat sin Vin",
    "Vin con rele", "Vbat con Vin", "Vsys con Vin", "Vcc con Vin", "ADCBAT/Vbat con Vin",
    "I1 con Vin", "I2 sin Vin"};
  for (uint8_t k = 0; k < CK_N; k++) {
    if (mnEval[k] && !mnOk[k]) Serial.printf("[MININODO]   falla: %s\n", NOMBRE_CK[k]);
  }
}

// ---- Modo carga: rele BAT + rele Vin, el cargador del nodo carga la pila ----
void mnCargaIniciar() {
  releBat(true);
  releVin(true);
  mnCargando = true;
  mnCargaCorte = false;
  mnTCarga = millis();
  Serial.println(F("[MININODO] carga iniciada"));
}

void mnCargaParar() {
  relesApagar();
  if (mnCargando) {
    Serial.printf("[MININODO] carga detenida: Vbat %.3f V, %lu s\n", (double)mnCVbat,
                  (unsigned long)((millis() - mnTCarga) / 1000));
  }
  mnCargando = false;
}

void mnCargaTick() {
  uint32_t ahora = millis();
  if (ahora - mnTCargaMuestra < MN_CARGA_MUESTRA_MS) return;
  mnTCargaMuestra = ahora;
  mnCVbat = leerA0(1);
  mnCI1 = ina1Corriente_mA();
  mnCI2 = ina2Corriente_uA();
  if (mnCargando && mnCVbat > MN_CARGA_VBAT_CORTE) {   // proteccion de la pila
    mnCargaParar();
    mnCargaCorte = true;
    Serial.println(F("[MININODO] carga cortada: Vbat sobre el limite"));
  }
}

void mnTick() {
  if (mnEstado == MN_CARGA) {
    mnCargaTick();
    return;
  }
  if (mnEstado == MN_ESPERA || mnEstado == MN_FIN) return;
  uint32_t ahora = millis();
  bool midiendo = (mnEstado == MN_REPOSO || mnEstado == MN_BAT_MEDIR || mnEstado == MN_VIN_MEDIR);
  if (midiendo && ahora - mnTMuestra >= MN_T_MUESTRA_MS) {
    mnTMuestra = ahora;
    acumMuestra(&mnAcum);
  }
  uint32_t t = millis() - mnT0;
  switch (mnEstado) {
    case MN_REPOSO:
      if (t >= MN_T_REPOSO_MS) {
        acumPromedio(&mnAcum, mnMed[MF_REPOSO]);
        releBat(true);
        mnPaso(MN_BAT_ESTAB);
      }
      break;
    case MN_BAT_ESTAB:
      if (t >= MN_T_ESTAB_MS) mnPaso(MN_BAT_MEDIR);
      break;
    case MN_BAT_MEDIR:
      if (t >= MN_T_MEDIR_MS) {
        acumPromedio(&mnAcum, mnMed[MF_BAT]);
        releVin(true);
        mnPaso(MN_VIN_ESTAB);
      }
      break;
    case MN_VIN_ESTAB:
      if (t >= MN_T_ESTAB_MS) mnPaso(MN_VIN_MEDIR);
      break;
    case MN_VIN_MEDIR:
      if (t >= MN_T_MEDIR_MS) {
        acumPromedio(&mnAcum, mnMed[MF_BAT_VIN]);
        relesApagar();
        mnEvaluar();
        mnEstado = MN_FIN;
        pagina = 0;
        mnLog();
      }
      break;
    default:
      break;
  }
}

void mnEvento(Evento ev) {
  switch (mnEstado) {
    case MN_ESPERA:
      if (ev == EV_OK) {
        mnIniciar();
      } else if (ev == EV_UP) {                   // abre el modo carga, reles todavia OFF
        relesApagar();
        mnEstado = MN_CARGA;
        mnCargando = false;
        mnCargaCorte = false;
        mnTCargaMuestra = millis() - MN_CARGA_MUESTRA_MS;
      }
      break;
    case MN_CARGA:
      if (ev == EV_UP && !mnCargando) {
        mnCargaIniciar();
      } else if (ev == EV_DOWN) {                 // apaga todo y vuelve al inicio
        mnCargaParar();
        mnEstado = MN_ESPERA;
      }
      break;                                      // OK no hace nada en este modo
    case MN_FIN:
      if (ev == EV_OK) mnIniciar();
      else if (ev == EV_DOWN) pagina = (uint8_t)((pagina + 1) % 3);
      else if (ev == EV_UP) {
        if (pagina == 0) mnEstado = MN_ESPERA;    // UP en la pagina 1 vuelve al inicio
        else pagina--;
      }
      break;
    default:   // test en curso: OK cancela
      if (ev == EV_OK) {
        mnReiniciar();
        Serial.println(F("[MININODO] test cancelado"));
      }
      break;
  }
}

void mnDibujarResultado() {
  const float* r = mnMed[MF_REPOSO];
  const float* b = mnMed[MF_BAT];
  const float* c = mnMed[MF_BAT_VIN];
  char t[12];
  if (pagina == 0) {
    // Valores con BAT + Vin. La marca resume todas las pruebas de esa senal.
    fbCelda(0, 0, "Vin", c[MV_VIN], marca(true, mnOk[CK_VIN_ON] && mnOk[CK_VIN_OFF]));
    fbCelda(10, 0, "Vbt", c[MV_VBAT], marca(true, mnOk[CK_VBAT_1] && mnOk[CK_VBAT_2]));
    fbCelda(0, 1, "Vsy", c[MV_VSYS], marca(true, mnOk[CK_VSYS_2] && mnOk[CK_VSYS_1]));
    fbCelda(10, 1, "Vcc", c[MV_VCC], marca(true, mnOk[CK_VCC_1] && mnOk[CK_VCC_2]));
    fbCorrienteMA(0, 2, "I1", c[MV_I1], marca(true, mnOk[CK_I1]));
    fbCorrienteUA(10, 2, "I2", b[MV_I2], marca(true, mnOk[CK_I2]));   // I2 del paso 2
    fbCelda(0, 3, "ADB", c[MV_ADB], marca(mnEval[CK_ADB_2], mnOk[CK_ADB_1] && mnOk[CK_ADB_2]));
    fbTexto(10, 3, mnAprobado ? "APROBADO" : "RECHAZADO");
  } else if (pagina == 1) {
    // Paso 2: solo bateria
    fbTexto(0, 0, "Sin Vin/solo BAT");
    fbTexto(17, 0, "2/3");
    fbCelda(0, 1, "Vin", b[MV_VIN], marca(true, mnOk[CK_VIN_OFF]));
    fbCelda(10, 1, "Vbt", b[MV_VBAT], marca(true, mnOk[CK_VBAT_1]));
    fbCelda(0, 2, "Vsy", b[MV_VSYS], marca(true, mnOk[CK_VSYS_1]));
    fbCelda(10, 2, "Vcc", b[MV_VCC], marca(true, mnOk[CK_VCC_1]));
    fbCorrienteMA(0, 3, "I1", b[MV_I1], ' ');
    fbCorrienteUA(10, 3, "I2", b[MV_I2], marca(true, mnOk[CK_I2]));
  } else {
    // Paso 1: reposo con reles abiertos + datos de la placa
    fbTexto(0, 0, "Reposo reles OFF");
    fbTexto(17, 0, "3/3");
    fbCorrienteMA(0, 1, "I1", r[MV_I1], ' ');
    fbCorrienteUA(10, 1, "I2", r[MV_I2], ' ');
    // Razon ADCBAT/Vbat en el paso 2 y en el paso 3
    char t2[12];
    fmtNum(t, b[MV_ADB] / b[MV_VBAT], 5, 3, false);
    fmtNum(t2, c[MV_ADB] / c[MV_VBAT], 5, 3, false);
    fbPrintf(0, 2, "ADB/Vb %s%c %s%c", t, marca(mnEval[CK_ADB_1], mnOk[CK_ADB_1]),
             t2, marca(mnEval[CK_ADB_2], mnOk[CK_ADB_2]));
    fmtR(t, detResistencia(detCuentas));
    fbPrintf(0, 3, "R_ID %-6sDET %4.2fV", t, (double)detVoltios(detCuentas));
  }
}

void mnDibujarProgreso() {
  uint8_t paso = 1;
  bool bat = false, vin = false;
  const char* accion = "Midiendo...";
  switch (mnEstado) {
    case MN_REPOSO:    paso = 1; accion = "Midiendo reposo..."; break;
    case MN_BAT_ESTAB: paso = 2; bat = true; accion = "Estabilizando..."; break;
    case MN_BAT_MEDIR: paso = 2; bat = true; break;
    case MN_VIN_ESTAB: paso = 3; bat = true; vin = true; accion = "Estabilizando..."; break;
    case MN_VIN_MEDIR: paso = 3; bat = true; vin = true; break;
    default: break;
  }
  fbPrintf(0, 0, "MININODO  Paso %u/3", (unsigned)paso);
  fbPrintf(0, 1, "Rele BAT:%-3s Vin:%s", bat ? "ON" : "OFF", vin ? "ON" : "OFF");
  const uint32_t total = (uint32_t)MN_T_REPOSO_MS + 2u * ((uint32_t)MN_T_ESTAB_MS + MN_T_MEDIR_MS);
  uint32_t trans = millis() - mnTInicio;
  uint8_t bloques = (uint8_t)((trans >= total) ? 20 : (trans * 20u) / total);
  for (uint8_t k = 0; k < bloques; k++) fbCar(k, 2, C_BLOQUE);
  fbTexto(0, 3, accion);
}

void mnDibujarCarga() {
  char n[10];
  fbTexto(0, 0, "UP:cargar  DN:stop");
  fmtNum(n, mnCVbat, 5, 2, false);
  fbPrintf(0, 1, "Vbat %sV", n);
  if (mnCargaCorte) {
    fbTexto(13, 1, "CORTE");
    fbPrintf(0, 2, "Vbat > %4.2fV: corte", (double)MN_CARGA_VBAT_CORTE);
    return;
  }
  if (!mnCargando) {
    fbTexto(13, 1, "OFF");
    fbTexto(0, 2, "Ponga el mininodo y");
    fbTexto(0, 3, "apriete los pernos");
    return;
  }
  if (mnCVbat >= MN_CARGA_VBAT_LLENA && mnCI1 <= MN_CARGA_I_LLENA_MA) {
    fbTexto(13, 1, "LLENA");
  } else {
    uint32_t seg = (millis() - mnTCarga) / 1000;
    if (seg < 6000) fbPrintf(13, 1, "%02lu:%02lu", (unsigned long)(seg / 60), (unsigned long)(seg % 60));
    else            fbPrintf(13, 1, "%luh%02lu", (unsigned long)(seg / 3600), (unsigned long)((seg / 60) % 60));
  }
  fmtNum(n, mnCI1, 6, 1, false);
  fbPrintf(0, 2, "I1 Vin %s mA", n);
  fmtNum(n, mnCI2, 7, 1, false);
  fbPrintf(0, 3, "I2 %s uA", n);
}

void mnDibujar() {
  switch (mnEstado) {
    case MN_ESPERA:
      fbPrintf(0, 0, "Placa %s", PLACAS[placaActual].nombre);
      fbTexto(0, 1, "UP: carga bateria");
      fbTexto(0, 3, "OK: iniciar prueba");
      break;
    case MN_CARGA:
      mnDibujarCarga();
      break;
    case MN_FIN:
      mnDibujarResultado();
      break;
    default:
      mnDibujarProgreso();
      break;
  }
}

// =====================================================================
//  20. PERFIL HIDROESTATICO
// =====================================================================
float hiFsRef_m() { return HI_PRESO_FS_BAR * M_H2O_POR_BAR; }

// Rango que el presostato puede comparar: el menor entre el hidro y el presostato.
float hiRangoComparable() {
  float r = (float)hiRango;
  return (r < hiFsRef_m()) ? r : hiFsRef_m();
}

// Error admitido por punto = tolerancia del hidro + exactitud del presostato.
float hiTolerancia() {
  return HI_TOL_PCT_FS / 100.0f * hiRango + HI_PRESO_EXACT_PCT / 100.0f * hiFsRef_m();
}

// Tension del canal -> corriente del lazo [mA], segun la tabla de la seccion 8.
float mAdesdeV(float v, float v4, float v20) { return 4.0f + 16.0f * (v - v4) / (v20 - v4); }

// Corriente del lazo [mA] -> columna de agua [m] para un sensor de 0..X m.
float metrosDesdeMA(float mA, float x) { return (mA - 4.0f) / 16.0f * x; }

void hiReiniciar() {
  hiEstado = HI_CONFIG;
  hiNPtos = 0;
  hiVn = 0;
  hiVi = 0;
  hiEstable = false;
  hiR2Ok = false;
  hiR2 = 0.0f;
  hiErrMax = 0.0f;
  hiSpan = 0.0f;
  hiPeor = -1;
  hiVeredicto = HV_ESPERA;
  hiVeredictoLog = HV_NINGUNO;
  pagina = 0;
}

void hiIniciar() {
  hiReiniciar();
  hiEstado = HI_MIDIENDO;
  Serial.printf("[HIDRO] inicio: rango %u mH2O, tolerancia %.2f m\n", (unsigned)hiRango,
                (double)hiTolerancia());
}

void hiAgregar(float x, float y) {
  float sep = HI_SEP_PCT / 100.0f * hiRangoComparable();
  int8_t cerca = -1;
  float dmin = 1.0e30f;
  for (uint8_t k = 0; k < hiNPtos; k++) {
    float d = fabsf(x - (float)(hiPtos[k].sx / hiPtos[k].n));
    if (d < dmin) { dmin = d; cerca = (int8_t)k; }
  }
  if (cerca >= 0 && dmin < sep) {
    hiPtos[cerca].sx += x;
    hiPtos[cerca].sy += y;
    hiPtos[cerca].n++;
    return;
  }
  if (hiNPtos >= HI_MAX_PTOS) return;
  hiPtos[hiNPtos].sx = x;
  hiPtos[hiNPtos].sy = y;
  hiPtos[hiNPtos].n = 1;
  hiNPtos++;
  Serial.printf("[HIDRO] punto %u: ref %.3f m  hidro %.3f m\n", (unsigned)hiNPtos, (double)x, (double)y);
}

void hiEvaluar() {
  uint8_t n = hiNPtos;
  hiErrMax = 0.0f;
  hiPeor = -1;
  hiR2Ok = false;
  hiSpan = 0.0f;
  if (n == 0) {
    hiVeredicto = HV_ESPERA;
  } else {
    double mx = 0.0, my = 0.0;
    float xmin = 1.0e30f, xmax = -1.0e30f;
    for (uint8_t k = 0; k < n; k++) {
      float x = (float)(hiPtos[k].sx / hiPtos[k].n);
      float y = (float)(hiPtos[k].sy / hiPtos[k].n);
      mx += x;
      my += y;
      if (x < xmin) xmin = x;
      if (x > xmax) xmax = x;
      float e = fabsf(y - x);
      if (e > hiErrMax) { hiErrMax = e; hiPeor = (int8_t)k; }
    }
    mx /= n;
    my /= n;
    hiSpan = xmax - xmin;
    if (n >= 3) {
      double sxx = 0.0, syy = 0.0, sxy = 0.0;
      for (uint8_t k = 0; k < n; k++) {
        double dx = hiPtos[k].sx / hiPtos[k].n - mx;
        double dy = hiPtos[k].sy / hiPtos[k].n - my;
        sxx += dx * dx;
        syy += dy * dy;
        sxy += dx * dy;
      }
      if (sxx > 1e-12 && syy > 1e-12) {
        hiR2 = (float)((sxy * sxy) / (sxx * syy));
        hiPend = (float)(sxy / sxx);
        hiOffset = (float)(my - hiPend * mx);
        hiR2Ok = true;
      }
    }
    float spanMin = HI_SPAN_MIN_PCT / 100.0f * hiRangoComparable();
    if (hiErrMax > hiTolerancia())          hiVeredicto = HV_RECHAZADO_ERR;
    else if (n < HI_PTOS_MIN)               hiVeredicto = HV_FALTAN_PTOS;
    else if (hiSpan < spanMin)              hiVeredicto = HV_FALTA_RANGO;
    else if (!hiR2Ok || hiR2 < HI_R2_MIN)   hiVeredicto = HV_RECHAZADO_R2;
    else                                    hiVeredicto = HV_APROBADO;
  }
  if (hiVeredicto != hiVeredictoLog) {
    hiVeredictoLog = hiVeredicto;
    static const char* const TXT[] = {"esperando", "faltan puntos", "falta rango",
                                      "RECHAZADO (error)", "RECHAZADO (R2)", "APROBADO", ""};
    Serial.printf("[HIDRO] %s;rango=%u;ptos=%u;R2=%.6f;pend=%.5f;offset=%.3f;emax=%.3f;span=%.2f\n",
                  TXT[hiVeredicto], (unsigned)hiRango, (unsigned)n, (double)(hiR2Ok ? hiR2 : NAN),
                  (double)hiPend, (double)hiOffset, (double)hiErrMax, (double)hiSpan);
  }
}

void hiMuestrear() {
  hiVhid = leerA1(0);
  hiVref = leerA1(1);
  hiIhid = mAdesdeV(hiVhid, HI_V_4MA_HID, HI_V_20MA_HID);
  hiIref = mAdesdeV(hiVref, HI_V_4MA_REF, HI_V_20MA_REF);
  hiYm = metrosDesdeMA(hiIhid, hiRango);            // hidro: 20 mA = rango elegido
  hiXm = metrosDesdeMA(hiIref, hiFsRef_m());        // presostato: 20 mA = 10 bar
  hiSobre = hiXm > hiRango * 1.02f;                 // presion sobre el rango del hidro
  // Lazo fuera de 4-20 mA: abierto (0 V) o sensor en falla
  hiFuera    = hiIhid > 20.5f || hiIhid < 3.5f;
  hiRefFuera = hiIref > 20.5f || hiIref < 3.5f;
  if (hiEstado != HI_MIDIENDO) return;
  hiEstable = false;
  if (isnan(hiXm) || isnan(hiYm)) {
    hiVn = 0;
    return;
  }
  hiVx[hiVi] = hiXm;
  hiVy[hiVi] = hiYm;
  hiVi = (uint8_t)((hiVi + 1) % HI_VENTANA);
  if (hiVn < HI_VENTANA) hiVn++;
  if (hiVn == HI_VENTANA) {
    float x0 = hiVx[0], x1 = hiVx[0], y0 = hiVy[0], y1 = hiVy[0];
    for (uint8_t k = 1; k < HI_VENTANA; k++) {
      if (hiVx[k] < x0) x0 = hiVx[k];
      if (hiVx[k] > x1) x1 = hiVx[k];
      if (hiVy[k] < y0) y0 = hiVy[k];
      if (hiVy[k] > y1) y1 = hiVy[k];
    }
    hiEstable = (x1 - x0) <= HI_ESTAB_PCT_FS / 100.0f * hiFsRef_m() &&
                (y1 - y0) <= HI_ESTAB_PCT_FS / 100.0f * hiRango;
  }
  if (hiEstable && !hiSobre && !hiFuera && !hiRefFuera) hiAgregar(hiXm, hiYm);
  hiEvaluar();
}

void hiTick() {
  uint32_t ahora = millis();
  if (ahora - hiTMuestra < HI_T_MUESTRA_MS) return;
  hiTMuestra = ahora;
  hiMuestrear();
}

uint8_t hiPaginas() { return (uint8_t)(1 + (hiNPtos + 2) / 3); }

void hiEvento(Evento ev) {
  if (hiEstado == HI_CONFIG) {
    if (ev == EV_UP && hiRango + HI_RANGO_PASO <= HI_RANGO_MAX) hiRango += HI_RANGO_PASO;
    else if (ev == EV_DOWN && hiRango >= HI_RANGO_MIN + HI_RANGO_PASO) hiRango -= HI_RANGO_PASO;
    else if (ev == EV_OK) hiIniciar();
    return;
  }
  if (ev == EV_OK) {
    Serial.println(F("[HIDRO] reinicio"));
    hiReiniciar();
  } else if (ev == EV_DOWN) {
    pagina = (uint8_t)((pagina + 1) % hiPaginas());
  } else if (ev == EV_UP) {
    pagina = (uint8_t)((pagina + hiPaginas() - 1) % hiPaginas());
  }
}

// Fila 4 del hidro: veredicto o aviso.
void hiDibujarEstado() {
  char n[8];
  bool parpadeo = (millis() / 700) % 2;
  if (parpadeo && hiSobre) {
    fbPrintf(0, 3, "SOBREPRESION >%3um!", (unsigned)hiRango);
    return;
  }
  if (parpadeo && hiFuera) {
    fbTexto(0, 3, "Hidro fuera 4-20mA");
    return;
  }
  if (parpadeo && hiRefFuera) {
    fbTexto(0, 3, "Ref fuera 4-20mA");
    return;
  }
  switch (hiVeredicto) {
    case HV_ESPERA:
      fbTexto(0, 3, "Esperando estable..");
      break;
    case HV_FALTAN_PTOS: {
      unsigned f = (unsigned)(HI_PTOS_MIN - hiNPtos);
      fbPrintf(0, 3, f == 1 ? "Falta %u punto" : "Faltan %u puntos", f);
      break;
    }
    case HV_FALTA_RANGO:
      fbPrintf(0, 3, "Falta rango %3.0f/%3.0f", (double)hiSpan,
               (double)(HI_SPAN_MIN_PCT / 100.0f * hiRangoComparable()));
      break;
    case HV_RECHAZADO_ERR:
      fmtNum(n, hiErrMax, 5, 2, false);
      fbPrintf(0, 3, "RECHAZADO e%sm", n);
      fbCar(19, 3, C_MAL);
      return;
    case HV_RECHAZADO_R2:
      fbTexto(0, 3, "RECHAZADO R2 bajo");
      fbCar(19, 3, C_MAL);
      return;
    case HV_APROBADO:
      fmtNum(n, hiErrMax, 5, 2, false);
      fbPrintf(0, 3, "APROBADO e%sm", n);
      fbCar(19, 3, C_OK);
      return;
    default:
      break;
  }
  if (hiEstable) fbCar(19, 3, '*');   // capturando un punto
}

void hiDibujar() {
  char a[8], b[8];
  if (hiEstado == HI_CONFIG) {
    // Fila 1: tension cruda de cada canal, para revisar el cero (0,66 V con 4 mA)
    fmtNum(a, hiVref, 5, 3, false);
    fmtNum(b, hiVhid, 5, 3, false);
    fbPrintf(0, 0, "Vref%s Vhid%s", a, b);
    fbPrintf(0, 1, "Rango:  <%4u mH2O >", (unsigned)hiRango);
    fmtNum(a, hiXm, 6, 2, false);
    fmtNum(b, hiYm, 6, 2, false);
    fbPrintf(0, 2, "Ref%s Hid%sm", a, b);
    bool parpadeo = (millis() / 700) % 2;
    if (parpadeo && hiSobre)      fbPrintf(0, 3, "SOBREPRESION >%3um!", (unsigned)hiRango);
    else if (parpadeo && hiFuera) fbTexto(0, 3, "Hidro fuera 4-20mA");
    else if (parpadeo && hiRefFuera) fbTexto(0, 3, "Ref fuera 4-20mA");
    else                          fbTexto(0, 3, "UP/DN rango OK:medir");
    return;
  }
  if (pagina == 0 || pagina >= hiPaginas()) {
    pagina = 0;
    if (hiR2Ok) snprintf(a, sizeof(a), "%7.5f", (double)hiR2);
    else        snprintf(a, sizeof(a), "  -----");
    fbPrintf(0, 0, "R2=%s Pt%2u %3um", a, (unsigned)hiNPtos, (unsigned)hiRango);
    fmtNum(a, hiIhid, 5, 2, false);
    fmtNum(b, hiYm, 7, 2, false);
    fbPrintf(0, 1, "Hid %smA%sm", a, b);
    fmtNum(a, hiXm, 6, 2, false);
    fmtNum(b, hiYm - hiXm, 6, 2, true);
    fbPrintf(0, 2, "Ref %sm  e%s", a, b);
    hiDibujarEstado();
    return;
  }
  // Paginas de puntos: 3 por pagina
  fbTexto(0, 0, " # Ref m Hid m Err m");
  float tol = hiTolerancia();
  for (uint8_t f = 0; f < 3; f++) {
    uint8_t k = (uint8_t)((pagina - 1) * 3 + f);
    if (k >= hiNPtos) break;
    float x = (float)(hiPtos[k].sx / hiPtos[k].n);
    float y = (float)(hiPtos[k].sy / hiPtos[k].n);
    char e[8];
    fmtNum(a, x, 5, 2, false);
    fmtNum(b, y, 5, 2, false);
    fmtNum(e, y - x, 5, 2, true);
    fbPrintf(0, (uint8_t)(f + 1), "%2u %s %s %s", (unsigned)(k + 1), a, b, e);
    fbCar(14, (uint8_t)(f + 1), fabsf(y - x) > tol ? C_MAL : ' ');
  }
}

// =====================================================================
//  21. VISTA GENERICA (placas sin test propio, sin placa, DET en corto)
// =====================================================================
void genTick() {
  uint32_t ahora = millis();
  if (ahora - tGen < 300) return;
  tGen = ahora;
  if (pagina == 1) {
    for (uint8_t i = 0; i < 4; i++) {
      genA0[i] = leerA0(i);
      genA1[i] = leerA1(i);
    }
  } else if (pagina == 2) {
    genI1 = ina1Corriente_mA();
    genV1 = ina1Bus_V();
    genI2 = ina2Corriente_uA();
    genV2 = ina2Bus_V();
  }
}

void genEvento(Evento ev) {
  if (ev == EV_DOWN)    pagina = (uint8_t)((pagina + 1) % 3);
  else if (ev == EV_UP) pagina = (uint8_t)((pagina + 2) % 3);
  else return;
  tGen = millis() - 1000;   // refresca la pagina nueva de inmediato
}

void genDibujar() {
  char a[10], b[10];
  Perfil p = perfilActual();
  if (pagina == 1) {
    for (uint8_t f = 0; f < 4; f++) {
      for (uint8_t j = 0; j < 2; j++) {
        uint8_t i = (uint8_t)((f % 2) * 2 + j);
        float v = (f < 2) ? genA0[i] : genA1[i];
        fmtNum(a, v, 5, 3, false);
        fbPrintf((uint8_t)(j * 10), f, "A%u_%u:%s", (unsigned)(f < 2 ? 0 : 1), (unsigned)i, a);
      }
    }
    return;
  }
  if (pagina == 2) {
    fmtNum(a, genV1, 6, 2, false);
    fmtNum(b, genI1, 7, 2, false);
    fbPrintf(0, 0, "I1%sV%smA", a, b);
    fmtNum(a, genV2, 6, 2, false);
    fmtNum(b, genI2, 7, 1, false);
    fbPrintf(0, 1, "I2%sV%suA", a, b);
    fmtR(a, detResistencia(detCuentas));
    fbPrintf(0, 2, "DET %4.2fV R %s", (double)detVoltios(detCuentas), a);
    fbPrintf(0, 3, "A49%c A48%c I40%c I41%c", marca(true, hwAdsA0), marca(true, hwAdsA1),
             marca(true, hwIna1), marca(true, hwIna2));
    return;
  }
  // Pagina 0
  if (placaActual < 0) {
    fbTexto(0, 0, "LEM QA Bot");
    fbTexto(0, 1, "Detectando placa...");
    fbTexto(0, 3, FW_FIRMA);
    return;
  }
  if (p == PERF_SIN_PLACA) {
    fbTexto(0, 0, "LEM QA Bot");
    fbTexto(0, 1, "Conecte placa hija");
    fbPrintf(0, 2, "DET %4.2fV  sin R_ID", (double)detVoltios(detCuentas));
    fbTexto(0, 3, FW_FIRMA);
    return;
  }
  fbTexto(0, 0, PLACAS[placaActual].nombre);
  fmtR(a, detResistencia(detCuentas));
  fbPrintf(0, 1, "R_ID %-6sDET %4.2fV", a, (double)detVoltios(detCuentas));
  if (p == PERF_CORTO) fbTexto(0, 2, "DET unido a GND");
  else                 fbTexto(0, 2, "Test no definido aun");
  fbTexto(0, 3, "UP/DN: ver medidas");
}

// =====================================================================
//  22. CAMBIO DE PLACA Y DESPACHO
// =====================================================================
void hiAlEntrar() {
  hiReiniciar();
  hiTMuestra = 0;
}

void cambiarPlaca(int8_t idx) {
  relesApagar();
  placaActual = idx;
  placaRepite = 0;
  pagina = 0;
  Perfil p = PLACAS[idx].perfil;
  if (hwIna1) ina219Configurar(p == PERF_MININODO ? INA219_PGA_40MV : INA219_PGA_320MV);
  mnReiniciar();
  hiAlEntrar();
  tGen = 0;
  Serial.printf("[DET] placa: %s  (A0 = %.0f cuentas, R_ID ~ %.0f Ohm)\n", PLACAS[idx].nombre,
                (double)detCuentas, (double)detResistencia(detCuentas));
}

void detectarPlaca() {
  uint32_t suma = 0;
  for (uint8_t k = 0; k < DET_MUESTRAS; k++) suma += (uint32_t)analogRead(A0);
  detCuentas = (float)suma / DET_MUESTRAS;
  int8_t idx = detDecodificar(detCuentas);
  if (idx == placaActual) {
    placaCandidata = idx;
    placaRepite = 0;
    return;
  }
  if (idx != placaCandidata) {
    placaCandidata = idx;
    placaRepite = 1;
    return;
  }
  if (++placaRepite >= DET_CONFIRMAR) cambiarPlaca(idx);
}

void despachar(Evento ev) {
  if (ev == EV_NADA || placaActual < 0) return;
  switch (perfilActual()) {
    case PERF_MININODO: mnEvento(ev); break;
    case PERF_HIDRO:    hiEvento(ev); break;
    default:            genEvento(ev); break;
  }
}

void tickPerfil() {
  if (placaActual < 0) return;
  switch (perfilActual()) {
    case PERF_MININODO: mnTick(); break;
    case PERF_HIDRO:    hiTick(); break;
    default:            genTick(); break;
  }
}

void dibujarPerfil() {
  if (placaActual < 0) { genDibujar(); return; }
  switch (perfilActual()) {
    case PERF_MININODO: mnDibujar(); break;
    case PERF_HIDRO:    hiDibujar(); break;
    default:            genDibujar(); break;
  }
}

// =====================================================================
//  23. ARRANQUE
// =====================================================================
void arranqueChequeo(const char* nombre, bool ok, uint8_t* barra) {
  for (uint8_t c = 0; c < 20; c++) fb[1][c] = ' ';
  fbPrintf(0, 1, "%s %s", nombre, ok ? "OK" : "FALTA");
  *barra = (uint8_t)((*barra + 4 > 20) ? 20 : *barra + 4);
  for (uint8_t c = 0; c < *barra; c++) fb[2][c] = C_BLOQUE;
  lcdVolcar();
  Serial.printf("[ARRANQUE] %s %s\n", nombre, ok ? "OK" : "FALTA");
  if (!ok) {
    fbTexto(0, 3, "OK para continuar   ");
    lcdVolcar();
    esperarOk();
    fbTexto(0, 3, FW_FIRMA);
    lcdVolcar();
  }
  delay(200);
}

void setup() {
  // Reles apagados antes de habilitar las salidas (GPIO0/GPIO2 en HIGH).
  digitalWrite(PIN_RELE_VIN, RELE_OFF);
  digitalWrite(PIN_RELE_BAT, RELE_OFF);
  pinMode(PIN_RELE_VIN, OUTPUT);
  pinMode(PIN_RELE_BAT, OUTPUT);
  relesApagar();
  pinMode(PIN_BTN_UP, INPUT);
  pinMode(PIN_BTN_OK, INPUT);
  pinMode(PIN_BTN_DOWN, INPUT);

  Serial.begin(115200);
  WiFi.mode(WIFI_OFF);        // sin WiFi: menos ruido en el ADC y menos consumo
  WiFi.forceSleepBegin();
  delay(1);

  Wire.begin(I2C_PIN_SDA, I2C_PIN_SCL);
  Wire.setClock(100000);

  lcd.init();
  lcd.backlight();
  lcd.createChar(1, CAR_OK);
  lcd.createChar(2, CAR_MAL);
  lcdRedibujar();
  fbLimpiar();
  fbTexto(0, 0, "LEM QA Bot");
  fbTexto(0, 1, "Iniciando...");
  fbTexto(0, 3, FW_FIRMA);
  lcdVolcar();
  Serial.printf("\n\nLEM QA Bot v%s\n", FW_VERSION);
  delay(400);

  uint8_t barra = 0;
  arranqueChequeo("LCD 0x27", i2cPresente(I2C_LCD), &barra);
  hwAdsA0 = adsA0.begin(I2C_ADS_A0);
  if (hwAdsA0) adsA0.setGain(GAIN_ONE);
  arranqueChequeo("ADS1115 0x49", hwAdsA0, &barra);
  hwAdsA1 = adsA1.begin(I2C_ADS_A1);
  if (hwAdsA1) adsA1.setGain(GAIN_ONE);
  arranqueChequeo("ADS1115 0x48", hwAdsA1, &barra);
  hwIna1 = ina219Configurar(INA219_PGA_320MV);
  arranqueChequeo("INA219 0x40", hwIna1, &barra);
  hwIna2 = ina228Iniciar();
  arranqueChequeo("INA228 0x41", hwIna2, &barra);
  Serial.printf("[ARRANQUE] INA228: shunt %.4f Ohm, rango %s\n", (double)INA2_SHUNT_OHM,
                INA2_RANGO_FINO ? "+-40,96 mV" : "+-163,84 mV");

  detPrepararUmbrales();
  detImprimirTabla();
  mnReiniciar();
  hiReiniciar();

  fbLimpiar();
  lcdRedibujar();
  botonSincronizar(&btnUp);
  botonSincronizar(&btnOk);
  botonSincronizar(&btnDown);
}

// =====================================================================
//  24. LOOP
// =====================================================================
void loop() {
  if (millis() - tDet >= DET_PERIODO_MS) {
    tDet = millis();
    detectarPlaca();
  }
  // Sin repeticion en el mininodo: mantener UP no debe abrir ni arrancar la carga.
  bool repite = (perfilActual() != PERF_MININODO);
  if (botonEvento(&btnOk, false))    despachar(EV_OK);
  if (botonEvento(&btnUp, repite))   despachar(EV_UP);
  if (botonEvento(&btnDown, repite)) despachar(EV_DOWN);
  tickPerfil();
  if (millis() - tDibujo >= LCD_PERIODO_MS) {
    tDibujo = millis();
    fbLimpiar();
    dibujarPerfil();
    lcdVolcar();
  }
  delay(1);   // cede tiempo al sistema (watchdog)
}
