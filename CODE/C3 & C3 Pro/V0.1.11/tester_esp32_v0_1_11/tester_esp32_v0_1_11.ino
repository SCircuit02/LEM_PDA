/*
 * QC LemBot - ESP32-C3 SuperMini (normal o "Pro")
 * Version: 0.1.11
 * MCU objetivo: ESP32-C3 SuperMini, con el pinout de la placa del tester:
 *   GP0=Encoder A  GP1=Encoder B  GP2=BACK  GP3=CONFIRM  GP5=boton encoder
 *   GP6=SDI-12 RX / Pulse1   GP7=SDI-12 TX / Pulse2
 *   GP8=SDA  GP9=SCL (OLED, INA228, ADS1115, BME280, SHT30)
 *   GP20=UART monitor RX   (GP4, GP10 y GP21 libres)
 *   Bateria: ADS1115 A3 (divisor 2:1)
 * Arduino IDE: placa "ESP32C3 Dev Module", USB CDC On Boot: Enabled,
 * Flash Mode: DIO, Partition Scheme: "Default 4MB with spiffs" (dos
 * particiones de 1,25 MB para la actualizacion por WiFi). Core
 * arduino-esp32 3.x. La carpeta bin/ de esta version trae el firmware
 * compilado para cargarlo con esptool o por WiFi.
 *
 * Nuevo en 0.1.11 (guia: DOCS/Guia_OTA_QC_LemBot_C3.md):
 *   - Actualizacion por WiFi (OTA) desde la pagina web: pestana Equipo >
 *     "Actualizar firmware". Se elige el .bin de la app (el *_app_0x10000.bin
 *     de la carpeta bin/ o el .ino.bin de "Exportar binario compilado"), se
 *     escribe la clave (OTA_CLAVE, por defecto la misma de la red) y el equipo
 *     lo graba en la otra particion, lo verifica y se reinicia con el nuevo.
 *     La configuracion (EEPROM) se conserva. Desde una PC tambien sirve curl.
 *   - El firmware actual no se toca hasta que el nuevo llego completo y paso
 *     la verificacion. Se rechazan los archivos que no son la app del tester
 *     C3 (otro chip, el _completo, el bootloader, uno cortado o danado) y los
 *     firmwares sin OTA (como la 0.1.10): con ellos la proxima actualizacion
 *     tendria que ser por USB. Tampoco se actualiza con una prueba, la
 *     descarga o una tarea SDI-12 en curso.
 *   - Si el firmware nuevo se reinicia o se cuelga en sus primeros 10 s, el
 *     equipo vuelve solo al anterior (rollback). Pasados los 10 s queda.
 *   - Despues de una actualizacion la red WiFi arranca encendida (aunque
 *     Config > WiFi inicio este en OFF) para que la pagina vea la version.
 *   - La pantalla y el USB serie muestran el avance de la actualizacion.
 * Nuevo en 0.1.10:
 *   - Al arrancar, el USB serie imprime la version del firmware, lo que se
 *     detecto y el menu principal, sin escribir nada. Si el monitor serie se
 *     abre despues, el equipo lo detecta y vuelve a imprimir el encabezado y
 *     la pantalla actual. Enter siempre repite la pantalla.
 *   - Todas las lineas terminan en CR+LF (antes solo LF: en PuTTY, Tera Term
 *     y otras terminales el texto salia en escalera).
 *   - Terminales que mandan cada tecla (PuTTY, Tera Term, arduino-cli
 *     monitor, terminales web): el equipo muestra lo que se escribe, borra con
 *     Backspace y espera el Enter. Las flechas y otras teclas especiales se
 *     ignoran. Si mientras se escribe llega una linea de datos (o una
 *     pantalla nueva, o el UART Monitor), sale en su propia linea y lo
 *     escrito se vuelve a mostrar debajo.
 *   - Se quito el SHT10 (pantallas, serie, web y Weather-QC). Weather-QC
 *     compara el SHT30 con el BME280 y ya no usa GP6/GP7: no espera al bus
 *     SDI-12. GP10 queda libre.
 *   - UART Monitor: un LF solo o un CR solo se reenvian como CR+LF, y con
 *     CR+LF ya no queda una linea vacia entre lineas en la pantalla y en la web.
 *   - Compilar con "USB CDC On Boot: Disabled" da un error que lo explica:
 *     sin CDC el menu saldria por la UART0 y el USB quedaria mudo.
 * Nuevo en 0.1.9:
 *   - Menu completo por el USB serie (115200 baud), con o sin pantalla y sin
 *     WiFi: el mismo menu del equipo, con numeros. Enter repite la pantalla,
 *     0 vuelve y "menu" va al menu principal desde cualquier pantalla.
 *     Cada pantalla se imprime al entrar (por los botones, la web o un
 *     comando): la pantalla y el monitor serie muestran siempre lo mismo.
 *     Corriente, Datos RAW, Temp & Hum, los tests, Soil-QC y la descarga
 *     imprimen sus datos ("Clave: valor;..."). Config se edita escribiendo
 *     el valor nuevo (coma o punto decimal).
 *   - Las lineas con 2 o mas ',' o ';' siguen siendo datos de la sonda DFM.
 * Nuevo en 0.1.8:
 *   - Config > "WiFi inicio" (se guarda en la EEPROM): ON = la red se enciende
 *     al arrancar; OFF (por defecto) = arranca apagada. Sin pantalla se
 *     enciende siempre. Tambien se cambia desde la web (pestana Equipo).
 *   - Salida por el USB serie (115200) en Corriente, Datos RAW, Temp & Hum y
 *     UART Monitor. En SDI-12, el mismo menu de la pantalla por numeros: se
 *     elige el sensor con su numero y se mide, se cambia el ID, etc.
 *   - Pinout: primera pagina con el dibujo del conector de la placa.
 *   - Arreglo: en "Datos RAW > INA228" la potencia salia 1000 veces mas chica
 *     (se mostraban W con la etiqueta mW).
 *   - Arreglo: sin BME280, "Temp & Hum" decia "no detect." aunque los SHT
 *     estuvieran conectados; ahora los muestra sin la diferencia y avisa
 *     "Sin ref. BME280". "Datos RAW > Sensores" ya no muestra "P:nanhPa".
 *     Esas pantallas ya no leen los sensores ausentes (como la web).
 * Nuevo en 0.1.7 (la web de la 0.2.2 / 0.1.6, ahora junto con la pantalla):
 *   - La red WiFi arranca APAGADA. Se enciende sola si no se detecta la
 *     pantalla (todo se maneja desde el telefono) o desde el menu
 *     "12: WiFi", que muestra la red, la clave y la IP para el navegador:
 *       Red:   LemPDA-XXXX   (XXXX = ultimos 4 digitos hex de la MAC)
 *       Clave: AP_PASS       (abajo; editable, 8 a 63 caracteres)
 *       IP:    192.168.4.1   (el telefono abre la pagina solo al conectarse)
 *   - C3 "Pro": su LED RGB WS2812 esta en GP8, que en esta placa es SDA, y
 *     recibe el trafico I2C como si fueran colores. Ver RGB_LED_MODO.
 *   - La corriente, los tests, el UART y el Soil corren en segundo plano
 *     aunque la pantalla muestre otro menu; se corre una prueba a la vez.
 *   - GP6/GP7 los comparten SDI-12 y Sense-QC: la pantalla y la web nunca
 *     los usan a la vez.
 *   - Sin INA228 el resto del equipo funciona (SDI-12, sensores, web) y avisa.
 *   - La pantalla solo se reescribe si algo cambio (menos I2C, mas CPU para
 *     el WiFi).
 *   - Arreglo: en "Datos RAW > ADS1115" la bateria ya no se encima con el pie.
 * La pagina web va en index_html.h, en la misma carpeta que este .ino.
 *
 * Historial:
 *   0.1.2 - SDI-12 con front-end de hardware (2 pines, bit-bang):
 *           TX=GPIO7 -> SN74LVC1G3157 -> SN74LVC1G240 (inversor) -> bus
 *           RX=GPIO6 <- SN74AHC1G14 (inversor Schmitt) <- bus
 *           Las dos inversiones cancelan la del bus => UART normal 1200 7E1.
 *   0.1.3 - Vista de datos SDI-12 con scroll que muestra TODOS los valores
 *           (lee aD0!..aD9!); formato "- valor" por linea.
 *   0.1.4 - Medicion aC! por defecto; el click del encoder en la pantalla de
 *           datos re-pide con aM! (sensores que dan mas valores con aM!).
 *   0.1.5 - Pagina 1 de corriente en orden: actual, mediana, maxima, minima.
 *           SDI-12: la vista del sensor muestra fabricante, modelo, version,
 *           serie y version SDI-12 (aI!) junto a los valores medidos.
 *           Arreglos: Sense-QC ya no arrastra los pulsos de la placa anterior
 *           (PASS falso en P1/P2); cambiar "Samples" ya no deja leer fuera de
 *           los arreglos; la tabla muestra 4 filas (la 5a chocaba con el pie).
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <Adafruit_INA228.h>
#include <Adafruit_ADS1X15.h>
#include <EEPROM.h>
#include <Adafruit_BME280.h>
#include <Adafruit_SHT31.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <esp_mac.h>
#include <Update.h>          // actualizacion por WiFi (OTA)
#include <esp_ota_ops.h>     // particiones app0/app1 y confirmacion del firmware nuevo
#include <esp_system.h>      // esp_reset_reason()
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"   // avisos del propio archivo del IDF
#include "hal/usb_serial_jtag_ll.h"   // ver si la PC esta leyendo el USB serie
#pragma GCC diagnostic pop
#endif

// El menu serie sale por el USB del C3. Sin CDC, Serial seria la UART0 (GP20
// y GP21, el UART Monitor usa GP20) y el USB quedaria mudo.
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Herramientas > USB CDC On Boot: elija Enabled (el menu serie sale por el USB del C3)"
#endif

#define FW_VERSION "0.1.11"

// ============================================
// PIN DEFINITIONS
// ============================================
#define ENCODER_TRA 0
#define ENCODER_TRB 1
#define BTN_BACK    2
#define BTN_CONFIRM 3
#define BTN_ENCODER 5
#define SDA_PIN     8
#define SCL_PIN     9
#define PULSE1_PIN  6
#define PULSE2_PIN  7
#define UART_RX_PIN 20

// ============================================
// SDI-12 FRONT-END DE HARDWARE (2 pines)
// ============================================
// TX = GPIO7 -> SN74LVC1G3157 -> SN74LVC1G240 (inversor) -> bus SDI-12
// RX = GPIO6 <- SN74AHC1G14 (inversor Schmitt) <- bus SDI-12
// El bus SDI-12 es logica invertida (marca/idle ~0V, espacio ~5V). Con una
// inversion en TX y una en RX, ambas cancelan la del bus => el MCU ve un UART
// estandar NO invertido: reposo/marca = ALTO, start/espacio = BAJO.
#define SDI12_TX_PIN    7   // hacia el bus (compartido con PULSE2)
#define SDI12_RX_PIN    6   // desde el bus (compartido con PULSE1)

// Niveles GPIO (cambiar a la inversa solo si el banco lo exige)
#define SDI12_TX_MARK   HIGH   // reposo / bit 1 / stop
#define SDI12_TX_SPACE  LOW    // start / bit 0 / break
#define SDI12_RX_MARK   HIGH   // leer ALTO en RX = marca (1)

// Temporizacion: 1200 baud => 833.33 us por bit
#define SDI12_BIT_US    833
#define SDI12_HALF_US   417

// ============================================
// WIFI Y LED RGB (editables)
// ============================================
#define AP_PASS        "12345678"          // clave de la red: 8 a 63 caracteres ("" = red abierta)
#define WIFI_TX_POWER  WIFI_POWER_8_5dBm   // muchos C3 SuperMini fallan a potencia maxima

// LED RGB WS2812 de los C3 "Pro": esta en GP8, que en esta placa es SDA, asi
// que recibe el trafico I2C como colores y se enciende solo.
//   0 = no tocarlo (queda como lo deje el I2C; usar 0 con un C3 normal)
//   1 = mantenerlo apagado
//   2 = LED de estado: rojo = INA228 no responde, rojo fuerte = sobrecorriente,
//       rojo parpadeando = grabando, azul = test / descarga / SDI-12 en curso,
//       verde = listo, celeste = listo con la red WiFi encendida,
//       violeta = actualizando el firmware por WiFi
// En 1 y 2 el LED puede mostrar basura unos ms cada vez que cambia la
// pantalla. Para que no se encienda nunca hay que quitar el LED o cortar su
// pista a GP8.
#define RGB_LED_PIN    8
#define RGB_LED_MODO   2

static_assert(sizeof(AP_PASS) == 1 || (sizeof(AP_PASS) >= 9 && sizeof(AP_PASS) <= 64),
              "AP_PASS: WPA2 exige de 8 a 63 caracteres (o \"\" para una red abierta)");

// ============================================
// ACTUALIZACION POR WIFI (OTA)
// ============================================
#define OTA_CLAVE        AP_PASS     // clave que pide la web para actualizar ("" = no pide clave)
#define OTA_CONFIRMA_MS  10000UL     // el firmware nuevo queda si funciona 10 s sin reiniciarse

// Marca de los firmwares del tester C3 que se pueden actualizar por WiFi: el
// equipo solo acepta un archivo que la tenga (asi el firmware nuevo tambien
// trae la OTA). No cambiar el formato "QCLB-OTA1|C3|<version>|": las
// versiones siguientes deben conservarla.
const char OTA_ID[] = "QCLB-OTA1|C3|" FW_VERSION "|";
const size_t OTA_ID_PFX = 13;        // largo de "QCLB-OTA1|C3|" (lo que se compara)
static_assert(sizeof("QCLB-OTA1|C3|") - 1 == OTA_ID_PFX, "OTA_ID_PFX: largo del prefijo de la marca");

// ============================================
// EEPROM CONFIGURATION
// ============================================
#define EEPROM_SIZE         128
#define EEPROM_MAGIC        0
#define ADDR_START_THRESH   4
#define ADDR_END_THRESH     8
#define ADDR_SAMPLE_PERIOD  12
#define ADDR_MAX_REC_TIME   16
#define ADDR_OC_THRESHOLD   20
#define ADDR_MAX_SAMPLES    24
#define ADDR_BAT_CAPACITY   28
#define ADDR_SA_VOLT_REF    32
#define ADDR_SA_VOLT_TOL    36
#define ADDR_SA_CURR_MIN    40
#define ADDR_SA_CURR_MAX    44
#define ADDR_DISCH_CURR_LIM 48
#define ADDR_WIFI_BOOT      52   // 1 = red WiFi encendida al arrancar

// ============================================
// CONFIGURACION DE MEDICION (defaults)
// ============================================
float  CURRENT_START_THRESHOLD  = 0.8f;
float  CURRENT_END_THRESHOLD    = 9.0f;
unsigned long SAMPLE_PERIOD     = 1000;
unsigned long MAX_RECORD_TIME   = 120000;
float  OC_THRESHOLD             = 10.0f;
int    MAX_SAMPLES_CONFIG       = 120;
float  BAT_CAPACITY_MAH         = 3500.0f;
float  SA_VOLT_REF              = 1.12f;
float  SA_VOLT_TOL              = 0.05f;   // 5%
float  SA_CURR_MIN              = 0.5f;
float  SA_CURR_MAX              = 50.0f;
float  DISCH_CURR_LIMIT         = 200.0f;
bool   WIFI_BOOT_ON             = false;   // red WiFi al arrancar (Config "WiFi inicio")

const float  DEF_START_THRESH  = 0.8f;
const float  DEF_END_THRESH    = 9.0f;
const unsigned long DEF_SAMPLE  = 1000;
const unsigned long DEF_MAX_TIME= 120000;
const float  DEF_OC_THRESH     = 10.0f;
const int    DEF_MAX_SAMPLES    = 120;
const float  DEF_BAT_CAPACITY  = 3500.0f;
const float  DEF_SA_VOLT_REF   = 1.12f;
const float  DEF_SA_VOLT_TOL   = 0.05f;
const float  DEF_SA_CURR_MIN   = 0.5f;
const float  DEF_SA_CURR_MAX   = 50.0f;
const float  DEF_DISCH_CURR    = 200.0f;
const bool   DEF_WIFI_BOOT     = false;

// ============================================
// HARDWARE OBJECTS
// ============================================
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);
//U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE); // pantalla grande

Adafruit_INA228 ina228;
Adafruit_ADS1115 ads;
Adafruit_BME280 bme;
Adafruit_SHT31  sht30;

// ============================================
// MENU STATES
// ============================================
enum MenuState {
  MENU_MAIN,
  MENU_CURRENT_VIEW,
  MENU_GRAPH_VIEW,
  MENU_TABLE_VIEW,
  MENU_TESTER_SA,
  MENU_TESTER_WEATHER,
  MENU_TESTER_SOIL,
  MENU_RAW_DATA,
  MENU_TEMP_HUM,
  MENU_UART,
  MENU_SDI12,
  MENU_BATTERY_DISCHARGE,
  MENU_CONFIG,
  MENU_PINOUT,
  MENU_WIFI
};

MenuState currentState   = MENU_MAIN;
int menuSelection        = 0;
const int menuItems      = 12;
const int MENU_VISIBLE   = 4;
int menuTopIndex         = 0;

// ============================================
// ENCODER / BUTTON
// ============================================
volatile int encoderCounter = 0;
volatile byte lastEncoded   = 0;
int lastEncoderCounter      = 0;

bool lastBtnEncoderState = HIGH;
bool lastBtnBackState    = HIGH;
bool lastBtnConfirmState = HIGH;
unsigned long lastDebounceTime     = 0;
const unsigned long DEBOUNCE_DELAY = 50;

// ============================================
// BATTERY
// ============================================
float batteryVoltage   = 0.0f;
int   batteryPercent   = 0;
bool  batteryBlink     = false;
unsigned long lastBatteryBlink = 0;

// ============================================
// CURRENT MONITORING
// ============================================
float currentVoltage    = 0.0f;
float currentCurrent    = 0.0f;
float currentMAh        = 0.0f;
float max_current_mA    = 0.0f;
float min_current_mA    = 0.0f;   // corriente minima > 0 observada (capta uA)

// Vista de corriente: 2 paginas
int   currentViewPage   = 0;      // 0 = pag1 (mA/med/min/max), 1 = pag2 (V/mAh/prom/uso)

// Estimacion de uso (independiente del registro del grafico)
float estMAh            = 0.0f;   // carga integrada por software desde que se entro
unsigned long estStartTime = 0;   // inicio de la medicion de la vista
unsigned long estLastTime  = 0;   // ultimo timestamp para integrar

int   MAX_SAMPLES       = 120;
float*         recordedCurrents = nullptr;
unsigned long* recordedTimes    = nullptr;
float*         recordedMAh      = nullptr;

int           sampleCount       = 0;
bool          isRecording       = false;
bool          recordingComplete = false;
unsigned long recordStartTime   = 0;
unsigned long lastSampleTime    = 0;
int           tableScrollOffset = 0;

bool          endingRecording   = false;
unsigned long endRecordingTime  = 0;
const unsigned long END_DELAY   = 3000;

float ina_avgCurrent = 0.0f;

// ============================================
// SENSE-QC TESTER
// ============================================
enum TesterStateSA {
  SA_IDLE,
  SA_TESTING,
  SA_RESULT
};
TesterStateSA testerStateSA = SA_IDLE;
bool  sa_currentOk  = false;
bool  sa_pulse1Ok   = false;
bool  sa_pulse2Ok   = false;
bool  sa_a0Ok       = false;
bool  sa_a1Ok       = false;
bool  sa_passed     = false;
float sa_current    = 0.0f;
float sa_a0v        = 0.0f;
float sa_a1v        = 0.0f;
String sa_failReason = "";
unsigned long sa_testStart = 0;
bool  sa_pulseReset = false;     // reiniciar los pulsos vistos al empezar cada test
const unsigned long SA_TEST_DURATION = 5000; // 5s de observacion pulsos

// ============================================
// WEATHER-QC TESTER
// ============================================
enum TesterStateWX {
  WX_IDLE,
  WX_TESTING,
  WX_RESULT
};
TesterStateWX testerStateWX = WX_IDLE;
bool  wx_currentOk  = false;
bool  wx_shtOk      = false;   // el SHT30 respondio
bool  wx_thOk       = false;   // y su T y H estan dentro de la tolerancia del BME280
bool  wx_passed     = false;
float wx_current    = 0.0f;
float wx_bme_temp   = 0.0f;
float wx_bme_hum    = 0.0f;
float wx_sht_temp   = 0.0f;
float wx_sht_hum    = 0.0f;
String wx_failReason = "";
const float WX_TEMP_TOL = 3.0f;   // ±3°C diferencia max
const float WX_HUM_TOL  = 10.0f;  // ±10% HR diferencia max

// ============================================
// SOIL-QC (DFM Sensor via Serial)
// ============================================
// Protocolo DFM: paquete de datos con 12 humedad + 13 temp
float soil_hum[12]  = {0};
float soil_temp[13] = {0};
bool  soil_dataReady = false;
unsigned long lastSoilParse = 0;
String soilBuffer = "";

// ============================================
// UART MONITOR
// ============================================
#define UART_BUF_LINES 5
#define UART_LINE_LEN  22
char uartLines[UART_BUF_LINES][UART_LINE_LEN] = {};
int  uartLineIndex = 0;
bool uartInit      = false;

// ============================================
// SDI-12 VIEWER / EDITOR
// ============================================
// Direcciones SDI-12 validas: '0'-'9', 'a'-'z', 'A'-'Z' (62 en total)
#define SDI12_NUM_ADDR   62
#define SDI12_MAX_VALUES 30   // AquaCheck y similares devuelven >12 valores
#define SDI12_DATA_VISIBLE 5  // filas de valores visibles a la vez

enum Sdi12State {
  SDI12_IDLE,            // pantalla inicial "SDI-12"
  SDI12_SCANNING,        // escaneando direcciones (incremental)
  SDI12_LIST,            // lista de sensores encontrados + "Cambiar ID"
  SDI12_SENSOR,          // mostrando datos del sensor seleccionado
  SDI12_CHG_SELSRC,      // eligiendo CUAL sensor renombrar (origen)
  SDI12_NEWID,           // seleccionando ID nuevo (libre) con encoder
  SDI12_CHANGING,        // ejecutando cambio de ID + verificacion
  SDI12_CHGRESULT        // resultado del cambio de ID
};

Sdi12State sdi12State   = SDI12_IDLE;
bool   sdi12Active      = false;   // libreria iniciada?
char   sdi12Found[SDI12_NUM_ADDR]; // direcciones que respondieron
int    sdi12Count       = 0;       // cuantas respondieron
int    sdi12ScanIndex   = 0;       // progreso del escaneo (0..61)
int    sdi12Sel         = 0;       // seleccion en la lista (0..count = "Cambiar ID")
int    sdi12TopIndex    = 0;       // scroll de la lista
const int SDI12_VISIBLE = 4;

bool   sdi12NeedMeasure = false;   // pedir medicion al entrar a SENSOR
char   sdi12CurAddr     = '0';     // direccion del sensor en vista
String sdi12IdStr       = "";      // identificacion (aI!) sin la direccion
// Filas de identificacion para la vista del sensor (fabricante, modelo, serie, version SDI-12)
#define SDI12_INFO_MAX  4
String sdi12InfoRow[SDI12_INFO_MAX];
int    sdi12InfoCount   = 0;
int    sdi12WaitSec     = 0;       // segundos que pidio el sensor en la ultima medicion
float  sdi12Values[SDI12_MAX_VALUES];
int    sdi12NumValues   = 0;
int    sdi12DataScroll  = 0;        // scroll de la lista de valores del sensor
bool   sdi12UseConcurrent = true;   // proxima medicion: true=aC!, false=aM!
char   sdi12MeasMode      = 'C';    // modo usado en la ultima medicion ('C'/'M')

int    sdi12NewIdIndex  = 0;       // indice del ID nuevo a seleccionar (0..61)
char   sdi12ChgSrc      = '0';     // sensor origen elegido para renombrar
int    sdi12ChgSrcSel   = 0;       // seleccion en la lista de origen
bool   sdi12ChgOk       = false;
String sdi12ChgMsg      = "";

// ============================================
// BATTERY DISCHARGE TEST
// ============================================
enum DischState { DISCH_IDLE, DISCH_RUNNING, DISCH_DONE };
DischState dischState       = DISCH_IDLE;
float  disch_mAh            = 0.0f;
float  disch_mWh            = 0.0f;
float  disch_voltage        = 0.0f;
float  disch_current        = 0.0f;
float  disch_peakCurrent    = 0.0f;
unsigned long disch_startTime = 0;
unsigned long disch_duration  = 0;
unsigned long disch_lastSample= 0;
bool   disch_healthy        = false;

// ============================================
// RAW DATA PAGE
// ============================================
int rawDataPage        = 0;
const int RAW_PAGES    = 4;

// ============================================
// TEMP & HUM PAGE
// ============================================
// (solo usa los sensores, sin estado extra)

// ============================================
// CONFIG MENU
// ============================================
int  configSelection = 0;
const int configItems = 14;
bool isEditingConfig  = false;
float tempConfigValue = 0.0f;
int  configTopIndex   = 0;
const int CONFIG_VISIBLE = 5;

// ============================================
// PINOUT
// ============================================
int pinoutPage = 0;

// ============================================
// MENU POR EL USB SERIE
// ============================================
uint8_t cfgVersion     = 0;      // sube con cada saveConfig(): el menu serie reimprime Config
bool    serCfgAskReset = false;  // Config por serie: se pidio RESET ALL, falta confirmar con 's'
bool    serSawEol      = false;  // el monitor serie ya mando algun fin de linea (CR o NL)
bool    serKeyMode     = false;  // la linea en curso llega tecla a tecla: el equipo hace el eco
unsigned long serLastRx = 0;     // millis() del ultimo byte recibido por el USB serie
int     serTxCap       = 0;      // tamano del buffer de salida del USB serie (vacio)
bool    serEchoCut     = false;  // lo escrito tecla a tecla quedo cortado por otra salida

// Items de Config por serie (los 13 primeros; el 14 es RESET ALL): nombre de
// la pantalla, que es, valor por defecto y rango (los mismos de la web) en las
// unidades de la pantalla, y decimales para mostrarlo
struct SerCfg { const char* label; const char* desc; float def, lo, hi; int dec; };
const SerCfg SER_CFG[13] = {
  {"StartI mA",   "corriente que inicia la grabacion",       DEF_START_THRESH,          0.0f,  100000.0f, 3},
  {"EndI mA",     "corriente que la termina",                DEF_END_THRESH,            0.0f,  100000.0f, 3},
  {"Period s",    "periodo de muestreo de la grabacion",     DEF_SAMPLE / 1000.0f,      0.1f,  3600.0f,   2},
  {"MaxTime s",   "duracion maxima de la grabacion",         DEF_MAX_TIME / 1000.0f,    1.0f,  86400.0f,  1},
  {"OC mA",       "umbral de sobrecorriente",                DEF_OC_THRESH,             0.0f,  100000.0f, 2},
  {"Samples",     "muestras maximas de la grabacion",        (float)DEF_MAX_SAMPLES,    10.0f, 2000.0f,   0},
  {"Bat mAh",     "capacidad de la bateria",                 DEF_BAT_CAPACITY,          1.0f,  1000000.0f, 0},
  {"Vref V",      "tension esperada en A0 y A1 (Sense-QC)",  DEF_SA_VOLT_REF,           0.0f,  10.0f,     3},
  {"Vtol %",      "tolerancia de Vref",                      DEF_SA_VOLT_TOL * 100.0f,  0.0f,  100.0f,    2},
  {"Imin mA",     "corriente minima de los tests",           DEF_SA_CURR_MIN,           0.0f,  100000.0f, 3},
  {"Imax mA",     "corriente maxima de los tests",           DEF_SA_CURR_MAX,           0.0f,  100000.0f, 2},
  {"DischLim",    "corte de la descarga por corriente [mA]", DEF_DISCH_CURR,            0.0f,  100000.0f, 1},
  {"WiFi inicio", "red WiFi al arrancar (ON / OFF)",         DEF_WIFI_BOOT ? 1.0f : 0.0f, 0.0f, 1.0f,     0},
};

// ============================================
// RED WIFI Y PORTAL WEB
// ============================================
#define WEB_MAX_SENSORS  16           // sensores SDI-12 que guarda la web
#define WEB_MAX_WAIT_S   30           // tope de espera de una medicion SDI-12 [s]
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_MASK(255, 255, 255, 0);
WebServer webServer(80);
DNSServer webDns;
String    apName = "";

bool oledPresent = true;     // pantalla detectada al arrancar
bool wifiOn      = false;    // red WiFi encendida
bool wifiFailed  = false;    // no se pudo crear la red
bool ledDirty    = true;     // se escribio en la pantalla: el LED pudo recibir basura

// Sensores I2C detectados al arrancar (los ausentes no se leen: el ADS1115
// ausente dejaria colgada su lectura y el INA228 ausente, un puntero nulo)
bool inaFailed    = false;
bool adsPresent   = false;
bool bmePresent   = false;
bool sht30Present = false;

// Lecturas de sensores para la web: solo con la pestana Sensores abierta
const unsigned long WEB_ACTIVE_MS = 4000UL;
unsigned long webSenHit = 0, webTAds = 0, webTEnv = 0, envAt = 0;
float envBmeT = NAN, envBmeH = NAN, envBmeP = NAN;
float envS30T = NAN, envS30H = NAN;
float adsV[4] = {NAN, NAN, NAN, NAN};
bool  gpioP1 = false, gpioP2 = false, gpioUrx = false;

// Tareas SDI-12 de la web (por pasos, la web sigue respondiendo mientras un
// sensor mide). Los tipos van antes de la primera funcion: el IDE inserta ahi
// los prototipos automaticos y necesitan conocerlos.
struct WMeas {
  int n = -1;            // -1 = sin medir, -2 = el sensor no soporta el comando
  int t = 0;             // segundos de espera que pidio el sensor
  uint32_t at = 0;       // segundo de uptime en que se midio
  String raw;            // valores concatenados: "+1.23-4.5+6"
};
struct WSensor {
  char   addr = 0;
  String info;           // respuesta de aI! sin la direccion
  WMeas  c, m;           // resultados de aC! y aM!
};
enum WJobType : uint8_t { WJOB_NONE, WJOB_SCAN, WJOB_INFO, WJOB_MEASURE, WJOB_CHID };
struct WJob {
  WJobType type = WJOB_NONE;
  uint8_t phase = 0;
  int  i = 0;            // escaneo: direccion en curso
  int  k = 0;            // escaneo: sensor en curso / medicion: indice de aD
  char target = 0;       // sensor sobre el que se trabaja
  char mode = 'C';       // 'C' o 'M'
  bool both = false;     // medir aC! y despues aM!
  char newAddr = 0;
  int  n = -1, t = 0;
  unsigned long waitStart = 0, waitMs = 0;
  String raw;
};
WSensor wSensors[WEB_MAX_SENSORS];
int     wNSensors = 0;
WJob    wJob;
char    wScanFound[SDI12_NUM_ADDR];
int     wScanCount = 0;
String  wLastMsg = "";
bool    wLastErr = false;

// Actualizacion por WiFi (OTA). El archivo llega en trozos de 1436 bytes
// mientras el loop queda detenido en webServer.handleClient().
enum OtaState : uint8_t { OTA_IDLE, OTA_RX, OTA_OK, OTA_ERROR };
const size_t OTA_HDR = 36;     // bytes del encabezado del .bin que se revisan antes de grabar nada
struct OtaJob {
  OtaState st = OTA_IDLE;
  bool     archivo = false;    // llego un archivo en esta peticion
  bool     began = false;      // Update.begin() hecho: hay algo a medio grabar
  size_t   esperado = 0;       // tamano que anuncio la pagina (0 = no se sabe)
  size_t   recibido = 0;
  uint8_t  hdr[OTA_HDR];
  size_t   hdrLen = 0;
  size_t   marca = 0;          // caracteres de la marca OTA_ID que van coincidiendo
  bool     marcaOk = false;
  char     ver[16] = "";       // version que trae la marca del archivo
  size_t   verLen = 0;
  int      code = 200;         // resultado para la web
  String   err;                // mensaje para la web
  const char* corto = "";      // mensaje corto (pantalla y USB serie)
  unsigned long t0 = 0, tFin = 0, tDraw = 0;
  int      lastDec = -1;       // decenas de % ya informadas por serie
};
OtaJob ota;
unsigned long otaRebootAt = 0; // millis() en que se reinicia con el firmware nuevo (0 = no)
bool otaPendiente = false;     // firmware recien cargado por OTA que aun no se confirmo
bool otaArranque  = false;     // este arranque viene de una actualizacion: se enciende la red
const esp_partition_t* otaPartRun  = nullptr;   // particion que esta corriendo (app0 o app1)
const esp_partition_t* otaPartNext = nullptr;   // donde se grabaria una actualizacion
// Marca en la RAM del RTC: sobrevive a ESP.restart() (no a un corte de
// alimentacion) y le avisa al firmware que arranca que viene de una OTA
RTC_NOINIT_ATTR uint32_t otaRtc;
#define OTA_RTC_WIFI 0x51C30A7AUL

// ============================================
// FORWARD DECLARATIONS
// ============================================
void encoderISR();   // IRAM_ATTR va solo en la definicion
void handleEncoder();
void handleButtons();
void handleEncoderButton();
void handleBackButton();
void handleConfirmButton();
void selectMenuItem();

void saveConfig();
void loadConfig();
void restoreDefaults();
void restoreOneDefault(int idx);
void loadTempConfigValue();
void applyConfigValue();

void reallocArrays();
void updateCurrentReadings();
void computeCurrentStats(float& median, float& avg, bool& valid);
void handleRecording();
void startRecording();
void stopRecording();
void recordSample(unsigned long ts);
void resetRecording();

void updateBattery();
int  batPercentFromV(float v);
void updateUART();
void parseSoilData(String& line);
void updateSA();
void updateWX();
void updateDischarge();

void updateSDI12();
void sdi12Begin();
void exitSDI12();
void sdi12SendChar(uint8_t c);
void sdi12SendBreakAndCommand(const String& cmd);
int  sdi12ReadChar(unsigned long timeoutMs);
char sdi12AddrAt(int i);
int  sdi12IndexOf(char addr);
String sdi12Command(const String& cmd, uint16_t waitMs);
bool sdi12Probe(char addr);
bool sdi12AddrUsed(char addr);
int  sdi12NextFreeIndex(int from, int dir);
void sdi12DoScanStep();
int  sdi12ParseValues(const String& dr);
void sdi12DoMeasure(char addr, bool concurrent);
void sdi12BuildInfoRows();
int  sdi12ViewRows();
void sdi12ViewRow(int idx, char* out, size_t n);
void sdi12DoChangeId(char oldAddr, char newAddr);

void updateDisplay();
void drawMainMenu();
void drawCurrentView();
void drawGraphView();
void drawTableView();
void drawSenseQC();
void drawWeatherQC();
void drawSoilQC();
void drawRawDataView();
void drawTempHumView();
void drawUARTView();
void drawBatteryDischarge();
void drawConfigView();
void drawPinoutView();
void drawSDI12View();
void sdi12ShowBusy(const char* msg);
void drawBatteryIcon(int x, int y, int percent);
void drawScrollBar(int x, int y, int h, int cur, int total);
void drawWifiView();

// 0.1.7: INA228 protegido, pines compartidos, pantalla, LED y red WiFi
float inaCurrent_mA();
float inaBusVoltage_V();
float inaCharge_C();
void  inaResetAcc();
void  updateSerialInputs();
bool  gp67BusySdi();
void  sdi12ReleaseIfIdle();
void  pinsToTestInputs();
bool  i2cPresent(uint8_t addr);
void  oledSend();
void  ledWrite(uint8_t r, uint8_t g, uint8_t b);
void  ledUpdate();
void  apNameInit();
void  webStart();
void  webStop();
void  webLoop();
void  wJobStep();
bool  sdi12OledBusy();
bool  sdi12PinsBusy();
bool  anyTestRunning();
float useHours();

// 0.1.8: salida por el USB serie, menu SDI-12 por serie y pinout de la placa
void serAdd(char* line, size_t n, const char* key, float v, int dec);
void serAddStr(char* line, size_t n, const char* key, const char* val);
void serialCurrentLine();
void serialSamplesDump();
void serialRawLine();
void serialTempHumLine();
const char* thStatus(float t, float h, float bt, float bh);
void serialTick();
void sdi12FixTop(int sel);
void sdi12SerialSensor();
void sdi12SerialMenu();
void sdi12SerialCommand(String cmd);
void sdi12SerialTick();
void drawPinoutPcb(void);

// 0.1.9: menu completo por el USB serie
void goMainMenu();
float configValue(int idx);
void serialLine(String line);
int  serSeparators(const String& s);
int  serNum(const String& s);
bool serParseNum(String s, float& out);
void serFmt(char* b, size_t n, float v, int dec);
const char* serTestBlocked(bool pins);
uint32_t serialScreenKey();
void serialScreen();
void serialCommand(String cmd);
void serBad(const String& cmd);
void serialMainMenu();
void serialCurrentScreen();
void serialSaScreen();
void serialSaLine();
void serialWxScreen();
void serialWxLine();
void serialSoilScreen();
void serialSoilLine();
void serialDischScreen();
void serialDischLine();
void serialConfigList();
void serialConfigEdit();
void serialConfigCommand(const String& cmd);
void serialPinout();
void serialWifiScreen();

// 0.1.10: encabezado al arrancar y al abrir el monitor serie
void serialBanner();
void serialHello();
bool usbInToken();
void serialHostTick();
void serEchoBreak();
void serEchoRedraw();

// 0.1.11: actualizacion por WiFi (OTA)
extern "C" bool verifyRollbackLater();   // la llama el core al arrancar (ver otaBootCheck)
void otaBootCheck();
void otaTick();
void otaConfirm();
void otaReiniciar();
const char* otaOcupado();
int  otaPuede(const String& clave, const String& tam, String& err, const char*& corto);
void otaUpload(HTTPUpload& up);
void otaData(uint8_t* d, size_t n);
void otaMarca(const uint8_t* d, size_t n);
bool otaHeaderOk(const uint8_t* h, String& err);
void otaFinish(size_t total);
void otaFail(int code, const String& err, const char* corto);
void otaFailUpdate();
void otaProgreso();
bool otaPantallaActiva();
void otaPantalla();
void drawOtaView();
void hOtaCheck();
void hOtaDone();

// ============================================
// ISR ENCODER
// ============================================
void IRAM_ATTR encoderISR() {
  byte MSB = digitalRead(ENCODER_TRA);
  byte LSB = digitalRead(ENCODER_TRB);
  byte encoded = (MSB << 1) | LSB;
  byte sum     = (lastEncoded << 2) | encoded;
  if (sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) encoderCounter = encoderCounter + 1;
  if (sum == 0b1110 || sum == 0b0111 || sum == 0b0001 || sum == 0b1000) encoderCounter = encoderCounter - 1;
  lastEncoded = encoded;
}

// ============================================
// SETUP
// ============================================
void setup() {
  otaBootCheck();                  // viene de una actualizacion por WiFi? (antes que nada)

  // USB serie: buffer de 2 KB (todo lo del arranque queda guardado hasta que
  // la PC lea el puerto) y espera corta si la PC tiene el cable conectado pero
  // no lee el puerto
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  Serial.setTxTimeoutMs(20);
#endif
  serTxCap = Serial.availableForWrite();   // con el buffer aun vacio
  serialBanner();                  // version del firmware; el menu sale en el primer loop
  if (otaPendiente)
    Serial.printf("Firmware nuevo (actualizado por WiFi) en %s: si se reinicia en los proximos %lu s vuelve al anterior\r\n",
                  otaPartRun ? otaPartRun->label : "?", OTA_CONFIRMA_MS / 1000UL);
  else if (otaArranque)
    Serial.println("El firmware nuevo no arranco bien: el equipo volvio a este (el anterior)");
  Serial.println("Arrancando...");

  EEPROM.begin(EEPROM_SIZE);
  loadConfig();

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);           // la misma velocidad que usa la pantalla

  // Pantalla (0x3C o 0x3D). Se busca 3 veces: algunas tardan en responder al
  // encender. Sin pantalla el equipo arranca con la red WiFi encendida.
  uint8_t oledAddr = 0;
  for (int t = 0; t < 3 && !oledAddr; t++) {
    if (i2cPresent(0x3C))      oledAddr = 0x3C;
    else if (i2cPresent(0x3D)) oledAddr = 0x3D;
    else                       delay(50);
  }
  oledPresent = (oledAddr != 0);
  if (oledAddr == 0x3D) u8g2.setI2CAddress(0x3D * 2);
  if (!oledPresent) Serial.println("Pantalla no encontrada: se enciende la red WiFi");
  if (oledPresent) {
    u8g2.begin();
    u8g2.setFont(u8g2_font_6x10_tf);
  }

  // ADS1115, BME280 y SHT30: se anota cuales respondieron
  adsPresent = ads.begin();
  if (!adsPresent) Serial.println("ADS1115 no encontrado (sin A0/A1 ni bateria)");
  ads.setGain(GAIN_ONE);
  bmePresent = bme.begin(0x76);
  if (!bmePresent) Serial.println("BME280 no encontrado");
  sht30Present = sht30.begin(0x44);
  if (!sht30Present) Serial.println("SHT30 no encontrado");

  // INA228: sin el no hay medicion ni tests, pero el resto del equipo funciona
  inaFailed = !ina228.begin();
  if (inaFailed) {
    Serial.println("ERROR: el INA228 no responde (I2C SDA=GP8 SCL=GP9)");
  } else {
    ina228.setShunt(0.015, 20.0);
    ina228.setAveragingCount(INA228_COUNT_128);
  }

  // Pines
  pinMode(ENCODER_TRA,  INPUT_PULLUP);
  pinMode(ENCODER_TRB,  INPUT_PULLUP);
  pinMode(BTN_ENCODER,  INPUT_PULLUP);
  pinMode(BTN_BACK,     INPUT_PULLUP);
  pinMode(BTN_CONFIRM,  INPUT_PULLUP);
  pinMode(PULSE1_PIN,   INPUT);     // GP6/GP7: el bus SDI-12 los toma solo al usarlo
  pinMode(PULSE2_PIN,   INPUT);
  pinMode(UART_RX_PIN,  INPUT);

  lastEncoded = (digitalRead(ENCODER_TRA) << 1) | digitalRead(ENCODER_TRB);
  attachInterrupt(digitalPinToInterrupt(ENCODER_TRA), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_TRB), encoderISR, CHANGE);

  apNameInit();                    // nombre de la red (sin encender el WiFi)
  updateBattery();

  // Pantalla bienvenida
  if (oledPresent) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(20, 28, "QC LemBot");
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(16, 46, "v" FW_VERSION " ESP32-C3");
    u8g2.setFont(u8g2_font_5x7_tf);
    if (otaArranque) {               // 0.1.11: viene de una actualizacion por WiFi
      const char* m = otaPendiente ? "Actualizado por WiFi" : "Volvio al anterior";
      u8g2.drawStr((128 - u8g2.getStrWidth(m)) / 2, inaFailed ? 55 : 60, m);
    }
    if (inaFailed) u8g2.drawStr(19, otaArranque ? 63 : 60, "INA228 no responde");
    oledSend();
    ledUpdate();
    delay(2000);
  }

  reallocArrays();

  // Red WiFi: sin pantalla siempre (se maneja desde la web); con pantalla,
  // segun Config > "WiFi inicio" (apagada por defecto). Despues de una
  // actualizacion por WiFi tambien, para que la pagina vea la version nueva.
  if (!oledPresent || WIFI_BOOT_ON || otaArranque) webStart();
  ledUpdate();
}

// ============================================
// MAIN LOOP
// ============================================
void loop() {
  handleEncoder();
  handleButtons();

  // Bateria cada 2s
  static unsigned long lastBatUpdate = 0;
  if (millis() - lastBatUpdate > 2000) {
    updateBattery();
    lastBatUpdate = millis();
  }

  if (!inaFailed) {
    // Corriente: siempre, aunque la pantalla muestre otro menu (la web la
    // muestra). El INA228 promedia 128 conversiones (~0,4 s por dato): basta
    // leerlo cada 50 ms. En pausa durante la descarga de bateria, que usa el
    // acumulador de carga del INA228.
    if (dischState != DISCH_RUNNING) {
      static unsigned long lastCur = 0;
      if (millis() - lastCur >= 50) { lastCur = millis(); updateCurrentReadings(); }
      handleRecording();
    }
    // Tests y descarga: siempre (cada uno no hace nada si no esta activo), asi
    // funcionan igual desde la pantalla o desde la web
    updateSA();
    updateWX();
    updateDischarge();
  }

  serialHostTick();                      // se abrio el monitor serie: encabezado y pantalla
  updateSerialInputs();                  // menu por serie, sonda DFM y UART monitor
  if (currentState == MENU_SDI12) {
    sdi12SerialTick();                   // avisa por serie antes de una operacion larga
    updateSDI12();
  }
  sdi12SerialTick();
  serialTick();                          // menu por serie: pantalla actual y lineas de datos

  if (wifiOn) webLoop();                 // portal web y tareas SDI-12 de la web
  otaTick();                             // confirmar el firmware nuevo / reiniciar tras una OTA

  updateDisplay();                       // solo envia lo que cambio
  ledUpdate();                           // LED RGB del C3 "Pro" (GP8 = SDA)
  delay(wifiOn ? 2 : 10);
}

// ============================================
// ENCODER HANDLER
// ============================================
void handleEncoder() {
  if (encoderCounter == lastEncoderCounter) return;
  int diff = (encoderCounter - lastEncoderCounter) / 2;
  if (diff == 0) { lastEncoderCounter = encoderCounter; return; }

  if (currentState == MENU_MAIN) {
    menuSelection += diff;
    while (menuSelection < 0) menuSelection += menuItems;
    while (menuSelection >= menuItems) menuSelection -= menuItems;
    if (menuSelection < menuTopIndex) menuTopIndex = menuSelection;
    else if (menuSelection >= menuTopIndex + MENU_VISIBLE) menuTopIndex = menuSelection - MENU_VISIBLE + 1;
  }
  else if (currentState == MENU_TABLE_VIEW) {
    tableScrollOffset -= diff;
    if (tableScrollOffset < 0) tableScrollOffset = 0;
    if (tableScrollOffset >= sampleCount) tableScrollOffset = max(0, sampleCount - 1);
  }
  else if (currentState == MENU_RAW_DATA) {
    rawDataPage += diff;   // horario avanza a la siguiente pestana
    while (rawDataPage < 0)          rawDataPage += RAW_PAGES;
    while (rawDataPage >= RAW_PAGES) rawDataPage -= RAW_PAGES;
  }
  else if (currentState == MENU_CONFIG && !isEditingConfig) {
    configSelection += diff;
    while (configSelection < 0) configSelection += configItems;
    while (configSelection >= configItems) configSelection -= configItems;
    if (configSelection < configTopIndex) configTopIndex = configSelection;
    else if (configSelection >= configTopIndex + CONFIG_VISIBLE) configTopIndex = configSelection - CONFIG_VISIBLE + 1;
  }
  else if (currentState == MENU_CONFIG && isEditingConfig) {
    // Paso diferente segun tipo de variable
    float step = 0.1f;
    if (configSelection == 2) step = 0.5f;   // sample period
    if (configSelection == 3) step = 5.0f;   // max time
    if (configSelection == 5) step = 10.0f;  // max samples
    if (configSelection == 6) step = 100.0f; // bat capacity
    if (configSelection == 12) {
      tempConfigValue = (diff > 0) ? 1.0f : 0.0f;   // WiFi inicio: derecha = ON, izquierda = OFF
    } else {
      tempConfigValue += diff * step;
      if (tempConfigValue < 0.0f) tempConfigValue = 0.0f;
    }
  }
  else if (currentState == MENU_PINOUT) {
    pinoutPage += diff;
    while (pinoutPage < 0) pinoutPage += 3;
    while (pinoutPage > 2) pinoutPage -= 3;
  }
  else if (currentState == MENU_SDI12 && sdi12State == SDI12_LIST) {
    int total = sdi12Count + 1; // +1 = opcion "Cambiar ID"
    sdi12Sel += diff;
    while (sdi12Sel < 0)       sdi12Sel += total;
    while (sdi12Sel >= total)  sdi12Sel -= total;
    if (sdi12Sel < sdi12TopIndex) sdi12TopIndex = sdi12Sel;
    else if (sdi12Sel >= sdi12TopIndex + SDI12_VISIBLE) sdi12TopIndex = sdi12Sel - SDI12_VISIBLE + 1;
  }
  else if (currentState == MENU_SDI12 && sdi12State == SDI12_CHG_SELSRC) {
    if (sdi12Count > 0) {
      sdi12ChgSrcSel += diff;
      while (sdi12ChgSrcSel < 0)          sdi12ChgSrcSel += sdi12Count;
      while (sdi12ChgSrcSel >= sdi12Count) sdi12ChgSrcSel -= sdi12Count;
      if (sdi12ChgSrcSel < sdi12TopIndex) sdi12TopIndex = sdi12ChgSrcSel;
      else if (sdi12ChgSrcSel >= sdi12TopIndex + SDI12_VISIBLE) sdi12TopIndex = sdi12ChgSrcSel - SDI12_VISIBLE + 1;
    }
  }
  else if (currentState == MENU_SDI12 && sdi12State == SDI12_NEWID) {
    // Solo se permite elegir IDs que NO esten en uso por sensores conectados
    int dir   = (diff > 0) ? 1 : -1;
    int steps = abs(diff);
    for (int s = 0; s < steps; s++) sdi12NewIdIndex = sdi12NextFreeIndex(sdi12NewIdIndex, dir);
  }
  else if (currentState == MENU_SDI12 && sdi12State == SDI12_SENSOR) {
    // Scroll por todas las filas: identificacion del sensor + valores
    int rows = sdi12ViewRows();
    if (rows > SDI12_DATA_VISIBLE) {
      sdi12DataScroll += diff;
      if (sdi12DataScroll < 0) sdi12DataScroll = 0;
      int maxOff = rows - SDI12_DATA_VISIBLE;
      if (sdi12DataScroll > maxOff) sdi12DataScroll = maxOff;
    }
  }

  lastEncoderCounter = encoderCounter;
}

// ============================================
// BUTTON HANDLERS
// ============================================
void handleButtons() {
  unsigned long now = millis();
  bool btnEnc  = digitalRead(BTN_ENCODER);
  bool btnBack = digitalRead(BTN_BACK);
  bool btnConf = digitalRead(BTN_CONFIRM);

  if (btnEnc  == LOW && lastBtnEncoderState == HIGH && now - lastDebounceTime > DEBOUNCE_DELAY) {
    handleEncoderButton(); lastDebounceTime = now;
  }
  if (btnBack == LOW && lastBtnBackState    == HIGH && now - lastDebounceTime > DEBOUNCE_DELAY) {
    handleBackButton();    lastDebounceTime = now;
  }
  if (btnConf == LOW && lastBtnConfirmState == HIGH && now - lastDebounceTime > DEBOUNCE_DELAY) {
    handleConfirmButton(); lastDebounceTime = now;
  }

  lastBtnEncoderState = btnEnc;
  lastBtnBackState    = btnBack;
  lastBtnConfirmState = btnConf;
}

void handleEncoderButton() {
  if (currentState == MENU_MAIN) {
    selectMenuItem();
  } else if (currentState == MENU_CONFIG && isEditingConfig) {
    // Guardar valor editado
    applyConfigValue();
    isEditingConfig = false;
  } else if (currentState == MENU_SDI12 && sdi12State == SDI12_SENSOR) {
    // En la pantalla de datos: el click re-pide los valores con aM!
    // (algunos sensores devuelven mas valores con aM! que con aC!)
    sdi12UseConcurrent = false;
    sdi12NeedMeasure   = true;
  } else {
    goMainMenu();                        // desde cualquier pantalla: volver al menu principal
  }
}

// Volver al menu principal (boton del encoder y "menu" por serie). Resetea
// solo el tester de la pantalla que se deja: los iniciados desde la web
// siguen corriendo en segundo plano.
void goMainMenu() {
  bool wasSdi = (currentState == MENU_SDI12);
  if (currentState == MENU_TESTER_SA)         testerStateSA = SA_IDLE;
  if (currentState == MENU_TESTER_WEATHER)    testerStateWX = WX_IDLE;
  if (currentState == MENU_BATTERY_DISCHARGE) dischState    = DISCH_IDLE;
  currentState     = MENU_MAIN;
  menuSelection    = 0;
  menuTopIndex     = 0;
  isEditingConfig  = false;
  configSelection  = 0;
  configTopIndex   = 0;
  if (wasSdi) sdi12ReleaseIfIdle();   // GP6/GP7 vuelven a Pulse1/Pulse2
}

void handleBackButton() {
  if (currentState == MENU_TABLE_VIEW) {
    resetRecording();
    currentState     = MENU_CURRENT_VIEW;
    currentViewPage  = 0;
  }
  else if (currentState == MENU_GRAPH_VIEW) {
    currentState     = MENU_CURRENT_VIEW;
    currentViewPage  = 0;
  }
  else if (currentState == MENU_CURRENT_VIEW) {
    if (currentViewPage == 1) {
      currentViewPage = 0;                 // pag2 -> pag1
    } else {
      currentState  = MENU_MAIN;           // pag1 -> menu principal
      menuSelection = 0;
      menuTopIndex  = 0;
    }
  }
  else if (currentState == MENU_CONFIG) {
    if (isEditingConfig) {
      // Cancelar edicion: restaurar default de esa variable
      restoreOneDefault(configSelection);
      isEditingConfig = false;
    } else if (configSelection == configItems - 1) {
      // Ultimo item = restaurar TODOS los defaults
      restoreDefaults();
    } else {
      currentState    = MENU_MAIN;
      configSelection = 0;
      configTopIndex  = 0;
    }
  }
  else if (currentState == MENU_TESTER_SA) {
    testerStateSA = SA_IDLE;
    currentState  = MENU_MAIN;
  }
  else if (currentState == MENU_TESTER_WEATHER) {
    testerStateWX = WX_IDLE;
    currentState  = MENU_MAIN;
  }
  else if (currentState == MENU_BATTERY_DISCHARGE) {
    if (dischState == DISCH_RUNNING) {
      dischState = DISCH_DONE; // parar
    } else {
      dischState   = DISCH_IDLE;
      currentState = MENU_MAIN;
    }
  }
  else if (currentState == MENU_SDI12) {
    switch (sdi12State) {
      case SDI12_SENSOR:                       // datos -> lista
        sdi12State    = SDI12_LIST;
        break;
      case SDI12_NEWID:                        // nuevo id -> elegir origen
        sdi12State    = SDI12_CHG_SELSRC;
        sdi12TopIndex = 0;
        break;
      case SDI12_CHG_SELSRC:                   // elegir origen -> lista
        sdi12State    = SDI12_LIST;
        sdi12TopIndex = 0;
        break;
      case SDI12_LIST:                         // lista -> inicial
      case SDI12_SCANNING:
      case SDI12_CHGRESULT:
        sdi12State    = SDI12_IDLE;
        break;
      case SDI12_IDLE:                         // inicial -> menu principal
      default:
        currentState  = MENU_MAIN;
        menuSelection = 0;
        menuTopIndex  = 0;
        sdi12ReleaseIfIdle();                  // GP6/GP7 vuelven a Pulse1/Pulse2
        break;
    }
  }
  else if (currentState != MENU_MAIN) {
    currentState    = MENU_MAIN;
    menuSelection   = 0;
    menuTopIndex    = 0;
    isEditingConfig = false;
  }
}

void handleConfirmButton() {
  if (currentState == MENU_MAIN) {
    selectMenuItem();
  }
  else if (currentState == MENU_CURRENT_VIEW) {
    if (currentViewPage == 0) {
      currentViewPage = 1;                   // pag1 -> pag2
    } else {
      currentViewPage = 0;
      currentState    = MENU_GRAPH_VIEW;     // pag2 -> grafico
    }
  }
  else if (currentState == MENU_GRAPH_VIEW) {
    currentState      = MENU_TABLE_VIEW;     // grafico -> tabla
    tableScrollOffset = 0;
  }
  else if (currentState == MENU_TABLE_VIEW) {
    currentState    = MENU_CURRENT_VIEW;     // tabla -> pag1 (cicla)
    currentViewPage = 0;
  }
  else if (currentState == MENU_RAW_DATA) {
    rawDataPage = (rawDataPage + 1) % RAW_PAGES;
  }
  else if (currentState == MENU_PINOUT) {
    pinoutPage = (pinoutPage + 1) % 3;
  }
  else if (currentState == MENU_CONFIG && !isEditingConfig) {
    if (configSelection == configItems - 1) {
      // Ultimo item = restaurar todos
      restoreDefaults();
    } else {
      isEditingConfig   = true;
      loadTempConfigValue();
    }
  }
  else if (currentState == MENU_CONFIG && isEditingConfig) {
    applyConfigValue();
    isEditingConfig = false;
  }
  else if (currentState == MENU_TESTER_SA) {
    // Una prueba a la vez; GP6/GP7 libres del bus SDI-12; sin INA228 no hay test
    if ((testerStateSA == SA_IDLE || testerStateSA == SA_RESULT) &&
        !anyTestRunning() && !gp67BusySdi() && !inaFailed) {
      // Iniciar nuevo test
      pinsToTestInputs();
      testerStateSA = SA_TESTING;
      sa_testStart  = millis();
      sa_pulseReset = true;
      sa_passed     = false;
      sa_failReason = "";
    }
  }
  else if (currentState == MENU_TESTER_WEATHER) {
    // Una prueba a la vez; sin INA228 no hay test. Weather-QC no usa GP6/GP7.
    if ((testerStateWX == WX_IDLE || testerStateWX == WX_RESULT) &&
        !anyTestRunning() && !inaFailed) {
      testerStateWX = WX_TESTING;
      sa_testStart  = millis();
      wx_passed     = false;
      wx_failReason = "";
    }
  }
  else if (currentState == MENU_BATTERY_DISCHARGE) {
    if (dischState == DISCH_IDLE && !anyTestRunning() && !inaFailed) {
      // Una grabacion abierta quedaria leyendo el acumulador de la descarga
      if (isRecording) { stopRecording(); endingRecording = false; }
      dischState       = DISCH_RUNNING;
      disch_startTime  = millis();
      disch_lastSample = millis();
      disch_mAh        = 0;
      disch_mWh        = 0;
      disch_peakCurrent= 0;
      inaResetAcc();
    } else if (dischState == DISCH_DONE) {
      dischState = DISCH_IDLE;
    }
  }
  else if (currentState == MENU_WIFI) {
    if (wifiOn) webStop(); else webStart();   // OK enciende / apaga la red
  }
  else if (currentState == MENU_SDI12) {
    switch (sdi12State) {
      case SDI12_IDLE:
        // Iniciar escaneo de todas las direcciones
        sdi12Count     = 0;
        sdi12ScanIndex = 0;
        sdi12Sel       = 0;
        sdi12TopIndex  = 0;
        sdi12State     = SDI12_SCANNING;
        break;
      case SDI12_LIST:
        if (sdi12Sel < sdi12Count) {
          // Sensor seleccionado -> ver sus datos (lectura normal: aC!)
          sdi12CurAddr       = sdi12Found[sdi12Sel];
          sdi12UseConcurrent = true;
          sdi12NeedMeasure   = true;
          sdi12State         = SDI12_SENSOR;
        } else {
          // Ultima opcion = "Cambiar ID" -> elegir sensor origen
          sdi12ChgSrcSel = 0;
          sdi12TopIndex  = 0;
          sdi12State     = SDI12_CHG_SELSRC;
        }
        break;
      case SDI12_CHG_SELSRC:
        if (sdi12Count > 0) {
          sdi12ChgSrc     = sdi12Found[sdi12ChgSrcSel];
          // arrancar en el primer ID libre (no usado por sensores conectados)
          sdi12NewIdIndex = sdi12AddrUsed(sdi12AddrAt(0)) ? sdi12NextFreeIndex(0, 1) : 0;
          sdi12State      = SDI12_NEWID;
        }
        break;
      case SDI12_SENSOR:
        sdi12UseConcurrent = true;  // OK re-pide con aC!
        sdi12NeedMeasure   = true;
        break;
      case SDI12_NEWID:
        // Confirmar nuevo ID -> ejecutar cambio
        sdi12State = SDI12_CHANGING;
        break;
      case SDI12_CHGRESULT:
        sdi12State = SDI12_IDLE;   // volver a la vista inicial
        break;
      default:
        break;
    }
  }
}

void selectMenuItem() {
  switch (menuSelection) {
    case 0: currentState = MENU_CURRENT_VIEW;         resetRecording(); break;
    case 1: currentState = MENU_TESTER_SA;            if (testerStateSA != SA_TESTING) testerStateSA = SA_IDLE; break;
    case 2: currentState = MENU_TESTER_WEATHER;       if (testerStateWX != WX_TESTING) testerStateWX = WX_IDLE; break;
    case 3: currentState = MENU_TESTER_SOIL;          soilBuffer = ""; break;
    case 4: currentState = MENU_RAW_DATA;             rawDataPage = 0; break;
    case 5: currentState = MENU_TEMP_HUM;             break;
    case 6: currentState = MENU_UART;                 break;
    case 7: currentState = MENU_SDI12;                sdi12State = SDI12_IDLE; break;   // el bus se toma al usarlo
    case 8: currentState = MENU_BATTERY_DISCHARGE;    if (dischState != DISCH_RUNNING) dischState = DISCH_IDLE; break;
    case 9: currentState = MENU_CONFIG;               configSelection = 0; configTopIndex = 0; break;
    case 10: currentState = MENU_PINOUT;              pinoutPage = 0; break;
    case 11: currentState = MENU_WIFI;                if (!wifiOn) webStart(); break;
  }
}

// ============================================
// CONFIG HELPERS
// ============================================
void loadTempConfigValue() {
  tempConfigValue = configValue(configSelection);   // 13 = RESET ALL (marcador): 0
}

// Valor de cada item de Config en las unidades de la pantalla (s, %, ON = 1).
// Lo usan la pantalla, la edicion con el encoder y el menu por serie.
float configValue(int idx) {
  switch (idx) {
    case  0: return CURRENT_START_THRESHOLD;
    case  1: return CURRENT_END_THRESHOLD;
    case  2: return SAMPLE_PERIOD / 1000.0f;
    case  3: return MAX_RECORD_TIME / 1000.0f;
    case  4: return OC_THRESHOLD;
    case  5: return (float)MAX_SAMPLES_CONFIG;
    case  6: return BAT_CAPACITY_MAH;
    case  7: return SA_VOLT_REF;
    case  8: return SA_VOLT_TOL * 100.0f;
    case  9: return SA_CURR_MIN;
    case 10: return SA_CURR_MAX;
    case 11: return DISCH_CURR_LIMIT;
    case 12: return WIFI_BOOT_ON ? 1.0f : 0.0f;
    default: return 0.0f;                     // 13 = RESET ALL
  }
}

void applyConfigValue() {
  switch (configSelection) {
    case  0: CURRENT_START_THRESHOLD = tempConfigValue; break;
    case  1: CURRENT_END_THRESHOLD   = tempConfigValue; break;
    case  2: SAMPLE_PERIOD     = (unsigned long)(tempConfigValue * 1000); break;
    case  3: MAX_RECORD_TIME   = (unsigned long)(tempConfigValue * 1000); break;
    case  4: OC_THRESHOLD      = tempConfigValue; break;
    case  5: MAX_SAMPLES_CONFIG = (int)tempConfigValue; reallocArrays(); break;
    case  6: BAT_CAPACITY_MAH  = tempConfigValue; break;
    case  7: SA_VOLT_REF       = tempConfigValue; break;
    case  8: SA_VOLT_TOL       = tempConfigValue / 100.0f; break;
    case  9: SA_CURR_MIN       = tempConfigValue; break;
    case 10: SA_CURR_MAX       = tempConfigValue; break;
    case 11: DISCH_CURR_LIMIT  = tempConfigValue; break;
    case 12: WIFI_BOOT_ON      = tempConfigValue > 0.5f; break;
    case 13: restoreDefaults(); return;
  }
  saveConfig();
}

void restoreOneDefault(int idx) {
  switch (idx) {
    case  0: CURRENT_START_THRESHOLD = DEF_START_THRESH;  break;
    case  1: CURRENT_END_THRESHOLD   = DEF_END_THRESH;    break;
    case  2: SAMPLE_PERIOD           = DEF_SAMPLE;        break;
    case  3: MAX_RECORD_TIME         = DEF_MAX_TIME;      break;
    case  4: OC_THRESHOLD            = DEF_OC_THRESH;     break;
    case  5: MAX_SAMPLES_CONFIG      = DEF_MAX_SAMPLES; reallocArrays(); break;
    case  6: BAT_CAPACITY_MAH        = DEF_BAT_CAPACITY;  break;
    case  7: SA_VOLT_REF             = DEF_SA_VOLT_REF;   break;
    case  8: SA_VOLT_TOL             = DEF_SA_VOLT_TOL;   break;
    case  9: SA_CURR_MIN             = DEF_SA_CURR_MIN;   break;
    case 10: SA_CURR_MAX             = DEF_SA_CURR_MAX;   break;
    case 11: DISCH_CURR_LIMIT        = DEF_DISCH_CURR;    break;
    case 12: WIFI_BOOT_ON            = DEF_WIFI_BOOT;     break;
    case 13: restoreDefaults(); break;
  }
  saveConfig();
}

// ============================================
// EEPROM
// ============================================
void saveConfig() {
  EEPROM.write(EEPROM_MAGIC, 0xBB);
  EEPROM.put(ADDR_START_THRESH,   CURRENT_START_THRESHOLD);
  EEPROM.put(ADDR_END_THRESH,     CURRENT_END_THRESHOLD);
  EEPROM.put(ADDR_SAMPLE_PERIOD,  SAMPLE_PERIOD);
  EEPROM.put(ADDR_MAX_REC_TIME,   MAX_RECORD_TIME);
  EEPROM.put(ADDR_OC_THRESHOLD,   OC_THRESHOLD);
  EEPROM.put(ADDR_MAX_SAMPLES,    MAX_SAMPLES_CONFIG);
  EEPROM.put(ADDR_BAT_CAPACITY,   BAT_CAPACITY_MAH);
  EEPROM.put(ADDR_SA_VOLT_REF,    SA_VOLT_REF);
  EEPROM.put(ADDR_SA_VOLT_TOL,    SA_VOLT_TOL);
  EEPROM.put(ADDR_SA_CURR_MIN,    SA_CURR_MIN);
  EEPROM.put(ADDR_SA_CURR_MAX,    SA_CURR_MAX);
  EEPROM.put(ADDR_DISCH_CURR_LIM, DISCH_CURR_LIMIT);
  EEPROM.write(ADDR_WIFI_BOOT,    WIFI_BOOT_ON ? 1 : 0);
  EEPROM.commit();
  cfgVersion++;                     // el menu por serie vuelve a mostrar Config
}

void loadConfig() {
  if (EEPROM.read(EEPROM_MAGIC) == 0xBB) {
    EEPROM.get(ADDR_START_THRESH,   CURRENT_START_THRESHOLD);
    EEPROM.get(ADDR_END_THRESH,     CURRENT_END_THRESHOLD);
    EEPROM.get(ADDR_SAMPLE_PERIOD,  SAMPLE_PERIOD);
    EEPROM.get(ADDR_MAX_REC_TIME,   MAX_RECORD_TIME);
    EEPROM.get(ADDR_OC_THRESHOLD,   OC_THRESHOLD);
    EEPROM.get(ADDR_MAX_SAMPLES,    MAX_SAMPLES_CONFIG);
    EEPROM.get(ADDR_BAT_CAPACITY,   BAT_CAPACITY_MAH);
    EEPROM.get(ADDR_SA_VOLT_REF,    SA_VOLT_REF);
    EEPROM.get(ADDR_SA_VOLT_TOL,    SA_VOLT_TOL);
    EEPROM.get(ADDR_SA_CURR_MIN,    SA_CURR_MIN);
    EEPROM.get(ADDR_SA_CURR_MAX,    SA_CURR_MAX);
    EEPROM.get(ADDR_DISCH_CURR_LIM, DISCH_CURR_LIMIT);
    WIFI_BOOT_ON = EEPROM.read(ADDR_WIFI_BOOT) == 1;   // 0xFF de una version anterior = OFF
  } else {
    restoreDefaults();
  }
}

void restoreDefaults() {
  CURRENT_START_THRESHOLD = DEF_START_THRESH;
  CURRENT_END_THRESHOLD   = DEF_END_THRESH;
  SAMPLE_PERIOD           = DEF_SAMPLE;
  MAX_RECORD_TIME         = DEF_MAX_TIME;
  OC_THRESHOLD            = DEF_OC_THRESH;
  MAX_SAMPLES_CONFIG      = DEF_MAX_SAMPLES;
  BAT_CAPACITY_MAH        = DEF_BAT_CAPACITY;
  SA_VOLT_REF             = DEF_SA_VOLT_REF;
  SA_VOLT_TOL             = DEF_SA_VOLT_TOL;
  SA_CURR_MIN             = DEF_SA_CURR_MIN;
  SA_CURR_MAX             = DEF_SA_CURR_MAX;
  DISCH_CURR_LIMIT        = DEF_DISCH_CURR;
  WIFI_BOOT_ON            = DEF_WIFI_BOOT;
  reallocArrays();
  saveConfig();
}

// ============================================
// MEMORY MANAGEMENT
// ============================================
void reallocArrays() {
  if (recordedCurrents) { delete[] recordedCurrents; delete[] recordedTimes; delete[] recordedMAh; }
  MAX_SAMPLES_CONFIG = constrain(MAX_SAMPLES_CONFIG, 10, 2000);   // evita agotar la RAM
  MAX_SAMPLES = MAX_SAMPLES_CONFIG;
  recordedCurrents = new float[MAX_SAMPLES];
  recordedTimes    = new unsigned long[MAX_SAMPLES];
  recordedMAh      = new float[MAX_SAMPLES];
  for (int i = 0; i < MAX_SAMPLES; i++) { recordedCurrents[i] = 0; recordedTimes[i] = 0; recordedMAh[i] = 0; }
  // Los arreglos nuevos estan vacios: reiniciar el conteo evita leer fuera de ellos
  sampleCount       = 0;
  isRecording       = false;
  recordingComplete = false;
  endingRecording   = false;
}

// ============================================
// CURRENT MONITORING
// ============================================
// INA228 protegido: si no respondio al arrancar no se le habla (la libreria
// usaria un puntero nulo) y se devuelve 0
float inaCurrent_mA()   { return inaFailed ? 0.0f : ina228.getCurrent_mA(); }
float inaBusVoltage_V() { return inaFailed ? 0.0f : ina228.getBusVoltage_V(); }
float inaCharge_C()     { return inaFailed ? 0.0f : ina228.readCharge(); }
void  inaResetAcc()     { if (!inaFailed) ina228.resetAccumulators(); }

void updateCurrentReadings() {
  currentVoltage = inaBusVoltage_V();
  currentCurrent = inaCurrent_mA();
  if (currentCurrent > max_current_mA) max_current_mA = currentCurrent;

  // Minima corriente > 0 (captura valores muy bajos, ej. 0.012 mA)
  if (currentCurrent > 0.0f) {
    if (min_current_mA <= 0.0f || currentCurrent < min_current_mA) min_current_mA = currentCurrent;
  }

  float charge_C = inaCharge_C();
  currentMAh = charge_C / 3.6f;

  // Integracion independiente para el estimado de uso (mAh = mA * h)
  unsigned long now = millis();
  if (estLastTime != 0 && currentCurrent > 0.0f) {
    float dt_h = (now - estLastTime) / 3600000.0f;
    estMAh += currentCurrent * dt_h;
  }
  estLastTime = now;
}

// Estadisticas de las muestras grabadas: mediana y promedio
void computeCurrentStats(float& median, float& avg, bool& valid) {
  valid = sampleCount > 0;
  if (!valid) { median = 0; avg = 0; return; }

  float sum  = 0;
  float bmin = recordedCurrents[0], bmax = recordedCurrents[0];
  for (int i = 0; i < sampleCount; i++) {
    float v = recordedCurrents[i];
    sum += v;
    if (v < bmin) bmin = v;
    if (v > bmax) bmax = v;
  }
  avg = sum / sampleCount;

  // Mediana via histograma (sin ordenar ni buffers extra)
  const int NB = 40;
  int hist[NB];
  for (int b = 0; b < NB; b++) hist[b] = 0;
  float range = bmax - bmin;
  if (range < 0.0001f) range = 0.0001f;
  float bs = range / NB;
  for (int i = 0; i < sampleCount; i++) {
    int b = constrain((int)((recordedCurrents[i] - bmin) / bs), 0, NB - 1);
    hist[b]++;
  }
  int half = (sampleCount + 1) / 2, cum = 0;
  median = bmax;
  for (int b = 0; b < NB; b++) {
    cum += hist[b];
    if (cum >= half) { median = bmin + (b + 0.5f) * bs; break; }
  }
}

void handleRecording() {
  unsigned long now = millis();
  if (!isRecording && !recordingComplete && currentCurrent > CURRENT_START_THRESHOLD) startRecording();

  if (isRecording) {
    if (!endingRecording) {
      if (currentCurrent < CURRENT_END_THRESHOLD ||
          (now - recordStartTime) >= MAX_RECORD_TIME ||
          sampleCount >= MAX_SAMPLES) {
        endingRecording   = true;
        endRecordingTime  = now;
      }
    }
    if (endingRecording && now - endRecordingTime >= END_DELAY) {
      stopRecording(); endingRecording = false; return;
    }
    if (now - lastSampleTime >= SAMPLE_PERIOD) {
      recordSample(now); lastSampleTime = now;
    }
  }
}

void startRecording() {
  isRecording       = true;
  recordStartTime   = millis();
  lastSampleTime    = recordStartTime;
  sampleCount       = 0;
  endingRecording   = false;
  inaResetAcc();
}

void stopRecording() {
  isRecording       = false;
  recordingComplete = true;
}

void recordSample(unsigned long ts) {
  if (sampleCount < MAX_SAMPLES) {
    recordedCurrents[sampleCount] = currentCurrent;
    recordedTimes[sampleCount]    = ts - recordStartTime;
    float charge_C = inaCharge_C();
    recordedMAh[sampleCount]      = charge_C / 3.6f;
    sampleCount++;
  }
}

void resetRecording() {
  sampleCount       = 0;
  isRecording       = false;
  recordingComplete = false;
  endingRecording   = false;
  max_current_mA    = 0;
  min_current_mA    = 0;
  currentMAh        = 0;
  currentViewPage   = 0;
  estMAh            = 0;
  estStartTime      = millis();
  estLastTime       = 0;
  // La descarga de bateria usa el acumulador de carga: no borrarlo
  if (dischState != DISCH_RUNNING) inaResetAcc();
}

// ============================================
// BATTERY UPDATE
// ============================================
// Porcentaje continuo 0-100% por interpolacion de la curva de una celda LiPo
int batPercentFromV(float v) {
  static const float vv[] = {3.00f, 3.30f, 3.50f, 3.65f, 3.80f, 3.95f, 4.10f, 4.20f};
  static const float pp[] = {0.0f,  5.0f,  15.0f, 35.0f, 55.0f, 80.0f, 95.0f, 100.0f};
  const int N = 8;
  if (v <= vv[0])     return 0;
  if (v >= vv[N - 1]) return 100;
  for (int i = 1; i < N; i++) {
    if (v < vv[i]) {
      float t = (v - vv[i - 1]) / (vv[i] - vv[i - 1]);
      float p = pp[i - 1] + t * (pp[i] - pp[i - 1]);
      return (int)(p + 0.5f);
    }
  }
  return 100;
}

void updateBattery() {
  // La bateria se mide con el ADS1115 (A3): sin el no hay dato (y leerlo colgaria)
  if (!adsPresent) { batteryVoltage = NAN; batteryPercent = 0; batteryBlink = true; return; }
  int16_t adc3  = ads.readADC_SingleEnded(3);
  batteryVoltage = (adc3 * 0.000125f) * 2.0f;

  batteryPercent = batPercentFromV(batteryVoltage);

  // Parpadea el icono cuando la bateria esta baja
  if (batteryPercent < 20 && millis() - lastBatteryBlink > 500) {
    batteryBlink = !batteryBlink;
    lastBatteryBlink = millis();
  } else if (batteryPercent >= 20) {
    batteryBlink = true;
  }
}

// ============================================
// SENSE-QC UPDATE
// ============================================
void updateSA() {
  if (testerStateSA != SA_TESTING) return;

  unsigned long elapsed = millis() - sa_testStart;

  // Leer valores actuales
  sa_current = inaCurrent_mA();
  sa_a0v     = adsPresent ? ads.readADC_SingleEnded(0) * 0.000125f : 0.0f;   // ADS ausente: no leer
  sa_a1v     = adsPresent ? ads.readADC_SingleEnded(1) * 0.000125f : 0.0f;

  bool pulse1 = digitalRead(PULSE1_PIN);
  bool pulse2 = digitalRead(PULSE2_PIN);

  // Acumular deteccion de pulsos durante SA_TEST_DURATION
  static bool p1_high_seen = false, p1_low_seen = false;
  static bool p2_high_seen = false, p2_low_seen = false;

  // Antes se reiniciaba solo si elapsed == 0 exacto, y a veces se arrastraban
  // los pulsos de la placa anterior (PASS falso en P1/P2)
  if (sa_pulseReset) { p1_high_seen = p1_low_seen = p2_high_seen = p2_low_seen = false; sa_pulseReset = false; }

  if (pulse1) p1_high_seen = true; else p1_low_seen = true;
  if (pulse2) p2_high_seen = true; else p2_low_seen = true;

  if (elapsed >= SA_TEST_DURATION) {
    // Evaluar
    float vRef  = SA_VOLT_REF;
    float vTol  = SA_VOLT_TOL;
    sa_a0Ok     = (sa_a0v >= vRef * (1.0f - vTol)) && (sa_a0v <= vRef * (1.0f + vTol));
    sa_a1Ok     = (sa_a1v >= vRef * (1.0f - vTol)) && (sa_a1v <= vRef * (1.0f + vTol));
    sa_currentOk= (sa_current >= SA_CURR_MIN) && (sa_current <= SA_CURR_MAX);
    sa_pulse1Ok = p1_high_seen && p1_low_seen;
    sa_pulse2Ok = p2_high_seen && p2_low_seen;

    sa_passed   = sa_a0Ok && sa_a1Ok && sa_currentOk && sa_pulse1Ok && sa_pulse2Ok;

    if (!sa_passed) {
      sa_failReason = "";
      if (!sa_currentOk) sa_failReason += "I ";
      if (!sa_a0Ok)      sa_failReason += "A0 ";
      if (!sa_a1Ok)      sa_failReason += "A1 ";
      if (!sa_pulse1Ok)  sa_failReason += "P1 ";
      if (!sa_pulse2Ok)  sa_failReason += "P2 ";
    }

    testerStateSA = SA_RESULT;
  }
}

// ============================================
// WEATHER-QC UPDATE
// ============================================
void updateWX() {
  if (testerStateWX != WX_TESTING) return;

  unsigned long elapsed = millis() - sa_testStart;

  wx_current  = inaCurrent_mA();
  wx_bme_temp = bme.readTemperature();
  wx_bme_hum  = bme.readHumidity();

  // SHT30 contra el BME280 de referencia (se lee aunque no haya respondido al
  // arrancar; si no responde, la libreria devuelve NAN)
  wx_sht_temp = sht30.readTemperature();
  wx_sht_hum  = sht30.readHumidity();

  bool shtValid = !isnan(wx_sht_temp) && !isnan(wx_sht_hum);

  if (elapsed >= 4000) { // 4s para estabilizar
    wx_currentOk  = (wx_current >= SA_CURR_MIN) && (wx_current <= SA_CURR_MAX);
    wx_shtOk      = shtValid;

    bool tempOk = false, humOk = false;
    if (shtValid && !isnan(wx_bme_temp)) {
      tempOk = fabs(wx_sht_temp - wx_bme_temp) <= WX_TEMP_TOL;
      humOk  = fabs(wx_sht_hum  - wx_bme_hum)  <= WX_HUM_TOL;
    }
    wx_thOk    = tempOk && humOk;
    wx_passed  = wx_currentOk && wx_shtOk && wx_thOk;

    if (!wx_passed) {
      wx_failReason = "";
      if (!wx_currentOk) wx_failReason += "I ";
      if (!wx_shtOk)     wx_failReason += "SHT-NA ";
      if (!tempOk)       wx_failReason += "T ";
      if (!humOk)        wx_failReason += "H ";
    }
    testerStateWX = WX_RESULT;
  }
}

// ============================================
// SOIL PARSER (DFM por Serial)
// Formato esperado: "H:xx.x,xx.x,...(12 valores);T:xx.x,...(13 valores)"
// Ajustar segun protocolo real del sensor DFM
// ============================================
void parseSoilData(String& line) {
  line.trim();
  if (line.length() < 5) return;

  // Intentar parsear CSV simple: primero 12 son humedad, siguientes 13 son temp
  // Ejemplo: "45.2,46.1,44.8,...,25.1,25.2,..."
  int start = 0;
  bool onTemp = false;
  int hCount = 0, tCount = 0;

  for (int i = 0; i <= (int)line.length(); i++) {
    if (i == (int)line.length() || line[i] == ',' || line[i] == ';') {
      String token = line.substring(start, i);
      token.trim();
      float val = token.toFloat();

      if (!onTemp && hCount < 12) {
        soil_hum[hCount++] = val;
        if (hCount == 12) onTemp = true;
      } else if (onTemp && tCount < 13) {
        soil_temp[tCount++] = val;
      }
      start = i + 1;
    }
    // ; tambien separa bloque humedad/temperatura
    if (i < (int)line.length() && line[i] == ';') onTemp = true;
  }

  if (hCount >= 6 || tCount >= 6) {
    soil_dataReady = true;
    lastSoilParse  = millis();
  }
}

// ============================================
// UART MONITOR UPDATE
// ============================================
void updateUART() {
  if (!uartInit) {
    Serial1.begin(115200, SERIAL_8N1, UART_RX_PIN, -1);
    uartInit = true;
  }

  // En el menu UART Monitor lo que llega se reenvia por el USB serie. Un LF
  // solo o un CR solo salen como CR+LF, asi se lee bien en cualquier terminal
  // (el LF de un CR solo sale antes del caracter siguiente).
  static bool prevCr = false;
  uint8_t fwd[64];
  size_t nf = 0;
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    if (currentState == MENU_UART) {
      if (nf >= sizeof(fwd) - 1) { serEchoBreak(); Serial.write(fwd, nf); nf = 0; }   // lugar para CR+LF
      if (c == '\n' && !prevCr)      fwd[nf++] = '\r';
      else if (c != '\n' && prevCr)  fwd[nf++] = '\n';
      fwd[nf++] = (uint8_t)c;
    }
    bool crlf = (c == '\n' && prevCr);                // el LF de un CR+LF: la linea ya cambio
    prevCr = (c == '\r');
    if (crlf) continue;
    if (c == '\n' || c == '\r') {
      // Nueva linea: mover buffer
      if (uartLineIndex < UART_BUF_LINES - 1) uartLineIndex++;
      else {
        // Scroll: mover lineas hacia arriba
        for (int i = 0; i < UART_BUF_LINES - 1; i++) {
          memcpy(uartLines[i], uartLines[i+1], UART_LINE_LEN);
        }
      }
      memset(uartLines[uartLineIndex], 0, UART_LINE_LEN);
    } else {
      int len = strlen(uartLines[uartLineIndex]);
      if (len < UART_LINE_LEN - 1) {
        uartLines[uartLineIndex][len] = c;
        uartLines[uartLineIndex][len+1] = 0;
      }
    }
  }
  if (nf) { serEchoBreak(); Serial.write(fwd, nf); }
}

// UART monitor (GP20) y USB serie: se leen siempre (pantalla y web). Por el
// USB serie llegan los comandos del menu y los datos de la sonda DFM
// (Soil-QC): una linea con 2 o mas ',' o ';' es de la sonda, el resto son
// comandos. Sirve con cualquier fin de linea (NL, CR o ambos).
// Dos clases de monitor serie:
//  - El del IDE manda la linea entera al pulsar Enter: se ve el eco "> 12".
//  - Las terminales que mandan cada tecla al pulsarla (PuTTY, Tera Term,
//    arduino-cli monitor, terminales web) no muestran lo que se escribe: el
//    equipo hace el eco tecla a tecla, borra con Backspace y espera el Enter.
//    Una linea es "tecla a tecla" si una vuelta del loop trae un solo caracter.
// Sin fin de linea, el comando se toma igual tras un rato sin datos: 300 ms
// (2 s si el monitor ya mando algun Enter); tecla a tecla, 1,5 s (5 s).
void updateSerialInputs() {
  updateUART();
  serEchoRedraw();                         // si el UART Monitor corto lo escrito, se vuelve a mostrar
  static unsigned long lastIn = 0;
  static bool prevCR = false;
  static uint8_t esc = 0;                  // 1 = llego ESC, 2 = dentro de "ESC [" (flechas, F1...)
  int n = Serial.available();
  bool single = (n == 1);                  // una sola tecla en esta vuelta
  if (n > 0) serLastRx = millis();
  while (n-- > 0) {
    int r = Serial.read();
    if (r < 0) break;
    char c = (char)r;
    lastIn = millis();
    if (esc == 1) {                        // secuencias de las teclas especiales: se ignoran
      esc = 0;
      if (c == '[' || c == 'O') { esc = 2; continue; }
    } else if (esc == 2) {                 // "ESC [ ... letra"
      if (c >= 0x40 && c <= 0x7E) esc = 0;
      continue;
    }
    if (c == 27) { esc = 1; continue; }
    if (c == '\r' || c == '\n') {
      // CR+LF cuenta una vez; un Enter solo (linea vacia) repite la pantalla
      bool take = soilBuffer.length() || c == '\r' || !prevCR;
      prevCR = (c == '\r');
      serSawEol = true;
      if (!take) continue;
      String line = soilBuffer;
      soilBuffer = "";
      if (serKeyMode) Serial.print("\r\n");      // termina la linea que se escribio
      serialLine(line);
      serKeyMode = false;
      continue;
    }
    prevCR = false;
    if (c == 8 || c == 127) {                    // tecla de borrar
      if (soilBuffer.length()) {
        soilBuffer = soilBuffer.substring(0, soilBuffer.length() - 1);
        if (serKeyMode) Serial.print("\b \b");
      }
      continue;
    }
    if ((uint8_t)c < 32 || soilBuffer.length() >= 512) continue;   // otros controles; tope sin fin de linea
    if (soilBuffer.length() == 0) serKeyMode = false;              // linea nueva
    soilBuffer += c;
    if (serKeyMode) Serial.print(c);                               // eco de cada tecla
    else if (single) { serKeyMode = true; Serial.print(soilBuffer); }
  }
  // Comando sin fin de linea (los datos de la sonda esperan su fin de linea)
  unsigned long wait = serKeyMode ? (serSawEol ? 5000UL : 1500UL) : (serSawEol ? 2000UL : 300UL);
  if (soilBuffer.length() && serSeparators(soilBuffer) < 2 && millis() - lastIn > wait) {
    String line = soilBuffer;
    soilBuffer = "";
    if (serKeyMode) Serial.print("\r\n");
    serialLine(line);
    serKeyMode = false;
  }
}

// Una linea completa del USB serie: dato de la sonda DFM o comando del menu
void serialLine(String line) {
  if (serSeparators(line) >= 2) { parseSoilData(line); return; }
  if (line.length() > 40) return;              // ni comando ni dato de la sonda: se ignora
  serialCommand(line);
}

// ============================================
// SDI-12 VIEWER / EDITOR
// ============================================

// Devuelve la direccion SDI-12 correspondiente al indice 0..61
char sdi12AddrAt(int i) {
  if (i < 10)  return '0' + i;          // 0-9
  if (i < 36)  return 'a' + (i - 10);   // a-z
  return 'A' + (i - 36);                // A-Z
}

// Indice 0..61 de una direccion (o -1 si invalida)
int sdi12IndexOf(char addr) {
  if (addr >= '0' && addr <= '9') return addr - '0';
  if (addr >= 'a' && addr <= 'z') return 10 + (addr - 'a');
  if (addr >= 'A' && addr <= 'Z') return 36 + (addr - 'A');
  return -1;
}

// Inicia la interfaz SDI-12: TX como salida en reposo (marca), RX como entrada.
// Mantener TX en marca (alto) deja el bus libre para que el sensor responda.
void sdi12Begin() {
  pinMode(SDI12_TX_PIN, OUTPUT);
  digitalWrite(SDI12_TX_PIN, SDI12_TX_MARK);   // reposo
  pinMode(SDI12_RX_PIN, INPUT);
  sdi12Active = true;
}

// Libera los pines (vuelven a entrada) para Pulse1/Pulse2.
void exitSDI12() {
  sdi12Active = false;
  pinMode(SDI12_TX_PIN, INPUT);
  pinMode(SDI12_RX_PIN, INPUT);
}

// El bus SDI-12 tiene tomados GP6/GP7 (tarea de la web o pantalla en el menu
// SDI-12 despues de usar el bus)
bool gp67BusySdi() {
  return sdi12Active || wJob.type != WJOB_NONE;
}

// Devuelve GP6/GP7 a Pulse1/Pulse2 si ni la web ni la pantalla siguen
// usando el bus SDI-12
void sdi12ReleaseIfIdle() {
  if (!sdi12Active) return;
  if (wJob.type != WJOB_NONE || currentState == MENU_SDI12) return;
  exitSDI12();
}

// GP6/GP7 como entradas para Sense-QC (antes los pudo usar el SDI-12)
void pinsToTestInputs() {
  pinMode(PULSE1_PIN, INPUT);
  pinMode(PULSE2_PIN, INPUT);
}

// Envia un caracter por TX en formato SDI-12: 1 start, 7 datos LSB primero,
// 1 paridad par, 1 stop. 1200 baud. Interrupciones off para timing preciso.
void sdi12SendChar(uint8_t ch) {
  noInterrupts();
  digitalWrite(SDI12_TX_PIN, SDI12_TX_SPACE);          // start bit
  delayMicroseconds(SDI12_BIT_US);
  uint8_t parity = 0;
  for (int i = 0; i < 7; i++) {
    uint8_t bit = (ch >> i) & 0x01;
    parity ^= bit;
    digitalWrite(SDI12_TX_PIN, bit ? SDI12_TX_MARK : SDI12_TX_SPACE);
    delayMicroseconds(SDI12_BIT_US);
  }
  digitalWrite(SDI12_TX_PIN, parity ? SDI12_TX_MARK : SDI12_TX_SPACE);  // paridad par
  delayMicroseconds(SDI12_BIT_US);
  digitalWrite(SDI12_TX_PIN, SDI12_TX_MARK);           // stop bit
  delayMicroseconds(SDI12_BIT_US);
  interrupts();
}

// Secuencia SDI-12: break (espacio >=12ms) + marca (>=8.33ms) + comando.
void sdi12SendBreakAndCommand(const String& cmd) {
  pinMode(SDI12_TX_PIN, OUTPUT);
  digitalWrite(SDI12_TX_PIN, SDI12_TX_SPACE);   // break
  delay(13);
  digitalWrite(SDI12_TX_PIN, SDI12_TX_MARK);    // marca de arranque
  delay(9);
  for (int i = 0; i < (int)cmd.length(); i++) sdi12SendChar((uint8_t)cmd.charAt(i));
  digitalWrite(SDI12_TX_PIN, SDI12_TX_MARK);    // reposo -> libera el bus
}

// Lee un caracter de RX (7 bits). Devuelve -1 si no llega start antes del timeout.
int sdi12ReadChar(unsigned long timeoutMs) {
  unsigned long t0 = millis();
  while (digitalRead(SDI12_RX_PIN) == SDI12_RX_MARK) {   // esperar start bit
    if (millis() - t0 >= timeoutMs) return -1;
  }
  noInterrupts();
  delayMicroseconds(SDI12_BIT_US + SDI12_HALF_US);       // centro del bit 0
  uint8_t c = 0;
  for (int i = 0; i < 7; i++) {
    if (digitalRead(SDI12_RX_PIN) == SDI12_RX_MARK) c |= (1 << i);  // marca = 1
    delayMicroseconds(SDI12_BIT_US);
  }
  delayMicroseconds(SDI12_BIT_US);   // saltar paridad y terminar en el stop
  interrupts();
  return c & 0x7F;
}

// Envia un comando SDI-12 y devuelve la respuesta (sin CR/LF), o "" si timeout.
String sdi12Command(const String& cmd, uint16_t waitMs) {
  sdi12SendBreakAndCommand(cmd);
  String resp = "";
  unsigned long t0 = millis();
  while (millis() - t0 < waitMs) {
    unsigned long remaining = waitMs - (millis() - t0);
    int ch = sdi12ReadChar(remaining);
    if (ch < 0) break;                 // timeout
    if (ch == '\n') break;             // fin de respuesta
    if (ch == '\r') continue;          // ignorar CR
    if (ch >= ' ' && ch < 127) resp += (char)ch;
    if (resp.length() >= 80) break;    // proteccion (respuesta SDI-12 max ~75)
  }
  resp.trim();
  return resp;
}

// Comprueba si hay un sensor en una direccion (comando "a!")
bool sdi12Probe(char addr) {
  String cmd = String(addr) + "!";
  String r = sdi12Command(cmd, 120);
  return (r.length() > 0 && r.charAt(0) == addr);
}

// Esta la direccion en la lista de sensores conectados (segun el ultimo escaneo)?
bool sdi12AddrUsed(char addr) {
  for (int i = 0; i < sdi12Count; i++) if (sdi12Found[i] == addr) return true;
  return false;
}

// Siguiente indice de direccion LIBRE (no usada) en el sentido dir (+1/-1)
int sdi12NextFreeIndex(int from, int dir) {
  int idx = from;
  for (int k = 0; k < SDI12_NUM_ADDR; k++) {
    idx += dir;
    while (idx < 0)               idx += SDI12_NUM_ADDR;
    while (idx >= SDI12_NUM_ADDR) idx -= SDI12_NUM_ADDR;
    if (!sdi12AddrUsed(sdi12AddrAt(idx))) return idx;
  }
  return from;  // todas usadas (no deberia ocurrir)
}

// Un paso del escaneo incremental (una direccion por llamada)
void sdi12DoScanStep() {
  if (sdi12ScanIndex >= SDI12_NUM_ADDR) {
    sdi12State    = SDI12_LIST;
    sdi12Sel      = 0;
    sdi12TopIndex = 0;
    return;
  }
  char addr = sdi12AddrAt(sdi12ScanIndex);
  if (sdi12Probe(addr) && sdi12Count < SDI12_NUM_ADDR) {
    sdi12Found[sdi12Count++] = addr;
  }
  sdi12ScanIndex++;
  if (sdi12ScanIndex >= SDI12_NUM_ADDR) {
    sdi12State    = SDI12_LIST;
    sdi12Sel      = 0;
    sdi12TopIndex = 0;
  }
}

// Parsea los valores de una respuesta D ("a+1.2-3.4+5...") separados por + o -.
// Los agrega a sdi12Values y devuelve cuantos agrego.
int sdi12ParseValues(const String& dr) {
  if (dr.length() <= 1) return 0;
  int added = 0;
  String body = dr.substring(1);   // quitar la direccion inicial
  String num = "";
  for (int i = 0; i < (int)body.length(); i++) {
    char c = body.charAt(i);
    if ((c == '+' || c == '-') && num.length() > 0) {
      if (sdi12NumValues < SDI12_MAX_VALUES) { sdi12Values[sdi12NumValues++] = num.toFloat(); added++; }
      num = ""; num += c;
    } else {
      num += c;
    }
  }
  if (num.length() > 0 && sdi12NumValues < SDI12_MAX_VALUES) {
    sdi12Values[sdi12NumValues++] = num.toFloat(); added++;
  }
  return added;
}

// Mide un sensor y lee TODOS sus valores (aD0!..aD9!).
// concurrent=true  -> usa aC! (cuenta hasta 2 digitos; fallback a aM!)
// concurrent=false -> fuerza aM! (algunos sensores dan mas valores asi)
void sdi12DoMeasure(char addr, bool concurrent) {
  sdi12IdStr     = "";
  sdi12InfoCount = 0;
  sdi12WaitSec   = 0;
  sdi12NumValues = 0;
  for (int i = 0; i < SDI12_MAX_VALUES; i++) sdi12Values[i] = 0;

  // Identificacion
  String idr = sdi12Command(String(addr) + "I!", 400);
  if (idr.length() > 1) sdi12IdStr = idr.substring(1);

  // Comando de medicion segun el modo pedido
  int   waitSec = 0;
  bool  usedC   = false;
  String mr;
  if (concurrent) {
    mr = sdi12Command(String(addr) + "C!", 400);          // "atttnn"
    if (mr.length() >= 6 && mr.charAt(0) == addr) usedC = true;
    else mr = sdi12Command(String(addr) + "M!", 400);     // fallback si no hay aC!
  } else {
    mr = sdi12Command(String(addr) + "M!", 400);          // "atttn"
  }
  sdi12MeasMode = usedC ? 'C' : 'M';
  if (mr.length() >= 5 && mr.charAt(0) == addr) waitSec = mr.substring(1, 4).toInt();
  sdi12WaitSec = waitSec;

  // Esperar a que el sensor complete la medicion (tiempo indicado, acotado)
  unsigned long limit = (unsigned long)waitSec * 1000UL;
  if (limit > 9000UL) limit = 9000UL;
  // Mientras espera, la web sigue respondiendo (sus tareas SDI-12 esperan)
  unsigned long tw = millis();
  while (millis() - tw < limit + 150) {
    if (wifiOn) webServer.handleClient();
    delay(2);
  }

  // Leer aD0!..aD9! acumulando hasta que no haya mas datos (sin cortar por cantidad)
  for (int d = 0; d <= 9; d++) {
    String dr = sdi12Command(String(addr) + "D" + String(d) + "!", 900);
    if (dr.length() <= 1 || dr.charAt(0) != addr) break;   // sin mas datos
    int added = sdi12ParseValues(dr);
    if (added == 0) break;
    if (sdi12NumValues >= SDI12_MAX_VALUES) break;
  }
  sdi12BuildInfoRows();
}

// Arma las filas de identificacion a partir de la respuesta de aI!.
// Formato SDI-12: ll cccccccc mmmmmm vvv xxx..  (sin la direccion)
//   ll = version SDI-12, c = fabricante, m = modelo, v = version, x = serie/extra
void sdi12BuildInfoRows() {
  sdi12InfoCount = 0;
  const String& s = sdi12IdStr;
  if (s.length() == 0) return;
  String ver = s.substring(0, 2);   ver.trim();
  String fab = s.substring(2, 10);  fab.trim();
  String mod = s.substring(10, 16); mod.trim();
  String sv  = s.substring(16, 19); sv.trim();
  String sn  = s.substring(19);     sn.trim();
  if (fab.length() > 0) sdi12InfoRow[sdi12InfoCount++] = "Fab: " + fab;
  if (mod.length() > 0) {
    String m = "Mod: " + mod;
    if (sv.length() > 0) m += " v" + sv;
    sdi12InfoRow[sdi12InfoCount++] = m;
  }
  if (sn.length() > 0) sdi12InfoRow[sdi12InfoCount++] = "SN: " + sn;
  if (ver.length() == 2) {
    String v = "SDI-12 v";
    v += ver.charAt(0); v += '.'; v += ver.charAt(1);
    sdi12InfoRow[sdi12InfoCount++] = v;
  }
}

// Filas de la vista: identificacion + 1 fila de resumen + valores
int sdi12ViewRows() {
  return sdi12InfoCount + 1 + sdi12NumValues;
}

void sdi12ViewRow(int idx, char* out, size_t n) {
  if (idx < sdi12InfoCount) {
    snprintf(out, n, "%s", sdi12InfoRow[idx].c_str());
  } else if (idx == sdi12InfoCount) {
    snprintf(out, n, "Datos a%c!: %d val %ds", sdi12MeasMode, sdi12NumValues, sdi12WaitSec);
  } else {
    snprintf(out, n, "- %.2f", sdi12Values[idx - sdi12InfoCount - 1]);
  }
}

// Cambia el ID del sensor 'oldAddr' a 'newAddr' (multi-sensor) y verifica.
// Funciona con varios sensores en el bus: el comando aAb! va dirigido a oldAddr.
void sdi12DoChangeId(char oldAddr, char newAddr) {
  sdi12ChgOk  = false;
  sdi12ChgMsg = "";

  if (oldAddr == newAddr) {
    sdi12ChgOk  = true;
    sdi12ChgMsg = String("Ya era ") + newAddr;
    return;
  }

  // 1) El sensor origen debe seguir respondiendo
  if (!sdi12Probe(oldAddr)) {
    sdi12ChgMsg = String("Sin sensor en ") + oldAddr;
    return;
  }

  // 2) El destino debe estar libre (ningun otro sensor en esa direccion)
  if (sdi12Probe(newAddr)) {
    sdi12ChgMsg = String(newAddr) + " ya en uso";
    return;
  }

  // 3) Cambiar direccion: comando "aAb!" -> responde "b"
  String cr = sdi12Command(String(oldAddr) + "A" + String(newAddr) + "!", 400);

  // 4) Verificar: la nueva responde y la vieja ya no
  bool newOk   = sdi12Probe(newAddr);
  bool oldGone = !sdi12Probe(oldAddr);

  if (newOk && oldGone) {
    sdi12ChgOk  = true;
    sdi12ChgMsg = String(oldAddr) + " -> " + String(newAddr);
  } else if (newOk) {
    sdi12ChgOk  = true;   // la nueva responde (la vieja puede tardar en liberarse)
    sdi12ChgMsg = String("OK en ") + newAddr;
  } else {
    sdi12ChgOk  = false;
    sdi12ChgMsg = "No se pudo escribir";
  }
  (void)cr;
}

// Maquina de estados del modulo SDI-12 (llamada desde loop)
void updateSDI12() {
  // La web o Sense-QC estan usando GP6/GP7: esperar (Weather-QC no los usa)
  if (wJob.type != WJOB_NONE || sdi12PinsBusy()) return;
  bool op = sdi12State == SDI12_SCANNING || sdi12State == SDI12_CHANGING ||
            (sdi12State == SDI12_SENSOR && sdi12NeedMeasure);
  if (op && !sdi12Active) sdi12Begin();   // el bus toma GP6/GP7 recien al usarlo
  switch (sdi12State) {
    case SDI12_SCANNING:
      sdi12DoScanStep();
      break;
    case SDI12_SENSOR:
      if (sdi12NeedMeasure) {
        sdi12ShowBusy(sdi12UseConcurrent ? "Midiendo aC!..." : "Midiendo aM!...");
        sdi12DoMeasure(sdi12CurAddr, sdi12UseConcurrent);
        sdi12DataScroll  = 0;
        sdi12NeedMeasure = false;
      }
      break;
    case SDI12_CHANGING:
      sdi12ShowBusy("Cambiando ID...");
      sdi12DoChangeId(sdi12ChgSrc, sdi12AddrAt(sdi12NewIdIndex));
      sdi12State = SDI12_CHGRESULT;
      break;
    default:
      break;
  }
}

// ============================================
// BATTERY DISCHARGE UPDATE
// ============================================
void updateDischarge() {
  if (dischState != DISCH_RUNNING) return;

  unsigned long now     = millis();
  disch_voltage         = inaBusVoltage_V();
  disch_current         = inaCurrent_mA();
  disch_duration        = now - disch_startTime;

  if (disch_current > disch_peakCurrent) disch_peakCurrent = disch_current;

  if (now - disch_lastSample >= 1000) {
    float charge_C = inaCharge_C();
    disch_mAh      = charge_C / 3.6f;
    disch_mWh      = disch_mAh * disch_voltage;
    disch_lastSample = now;
  }

  // Parar si voltaje muy bajo (3.0V) o corriente supera limite
  if (disch_voltage < 3.0f || disch_current > DISCH_CURR_LIMIT) {
    disch_healthy = (disch_voltage >= 3.0f);
    dischState    = DISCH_DONE;
  }
}

// ============================================
// DISPLAY
// ============================================
void updateDisplay() {
  if (!oledPresent) return;
  u8g2.clearBuffer();
  if (otaPantallaActiva()) {     // actualizacion por WiFi: tapa cualquier menu
    drawOtaView();
    oledSend();
    return;
  }
  switch (currentState) {
    case MENU_MAIN:              drawMainMenu();         break;
    case MENU_CURRENT_VIEW:      drawCurrentView();      break;
    case MENU_GRAPH_VIEW:        drawGraphView();        break;
    case MENU_TABLE_VIEW:        drawTableView();        break;
    case MENU_TESTER_SA:         drawSenseQC();          break;
    case MENU_TESTER_WEATHER:    drawWeatherQC();        break;
    case MENU_TESTER_SOIL:       drawSoilQC();           break;
    case MENU_RAW_DATA:          drawRawDataView();      break;
    case MENU_TEMP_HUM:          drawTempHumView();      break;
    case MENU_UART:              drawUARTView();         break;
    case MENU_SDI12:             drawSDI12View();        break;
    case MENU_BATTERY_DISCHARGE: drawBatteryDischarge(); break;
    case MENU_CONFIG:            drawConfigView();       break;
    case MENU_PINOUT:            drawPinoutView();       break;
    case MENU_WIFI:              drawWifiView();         break;
  }
  oledSend();                    // solo lo que cambio
}

// -------- HELPERS UI --------
void drawBatteryIcon(int x, int y, int percent) {
  u8g2.drawFrame(x, y, 12, 6);
  u8g2.drawBox(x + 12, y + 1, 2, 4);
  int fw = (percent * 10) / 100;
  if (fw > 0) u8g2.drawBox(x + 1, y + 1, fw, 4);
  char buf[5];
  sprintf(buf, "%d%%", percent);
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(x + 16, y + 5, buf);
}

void drawScrollBar(int x, int y, int h, int cur, int total) {
  u8g2.drawFrame(x, y, 3, h);
  if (total <= 1) return;
  int barH = max(4, (h * MENU_VISIBLE) / total);
  if (barH > h - 2) barH = h - 2;
  int barY = y + 1 + ((h - 2 - barH) * cur) / (total - 1);
  u8g2.drawBox(x + 1, barY, 1, barH);
}

// -------- MENU PRINCIPAL --------
void drawMainMenu() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(5, 10, "QC LemBot");
  if (batteryBlink && adsPresent) drawBatteryIcon(92, 2, batteryPercent);   // sin ADS no hay dato
  u8g2.drawLine(0, 12, 128, 12);

  const char* menuTexts[] = {
    "1: Corriente",
    "2: Sense-QC",
    "3: Weather-QC",
    "4: Soil-QC",
    "5: Datos RAW",
    "6: Temp & Hum",
    "7: UART Monitor",
    "8: SDI-12",
    "9: Descarga Bat",
    "10: Config",
    "11: Pinout",
    "12: WiFi"
  };

  u8g2.setFont(u8g2_font_7x13_tf);
  for (int i = 0; i < MENU_VISIBLE && (i + menuTopIndex) < menuItems; i++) {
    int idx  = i + menuTopIndex;
    int yPos = 24 + (i * 11);
    if (idx == menuSelection) u8g2.drawStr(3, yPos, ">");
    u8g2.drawStr(12, yPos, menuTexts[idx]);
  }

  drawScrollBar(122, 14, 48, menuSelection, menuItems);

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(5, 63, "Gira:Nav  OK:Sel");
  if (wifiOn) u8g2.drawStr(100, 63, "WiFi");
}

// Dibuja una fila grande de la vista de corriente: numero grande + etiqueta.
// El numero se alinea a la izquierda y la etiqueta se coloca justo despues
// (medida con getStrWidth) para que nunca se solapen.
void drawCurRow(int y, bool valid, const char* fmt, float val, const char* label) {
  char b[16];
  if (valid) {
    u8g2.setFont(u8g2_font_oldwizard_tn);
    sprintf(b, fmt, val);
  } else {
    strcpy(b, "--");
    u8g2.setFont(u8g2_font_ncenB12_tr);
  }
  u8g2.drawStr(2, y, b);
  int nw = u8g2.getStrWidth(b);
  u8g2.setFont(u8g2_font_ncenB12_tr);
  u8g2.drawStr(2 + nw + 3, y, label);
}

// -------- VISTA CORRIENTE (2 paginas) --------
void drawCurrentView() {
  if (inaFailed) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 22, "INA228 no responde");
    u8g2.drawStr(5, 36, "Revise el I2C:");
    u8g2.drawStr(5, 48, "SDA GP8, SCL GP9");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(2, 63, "BK>menu");
    return;
  }
  float median = 0, avg = 0;
  bool  statsOk = false;
  computeCurrentStats(median, avg, statsOk);

  // Baselines de las 4 filas grandes (dejan libre la fila inferior y=63)
  const int Y1 = 12, Y2 = 27, Y3 = 42, Y4 = 57;

  if (currentViewPage == 0) {
    // Pagina 1: corriente actual / mediana / maxima / minima>0
    drawCurRow(Y1, true,                       "%.3f", currentCurrent, "mA");
    drawCurRow(Y2, statsOk,                     "%.2f", median,         "med");
    drawCurRow(Y3, (max_current_mA > 0.0f),     "%.2f", max_current_mA, "max");
    drawCurRow(Y4, (min_current_mA > 0.0f),     "%.3f", min_current_mA, "min");
  } else {
    // Pagina 2: voltaje / mAh / promedio / estimado de uso
    drawCurRow(Y1, true,    "%.3f", currentVoltage, "V");
    drawCurRow(Y2, true,    "%.2f", estMAh,         "mAh");
    drawCurRow(Y3, statsOk, "%.2f", avg,            "prom");

    // Estimado de tiempo de uso (capacidad EEPROM / consumo medido)
    unsigned long el = millis() - estStartTime;
    bool  estValid   = false;
    float estTotalH  = 0;
    if (estMAh > 0.002f && el > 5000) {
      float hoursElapsed = el / 3600000.0f;
      float rate = estMAh / hoursElapsed;         // mAh por hora
      if (rate > 0.0001f) { estTotalH = BAT_CAPACITY_MAH / rate; estValid = true; }
    }
    if (!estValid) {
      drawCurRow(Y4, false, "%.0f", 0.0f, "uso");
    } else if (estTotalH < 100.0f) {
      drawCurRow(Y4, true, "%.1f", estTotalH,        "h uso");
    } else {
      drawCurRow(Y4, true, "%.0f", estTotalH / 24.0f, "d uso");
    }
  }

  // -------- Fila inferior: navegacion (izq) + estado (der) --------
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(2, 63, currentViewPage == 0 ? "OK>pag2 BK>menu" : "OK>graf BK>pag1");

  char sb[12];
  if (dischState == DISCH_RUNNING) {
    u8g2.drawStr(104, 63, "PAUSA");        // descarga de bateria en curso
  } else if (currentCurrent > OC_THRESHOLD) {
    u8g2.drawStr(102, 63, "!!OC");
  } else if (isRecording) {
    if (endingRecording) {
      unsigned long rem = (END_DELAY > (millis() - endRecordingTime)) ? END_DELAY - (millis() - endRecordingTime) : 0;
      sprintf(sb, "fin%lus", rem / 1000);
      u8g2.drawStr(98, 63, sb);
    } else {
      u8g2.drawStr(104, 63, "REC");
      u8g2.drawDisc(101, 61, 1);
    }
  } else if (recordingComplete) {
    sprintf(sb, "%dsmp", sampleCount);
    u8g2.drawStr(100, 63, sb);
  }
}

// -------- GRAFICO --------
void drawGraphView() {
  if (sampleCount < 2) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(20, 35, "Sin datos aun");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Tabla  Enc:Menu");
    return;
  }

  float maxVal = recordedCurrents[0], minVal = recordedCurrents[0], sum = 0;
  for (int i = 0; i < sampleCount; i++) {
    if (recordedCurrents[i] > maxVal) maxVal = recordedCurrents[i];
    if (recordedCurrents[i] < minVal) minVal = recordedCurrents[i];
    sum += recordedCurrents[i];
  }
  float mean  = sum / sampleCount;
  float range = maxVal - minVal;
  if (range < 0.1f) range = 0.1f;

  // Nivel sostenido (tiempo acumulado por bin)
  const int BINS = 40;
  int binTime[BINS] = {0};
  float binSize = range / BINS;
  if (binSize < 0.01f) binSize = 0.01f;
  int curBin = -1, curCons = 0;
  for (int i = 0; i < sampleCount; i++) {
    int b = constrain((int)((recordedCurrents[i] - minVal) / binSize), 0, BINS-1);
    if (b == curBin) curCons++; else { if (curBin >= 0) binTime[curBin] += curCons; curBin = b; curCons = 1; }
  }
  if (curBin >= 0) binTime[curBin] += curCons;
  int maxBT = 0, sustBin = 0;
  for (int i = 0; i < BINS; i++) if (binTime[i] > maxBT) { maxBT = binTime[i]; sustBin = i; }
  float sustained = minVal + (sustBin * binSize) + (binSize / 2);

  int gH = 50, gY = 58, gX = 25, gW = 100;
  u8g2.drawFrame(gX, gY - gH, gW, gH);

  for (int i = 1; i < sampleCount; i++) {
    // Dentro del marco (x 26..123, y 9..56): antes el minimo caia en y=58,
    // fuera del marco y encima del pie
    int x1 = gX + 1 + ((i-1) * (gW - 3) / (sampleCount-1));
    int y1 = gY - 2 - (int)((recordedCurrents[i-1] - minVal) * (gH - 3) / range);
    int x2 = gX + 1 + (i   * (gW - 3) / (sampleCount-1));
    int y2 = gY - 2 - (int)((recordedCurrents[i]   - minVal) * (gH - 3) / range);
    u8g2.drawLine(x1, y1, x2, y2);
  }

  int meanY = gY - 2 - (int)((mean      - minVal) * (gH - 3) / range);
  int sustY = gY - 2 - (int)((sustained - minVal) * (gH - 3) / range);
  for (int x = gX; x < gX + gW; x += 3) u8g2.drawPixel(x, meanY);
  for (int x = gX; x < gX + gW; x += 5) { u8g2.drawPixel(x, sustY); u8g2.drawPixel(x+1, sustY); }

  char buf[12];
  u8g2.setFont(u8g2_font_4x6_tf);
  sprintf(buf, "%.1f", maxVal); u8g2.drawStr(1, 10, buf);
  sprintf(buf, "%.1f", minVal); u8g2.drawStr(1, 58, buf);
  sprintf(buf, "M%.1f", mean);  u8g2.drawStr(96, 63, buf);
  sprintf(buf, "S%.0f", sustained); u8g2.drawStr(62, 63, buf);
  sprintf(buf, "%d", sampleCount); u8g2.drawStr(2, 63, buf);
}

// -------- TABLA --------
void drawTableView() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(35, 8, "TABLA");

  if (sampleCount == 0) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(20, 35, "Sin datos");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "BACK:Reset  Enc:Menu");
    return;
  }

  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(2, 18, "Ts     mA    mAh");
  u8g2.drawLine(0, 20, 128, 20);

  for (int i = 0; i < 4 && (i + tableScrollOffset) < sampleCount; i++) {   // 4 filas: la 5a chocaba con el pie
    int idx = i + tableScrollOffset;
    char buf[30];
    sprintf(buf, "%4.1f %6.1f %5.2f",
      recordedTimes[idx] / 1000.0f,
      recordedCurrents[idx],
      recordedMAh[idx]);
    u8g2.drawStr(2, 30 + (i * 8), buf);
  }

  char buf[16];
  sprintf(buf, "%d/%d", tableScrollOffset + 1, sampleCount);
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(90, 63, buf);
  u8g2.drawStr(2, 63, "BACK:Reset");
}

// -------- SENSE-QC --------
void drawSenseQC() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(25, 8, "SENSE-QC");
  u8g2.drawLine(0, 10, 128, 10);

  if (testerStateSA == SA_IDLE) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 28, "Conectar placa hija");
    u8g2.drawStr(5, 42, inaFailed ? "INA228 no responde" : anyTestRunning() ? "Otra prueba en curso" : gp67BusySdi() ? "Bus SDI-12 en uso" : "y presionar OK");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Iniciar  Enc:Menu");
    return;
  }

  if (testerStateSA == SA_TESTING) {
    unsigned long elapsed = millis() - sa_testStart;
    float prog = (float)elapsed / SA_TEST_DURATION * 100.0f;
    u8g2.setFont(u8g2_font_6x10_tf);

    char buf[24];
    sprintf(buf, "I: %.1f mA", inaCurrent_mA());
    u8g2.drawStr(5, 24, buf);
    sprintf(buf, "A0:%.3fV A1:%.3fV", sa_a0v, sa_a1v);
    u8g2.drawStr(5, 36, buf);
    sprintf(buf, "P1:%s P2:%s", digitalRead(PULSE1_PIN)?"H":"L", digitalRead(PULSE2_PIN)?"H":"L");
    u8g2.drawStr(5, 48, buf);

    // Barra de progreso
    int bw = (int)(prog * 100 / 100);
    u8g2.drawFrame(5, 54, 100, 6);
    u8g2.drawBox(5, 54, bw, 6);
    return;
  }

  // SA_RESULT
  u8g2.setFont(u8g2_font_7x13_tf);
  if (sa_passed) {
    u8g2.drawStr(30, 30, "** PASS **");
  } else {
    u8g2.drawStr(20, 24, "*** FAIL ***");
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(5, 38, "Fallo:");
    u8g2.drawStr(5, 48, sa_failReason.c_str());
  }

  u8g2.setFont(u8g2_font_4x6_tf);
  char buf[40];
  sprintf(buf, "I:%s A0:%s A1:%s P1:%s P2:%s",
    sa_currentOk?"OK":"X",
    sa_a0Ok?"OK":"X",
    sa_a1Ok?"OK":"X",
    sa_pulse1Ok?"OK":"X",
    sa_pulse2Ok?"OK":"X");
  u8g2.drawStr(2, 56, buf);

  u8g2.drawStr(0, 63, "OK:Reiniciar  Enc:Menu");
}

// -------- WEATHER-QC --------
void drawWeatherQC() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(20, 8, "WEATHER-QC");
  u8g2.drawLine(0, 10, 128, 10);

  if (testerStateWX == WX_IDLE) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 28, "Conectar placa hija");
    u8g2.drawStr(5, 42, inaFailed ? "INA228 no responde" : anyTestRunning() ? "Otra prueba en curso" : "y presionar OK");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Iniciar  Enc:Menu");
    return;
  }

  if (testerStateWX == WX_TESTING) {
    unsigned long elapsed = millis() - sa_testStart;
    u8g2.setFont(u8g2_font_6x10_tf);
    char buf[28];
    sprintf(buf, "I: %.1f mA", wx_current);
    u8g2.drawStr(5, 24, buf);
    sprintf(buf, "BME T:%.1f H:%.0f%%", wx_bme_temp, wx_bme_hum);
    u8g2.drawStr(5, 36, buf);
    sprintf(buf, "SHT T:%.1f H:%.0f%%", wx_sht_temp, wx_sht_hum);
    u8g2.drawStr(5, 48, buf);

    int bw = constrain((int)(elapsed / 40), 0, 100);
    u8g2.drawFrame(5, 54, 100, 6);
    u8g2.drawBox(5, 54, bw, 6);
    return;
  }

  // WX_RESULT
  u8g2.setFont(u8g2_font_7x13_tf);
  if (wx_passed) {
    u8g2.drawStr(30, 28, "** PASS **");
  } else {
    u8g2.drawStr(20, 22, "*** FAIL ***");
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(5, 36, wx_failReason.c_str());
  }

  u8g2.setFont(u8g2_font_5x7_tf);
  char buf[28];
  sprintf(buf, "T:%.1f>%.1f H:%.0f>%.0f",
    wx_bme_temp, wx_sht_temp, wx_bme_hum, wx_sht_hum);
  u8g2.drawStr(2, 52, buf);

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(0, 63, "OK:Reiniciar  Enc:Menu");
}

// -------- SOIL-QC --------
void drawSoilQC() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(25, 8, "SOIL-QC");
  u8g2.drawLine(0, 10, 128, 10);

  if (!soil_dataReady) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 30, "Esperando DFM...");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(5, 42, "Conectar sonda DFM");
    u8g2.drawStr(5, 50, "Serial 115200 baud");
    u8g2.drawStr(0, 63, "Enc:Menu");
    return;
  }

  u8g2.setFont(u8g2_font_5x7_tf);

  // Mostrar medias
  float hum_sum = 0, temp_sum = 0;
  for (int i = 0; i < 12; i++) hum_sum  += soil_hum[i];
  for (int i = 0; i < 13; i++) temp_sum += soil_temp[i];
  float hum_avg  = hum_sum  / 12.0f;
  float temp_avg = temp_sum / 13.0f;

  char buf[28];
  sprintf(buf, "Hum prom: %.1f%%", hum_avg);
  u8g2.drawStr(5, 22, buf);
  sprintf(buf, "Temp prom: %.1fC", temp_avg);
  u8g2.drawStr(5, 31, buf);

  // Mostrar rango
  float hmin = soil_hum[0], hmax = soil_hum[0];
  float tmin = soil_temp[0], tmax = soil_temp[0];
  for (int i = 1; i < 12; i++) { if (soil_hum[i]<hmin) hmin=soil_hum[i]; if (soil_hum[i]>hmax) hmax=soil_hum[i]; }
  for (int i = 1; i < 13; i++) { if (soil_temp[i]<tmin) tmin=soil_temp[i]; if (soil_temp[i]>tmax) tmax=soil_temp[i]; }

  sprintf(buf, "H:[%.1f-%.1f]%%", hmin, hmax);
  u8g2.drawStr(5, 40, buf);
  sprintf(buf, "T:[%.1f-%.1f]C", tmin, tmax);
  u8g2.drawStr(5, 49, buf);

  // Tiempo desde ultimo dato
  unsigned long age = (millis() - lastSoilParse) / 1000;
  sprintf(buf, "Hace %lus", age);
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(80, 63, buf);
  u8g2.drawStr(0, 63, "Enc:Menu");
}

// -------- RAW DATA --------
void drawRawDataView() {
  char buf[32];
  u8g2.setFont(u8g2_font_ncenB08_tr);
  sprintf(buf, "RAW [%d/%d]", rawDataPage + 1, RAW_PAGES);
  u8g2.drawStr(20, 8, buf);
  u8g2.drawLine(0, 10, 128, 10);
  u8g2.setFont(u8g2_font_5x7_tf);

  switch (rawDataPage) {
    case 0: {
      u8g2.drawStr(35, 18, "INA228");
      // Filas 1 px mas arriba: la ultima (y=59) se encimaba con el pie
      sprintf(buf, "I:  %.3f mA",  currentCurrent);  u8g2.drawStr(2, 26, buf);
      sprintf(buf, "Imax:%.3f mA", max_current_mA);  u8g2.drawStr(2, 34, buf);
      float s = 0; for(int i=0;i<sampleCount;i++) s+=recordedCurrents[i];
      ina_avgCurrent = sampleCount > 0 ? s/sampleCount : currentCurrent;
      sprintf(buf, "Iavg:%.3f mA", ina_avgCurrent);  u8g2.drawStr(2, 42, buf);
      sprintf(buf, "V:  %.4f V",   currentVoltage);   u8g2.drawStr(2, 50, buf);
      float pw = currentCurrent * currentVoltage;     // mA x V = mW (antes se dividia por 1000: daba W)
      sprintf(buf, "P:%.2fmW mAh:%.2f", pw, currentMAh); u8g2.drawStr(2, 58, buf);
      break;
    }
    case 1: {
      u8g2.drawStr(28, 18, "ADS1115");
      if (!adsPresent) u8g2.drawStr(2, 36, "No detectado");     // leerlo colgaria
      else for (int ch = 0; ch < 4; ch++) {
        float v = ads.readADC_SingleEnded(ch) * 0.000125f;
        // A3 es la bateria (divisor 2:1); antes se mostraba en y=63, encima del pie
        if (ch == 3) snprintf(buf, sizeof(buf), "A3: %.4f V  Bat %.2fV", v, v * 2.0f);
        else         snprintf(buf, sizeof(buf), "A%d: %.4f V", ch, v);
        u8g2.drawStr(2, 27 + ch * 9, buf);
      }
      break;
    }
    case 2: {
      u8g2.drawStr(38, 18, "GPIO");
      bool p1 = digitalRead(PULSE1_PIN);
      bool p2 = digitalRead(PULSE2_PIN);
      sprintf(buf, "GPIO6 (Pulse1): %s", p1?"HIGH":"LOW"); u8g2.drawStr(2, 27, buf);
      sprintf(buf, "GPIO7 (Pulse2): %s", p2?"HIGH":"LOW"); u8g2.drawStr(2, 36, buf);
      sprintf(buf, "UART_RX(20):    %s", digitalRead(UART_RX_PIN)?"HIGH":"LOW"); u8g2.drawStr(2, 45, buf);
      if (adsPresent) sprintf(buf, "Bat:%.2fV  I:%.1fmA", batteryVoltage, currentCurrent);
      else            sprintf(buf, "Bat:--  I:%.1fmA", currentCurrent);
      u8g2.drawStr(2, 54, buf);
      break;
    }
    case 3: {
      u8g2.drawStr(22, 18, "SENSORES");
      // Solo los sensores presentes (como la web); sin BME280 no hay presion ("P:nanhPa")
      float bt = bmePresent ? bme.readTemperature() : NAN, bh = bmePresent ? bme.readHumidity() : NAN;
      float bp = bmePresent ? bme.readPressure() / 100.0f : NAN;
      if (!isnan(bt)) { sprintf(buf, "BME T:%.1fC H:%.0f%%", bt, bh); u8g2.drawStr(2, 27, buf); }
      else u8g2.drawStr(2, 27, "BME: --");
      if (!isnan(bp)) { sprintf(buf, "    P:%.0fhPa", bp); u8g2.drawStr(2, 35, buf); }

      float s30t = sht30Present ? sht30.readTemperature() : NAN, s30h = sht30Present ? sht30.readHumidity() : NAN;
      if (!isnan(s30t)) { sprintf(buf, "SHT30 T:%.1fC H:%.0f%%", s30t, s30h); u8g2.drawStr(2, 45, buf); }
      else u8g2.drawStr(2, 45, "SHT30: --");
      break;
    }
  }

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(0, 63, "Gira:Pag  OK:Sig  Enc:Menu");
}

// -------- TEMP & HUMEDAD (tabla comparativa) --------
void drawTempHumView() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(15, 8, "Temp & Hum%");
  u8g2.drawLine(0, 10, 128, 10);
  u8g2.setFont(u8g2_font_5x7_tf);

  // Solo los sensores presentes (como la web)
  float bt = bmePresent ? bme.readTemperature() : NAN, bh = bmePresent ? bme.readHumidity() : NAN;
  float s30t = sht30Present ? sht30.readTemperature() : NAN, s30h = sht30Present ? sht30.readHumidity() : NAN;

  char buf[30];

  // Header
  u8g2.drawStr(2, 18, "Sensor  Temp   Hum  DifT");
  u8g2.drawLine(0, 20, 128, 20);

  // BME (referencia)
  if (!isnan(bt)) { sprintf(buf, "BME  %5.1fC %4.0f%%  REF", bt, bh); }
  else              sprintf(buf, "BME  ----   ----  REF");
  u8g2.drawStr(2, 29, buf);

  // SHT30: sin BME280 se muestra igual, sin la diferencia ("--")
  if (!isnan(s30t)) {
    if (!isnan(bt)) sprintf(buf, "S30  %5.1fC %4.0f%% %+.1f", s30t, s30h, s30t - bt);
    else            sprintf(buf, "S30  %5.1fC %4.0f%%  --", s30t, s30h);
  } else { sprintf(buf, "SHT30: no detect."); }
  u8g2.drawStr(2, 39, buf);

  // Estado (corto: a la derecha esta "Enc:Menu")
  bool s30ok = !isnan(s30t) && fabs(s30t - bt) <= WX_TEMP_TOL && fabs(s30h - bh) <= WX_HUM_TOL;

  u8g2.setFont(u8g2_font_4x6_tf);
  if (isnan(bt))        sprintf(buf, "Sin ref. BME280");     // no hay contra que comparar
  else if (isnan(s30t)) sprintf(buf, "SHT30: --");
  else                  sprintf(buf, "SHT30: %s", s30ok ? "OK" : "FUERA");
  u8g2.drawStr(2, 59, buf);
  u8g2.drawStr(85, 63, "Enc:Menu");
}

// -------- UART MONITOR --------
void drawUARTView() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(15, 8, "UART 115200");
  u8g2.drawLine(0, 10, 128, 10);

  u8g2.setFont(u8g2_font_5x7_tf);
  for (int i = 0; i < UART_BUF_LINES; i++) {
    if (strlen(uartLines[i]) > 0) {
      u8g2.drawStr(2, 19 + i * 9, uartLines[i]);
    }
  }

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(80, 63, "Enc:Menu");
}

// -------- SDI-12 (pantalla "ocupado" durante operaciones bloqueantes) --------
void sdi12ShowBusy(const char* msg) {
  if (!oledPresent) return;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(40, 10, "SDI-12");
  u8g2.drawLine(0, 12, 128, 12);
  u8g2.setFont(u8g2_font_6x10_tf);
  int w = u8g2.getStrWidth(msg);
  u8g2.drawStr((128 - w) / 2, 38, msg);
  oledSend();
}

// -------- SDI-12 VIEW --------
void drawSDI12View() {
  char buf[56];
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(40, 8, "SDI-12");
  u8g2.drawLine(0, 10, 128, 10);

  // -------- GP6/GP7 ocupados (web o test): la operacion de la pantalla espera --------
  if ((wJob.type != WJOB_NONE || sdi12PinsBusy()) &&
      (sdi12State == SDI12_SCANNING || sdi12State == SDI12_CHANGING ||
       (sdi12State == SDI12_SENSOR && sdi12NeedMeasure))) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(10, 30, "Bus SDI-12 ocupado");
    u8g2.drawStr(10, 44, wJob.type != WJOB_NONE ? "por la web..." : "por un test...");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "BACK:Atras  Enc:Menu");
    return;
  }

  // -------- Pantalla inicial --------
  if (sdi12State == SDI12_IDLE) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(2, 26, "Visor / Editor SDI-12");   // en x=5 se cortaba el "2"
    u8g2.drawStr(5, 40, "Bus: TX=GP7 RX=GP6");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Escanear  Enc:Menu");
    return;
  }

  // -------- Escaneando --------
  if (sdi12State == SDI12_SCANNING) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 26, "Escaneando...");
    sprintf(buf, "Addr %c  (%d/%d)", sdi12AddrAt(sdi12ScanIndex < SDI12_NUM_ADDR ? sdi12ScanIndex : SDI12_NUM_ADDR - 1),
            sdi12ScanIndex, SDI12_NUM_ADDR);
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(5, 38, buf);
    int bw = (sdi12ScanIndex * 100) / SDI12_NUM_ADDR;
    u8g2.drawFrame(5, 44, 100, 6);
    u8g2.drawBox(5, 44, bw, 6);
    sprintf(buf, "Encontrados: %d", sdi12Count);
    u8g2.drawStr(5, 60, buf);
    return;
  }

  // -------- Lista de sensores + Cambiar ID --------
  if (sdi12State == SDI12_LIST) {
    int total = sdi12Count + 1;  // +1 = "Cambiar ID"
    u8g2.setFont(u8g2_font_5x7_tf);
    for (int i = 0; i < SDI12_VISIBLE && (i + sdi12TopIndex) < total; i++) {
      int idx  = i + sdi12TopIndex;
      int yPos = 20 + (i * 9);
      if (idx < sdi12Count) {
        sprintf(buf, "%sSensor %c", idx == sdi12Sel ? ">" : " ", sdi12Found[idx]);
      } else {
        sprintf(buf, "%s* Cambiar ID *", idx == sdi12Sel ? ">" : " ");
      }
      u8g2.drawStr(2, yPos, buf);
    }
    if (sdi12Count == 0) {
      u8g2.setFont(u8g2_font_4x6_tf);
      u8g2.drawStr(8, 40, "Sin sensores detectados");
    }
    drawScrollBar(122, 12, 44, sdi12Sel, total);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "Gira:Sel OK:Entrar BACK:Atras");
    return;
  }

  // -------- Cambiar ID: elegir el sensor a renombrar (origen) --------
  if (sdi12State == SDI12_CHG_SELSRC) {
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(2, 19, "Renombrar cual?");
    if (sdi12Count == 0) {
      u8g2.setFont(u8g2_font_4x6_tf);
      u8g2.drawStr(8, 36, "No hay sensores. BACK.");
      u8g2.drawStr(0, 63, "BACK:Atras");
      return;
    }
    for (int i = 0; i < SDI12_VISIBLE && (i + sdi12TopIndex) < sdi12Count; i++) {
      int idx  = i + sdi12TopIndex;
      int yPos = 28 + (i * 9);   // 28, 37, 46, 55
      sprintf(buf, "%sSensor %c", idx == sdi12ChgSrcSel ? ">" : " ", sdi12Found[idx]);
      u8g2.drawStr(4, yPos, buf);
    }
    drawScrollBar(122, 22, 38, sdi12ChgSrcSel, sdi12Count);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "Gira:Sel OK:Elegir BACK:Atras");
    return;
  }

  // -------- Datos del sensor: lista scrollable con TODOS los valores --------
  if (sdi12State == SDI12_SENSOR) {
    // Indicador del modo usado (aC! o aM!) arriba a la derecha
    u8g2.setFont(u8g2_font_4x6_tf);
    sprintf(buf, "S%c %s", sdi12CurAddr, sdi12MeasMode == 'C' ? "aC" : "aM");
    u8g2.drawStr(98, 8, buf);

    if (sdi12NumValues == 0 && sdi12InfoCount == 0) {
      u8g2.setFont(u8g2_font_6x10_tf);
      u8g2.drawStr(5, 32, "Sin datos");
      u8g2.setFont(u8g2_font_4x6_tf);
      u8g2.drawStr(0, 63, "OK:aC  Enc:aM  BACK:lista");
      return;
    }
    // Lista con scroll: primero la identificacion (aI!), luego "- <valor>"
    int rows = sdi12ViewRows();
    u8g2.setFont(u8g2_font_5x7_tf);
    for (int i = 0; i < SDI12_DATA_VISIBLE && (i + sdi12DataScroll) < rows; i++) {
      sdi12ViewRow(i + sdi12DataScroll, buf, sizeof(buf));
      u8g2.drawStr(4, 20 + i * 9, buf);   // 20,29,38,47,56
    }
    drawScrollBar(122, 12, 46, sdi12DataScroll, rows);

    // Pie: filas visibles/total + atajos (OK re-pide aC!, click encoder aM!)
    u8g2.setFont(u8g2_font_4x6_tf);
    int first = sdi12DataScroll + 1;
    int last  = sdi12DataScroll + SDI12_DATA_VISIBLE;
    if (last > rows) last = rows;
    snprintf(buf, sizeof(buf), "%d-%d/%d OK:aC Enc:aM BK", first, last, rows);
    u8g2.drawStr(0, 63, buf);
    return;
  }

  // -------- Seleccionar nuevo ID (solo IDs libres) --------
  if (sdi12State == SDI12_NEWID) {
    u8g2.setFont(u8g2_font_6x10_tf);
    sprintf(buf, "Sensor %c ->", sdi12ChgSrc);
    u8g2.drawStr(5, 24, buf);
    char na = sdi12AddrAt(sdi12NewIdIndex);
    char nb[2] = { na, 0 };
    u8g2.setFont(u8g2_font_ncenB12_tr);
    u8g2.drawStr(98, 24, nb);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(5, 38, "Nuevo ID (solo libres)");
    u8g2.drawStr(5, 46, "Gira: 0-9, a-z, A-Z");
    u8g2.drawStr(0, 63, "OK:Aplicar  BACK:Atras");
    return;
  }

  // -------- Resultado del cambio de ID --------
  if (sdi12State == SDI12_CHGRESULT) {
    u8g2.setFont(u8g2_font_7x13_tf);
    if (sdi12ChgOk) u8g2.drawStr(35, 30, "** OK **");
    else            u8g2.drawStr(25, 30, "** FALLO **");
    u8g2.setFont(u8g2_font_5x7_tf);
    int w = u8g2.getStrWidth(sdi12ChgMsg.c_str());
    u8g2.drawStr((128 - w) / 2, 44, sdi12ChgMsg.c_str());
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Volver  Enc:Menu");
    return;
  }
}

// -------- BATTERY DISCHARGE --------
void drawBatteryDischarge() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(10, 8, "Descarga Bat");
  u8g2.drawLine(0, 10, 128, 10);

  char buf[30];

  if (dischState == DISCH_IDLE) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 28, "Conectar bateria");
    u8g2.drawStr(5, 40, "y resistencia");
    u8g2.drawStr(5, 52, inaFailed ? "INA228 no responde" : anyTestRunning() ? "Otra prueba en curso" : "Presionar OK");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "OK:Iniciar  Enc:Menu");
    return;
  }

  if (dischState == DISCH_RUNNING) {
    u8g2.setFont(u8g2_font_6x10_tf);
    sprintf(buf, "V: %.3f V", disch_voltage);  u8g2.drawStr(2, 22, buf);
    sprintf(buf, "I: %.1f mA", disch_current);  u8g2.drawStr(2, 32, buf);
    sprintf(buf, "mAh: %.2f", disch_mAh);       u8g2.drawStr(2, 42, buf);
    sprintf(buf, "mWh: %.2f", disch_mWh);       u8g2.drawStr(2, 52, buf);
    unsigned long sec = disch_duration / 1000;
    sprintf(buf, "%02lu:%02lu", sec/60, sec%60);
    u8g2.drawStr(90, 52, buf);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 63, "BACK:Parar");
    return;
  }

  // DISCH_DONE
  u8g2.setFont(u8g2_font_6x10_tf);
  float capPct = (disch_mAh / BAT_CAPACITY_MAH) * 100.0f;
  sprintf(buf, "mAh: %.1f (%.0f%%)", disch_mAh, capPct);
  u8g2.drawStr(2, 22, buf);
  sprintf(buf, "mWh: %.1f", disch_mWh);
  u8g2.drawStr(2, 32, buf);
  sprintf(buf, "Ipico: %.1f mA", disch_peakCurrent);
  u8g2.drawStr(2, 42, buf);

  u8g2.setFont(u8g2_font_7x13_tf);
  if (capPct >= 70.0f) u8g2.drawStr(50, 55, "BUENA");
  else if (capPct >= 40.0f) u8g2.drawStr(40, 55, "REGULAR");
  else u8g2.drawStr(45, 55, "MALA");

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(0, 63, "OK:Reset  Enc:Menu");
}

// -------- CONFIG --------
void drawConfigView() {
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(30, 8, "CONFIG");
  u8g2.drawLine(0, 10, 128, 10);

  const char* labels[] = {
    "StartI mA:",
    "EndI mA:",
    "Period s:",
    "MaxTime s:",
    "OC mA:",
    "Samples:",
    "Bat mAh:",
    "Vref V:",
    "Vtol %:",
    "Imin mA:",
    "Imax mA:",
    "DischLim:",
    "WiFi inicio:",
    "RESET ALL"
  };

  u8g2.setFont(u8g2_font_5x7_tf);
  for (int i = 0; i < CONFIG_VISIBLE && (i + configTopIndex) < configItems; i++) {
    int idx  = i + configTopIndex;
    int yPos = 20 + (i * 9);
    char buf[32];

    if (idx == configItems - 1) {
      sprintf(buf, "%s%s", idx == configSelection ? ">" : " ", labels[idx]);
    } else if (idx == 12) {                       // WiFi inicio: ON / OFF
      bool editing = (idx == configSelection && isEditingConfig);
      bool on = editing ? tempConfigValue > 0.5f : WIFI_BOOT_ON;
      sprintf(buf, "%s%s %s%s", idx == configSelection ? ">" : " ", labels[idx], on ? "ON" : "OFF", editing ? "*" : "");
    } else if (idx == configSelection && isEditingConfig) {
      sprintf(buf, ">%s %.1f*", labels[idx], tempConfigValue);
    } else if (idx == configSelection) {
      sprintf(buf, ">%s %.1f", labels[idx], configValue(idx));
    } else {
      sprintf(buf, " %s %.1f", labels[idx], configValue(idx));
    }
    u8g2.drawStr(2, yPos, buf);
  }

  // Scrollbar lateral
  drawScrollBar(122, 12, 48, configSelection, configItems);

  u8g2.setFont(u8g2_font_4x6_tf);
  if (isEditingConfig) {
    u8g2.drawStr(0, 63, "Gira:Edit OK:Guardar BK:Def");   // el largo tocaba la barra
  } else {
    u8g2.drawStr(0, 63, "OK:Editar  BACK:Def  Enc:Menu");
  }
}

// Conector de la placa del tester: dibujo hecho en Lopaka (tal cual, solo
// cambia el nombre de la funcion). Deja la direccion del texto en 0; los modos
// de letra y de bitmap los restaura drawPinoutView.
// [BEGIN lopaka generated]
void drawPinoutPcb(void) {
    u8g2.setFontMode(1);
    u8g2.setBitmapMode(1);
    // string 1
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.setFontDirection(3);
    u8g2.drawStr(22, 54, "VCC");
    // string 2
    u8g2.drawStr(35, 59, "INA+");
    // line 3
    u8g2.drawLine(13, 36, 115, 36);
    // line 4
    u8g2.drawLine(64, 16, 64, 59);
    // line 4
    u8g2.drawLine(90, 16, 90, 59);
    // line 4
    u8g2.drawLine(77, 16, 77, 59);
    // line 4
    u8g2.drawLine(103, 16, 103, 59);
    // line 4
    u8g2.drawLine(51, 16, 51, 59);
    // line 4
    u8g2.drawLine(38, 16, 38, 59);
    // line 4
    u8g2.drawLine(25, 15, 25, 58);
    // string 11
    u8g2.drawStr(48, 59, "INA-");
    // string 11
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(60, 62, "SDI_RX");
    // string 11
    u8g2.drawStr(73, 62, "SDI_TX");
    // string 11
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.drawStr(87, 59, "ADC3");
    // string 11
    u8g2.drawStr(100, 59, "ADC2");
    // string 11
    u8g2.drawStr(113, 59, "ADC1");
    // line 4
    u8g2.drawLine(116, 16, 116, 59);
    // line 4
    u8g2.drawLine(12, 15, 12, 58);
    // string 1
    u8g2.drawStr(22, 33, "GND");
    // string 1
    u8g2.drawStr(35, 33, "SDA");
    // string 1
    u8g2.drawStr(48, 33, "SCL");
    // string 1
    u8g2.drawStr(61, 33, "10");
    // string 1
    u8g2.drawStr(74, 33, "TX");
    // string 1
    u8g2.drawStr(87, 33, "RX1");
    // string 1
    u8g2.drawStr(100, 33, "RX2");
    // string 1
    u8g2.drawStr(113, 33, "RX3");
    // ellipse 27
    u8g2.drawEllipse(5, 25, 3, 3);
    // string 28
    u8g2.setFontDirection(0);
    u8g2.drawStr(10, 12, "PINOUT");
}
// [END lopaka generated]

// -------- PINOUT (3 paginas: conector de la placa, interfaz, sensores) --------
void drawPinoutView() {
  if (pinoutPage == 0) {
    drawPinoutPcb();
    u8g2.setFontMode(0);             // vuelve a los modos por defecto de U8g2
    u8g2.setBitmapMode(0);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(112, 7, "1/3");     // sin pie: los nombres de abajo llegan a la ultima fila
    return;
  }
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(20, 10, pinoutPage == 1 ? "Pinout v1.0  2/3" : "Pinout v1.0  3/3");
  u8g2.drawLine(0, 12, 128, 12);
  u8g2.setFont(u8g2_font_5x7_tf);
  if (pinoutPage == 1) {
    u8g2.drawStr(2, 22, "GP0  - Encoder A");
    u8g2.drawStr(2, 31, "GP1  - Encoder B");
    u8g2.drawStr(2, 40, "GP2  - BTN Back");
    u8g2.drawStr(2, 49, "GP3  - BTN Confirm");
    u8g2.drawStr(2, 58, "GP5  - BTN Encoder");
  } else {
    u8g2.drawStr(2, 22, "GP6 Pulse1/SDI-12 rx");     // segun los #define del codigo
    u8g2.drawStr(2, 31, "GP7 Pulse2/SDI-12 tx");
    u8g2.drawStr(2, 40, "GP8  - SDA I2C (y LED)");
    u8g2.drawStr(2, 49, "GP9  - SCL I2C");
    u8g2.drawStr(2, 58, "GP20-UART  GP10 libre");
  }

  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(25, 63, "OK/Gira:Cambiar  Enc:Menu");
}

// ============================================
// PANTALLA: deteccion y envio de lo que cambio
// ============================================
bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// Envia a la pantalla solo las franjas de 8 px que cambiaron desde el ultimo
// envio. Menos I2C deja mas CPU para el WiFi y acorta el tiempo en que el LED
// RGB de GP8 recibe basura. Cada 10 s se reenvia todo por si hubo un error.
uint8_t oledShadow[1024];
void oledSend() {
  if (!oledPresent) return;
  static bool valid = false;
  static unsigned long lastFull = 0;
  if (millis() - lastFull >= 10000) { valid = false; lastFull = millis(); }
  uint8_t* buf = u8g2.getBufferPtr();
  for (int p = 0; p < 8; p++) {
    if (valid && memcmp(buf + p * 128, oledShadow + p * 128, 128) == 0) continue;
    u8g2.updateDisplayArea(0, p, 16, 1);
    memcpy(oledShadow + p * 128, buf + p * 128, 128);
    ledDirty = true;
  }
  valid = true;
}

// ============================================
// LED RGB DEL C3 "PRO" (en GP8, que en esta placa es SDA)
// ============================================
// El WS2812 recibe el trafico I2C de GP8 como datos y se enciende solo. No se
// puede desconectar por software: despues de usar el I2C se lo suelta un
// instante, se le manda al LED su color y se vuelve a conectar el I2C. Para la
// pantalla y los sensores eso es un START/STOP sin datos, que ignoran.
void ledWrite(uint8_t r, uint8_t g, uint8_t b) {
  Wire.end();                          // suelta GP8 (SDA)
  rgbLedWrite(RGB_LED_PIN, r, g, b);   // 24 bits por el RMT; GP8 queda en bajo
  delayMicroseconds(300);              // bajo >= 280 us: el WS2812 fija el color
  Wire.begin(SDA_PIN, SCL_PIN);        // GP8 vuelve a ser SDA (libera el RMT)
  Wire.setClock(400000);
}

// Se reescribe al cambiar el color, despues de escribir en la pantalla y cada
// 2 s (por si algun trafico I2C le cambio el color)
void ledUpdate() {
  if (RGB_LED_MODO == 0) return;
  static unsigned long lastWrite = 0, lastBlink = 0;
  static bool blinkOn = false;
  static int lr = -1, lg = -1, lb = -1;
  if (millis() - lastBlink > 400) { blinkOn = !blinkOn; lastBlink = millis(); }
  int r = 0, g = 0, b = 0;
  if (RGB_LED_MODO == 2) {
    if (ota.st == OTA_RX || ota.st == OTA_OK)                              { r = 20; b = 30; }   // violeta: actualizando
    else if (inaFailed)                                                    r = 40;
    else if (anyTestRunning() || wJob.type != WJOB_NONE || sdi12OledBusy()) b = 30;
    else if (currentCurrent > OC_THRESHOLD)                                r = 60;
    else if (isRecording)                                                  r = blinkOn ? 25 : 0;
    else if (wifiOn)                                                       { g = 6; b = 8; }
    else                                                                   g = 6;
  }
  if (r == lr && g == lg && b == lb && !ledDirty && millis() - lastWrite < 2000) return;
  ledWrite(r, g, b);
  lr = r; lg = g; lb = b;
  ledDirty = false;
  lastWrite = millis();
}

// -------- WIFI / WEB: datos para conectarse --------
void drawWifiView() {
  char buf[48];
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr((128 - u8g2.getStrWidth("WiFi / Web")) / 2, 8, "WiFi / Web");
  u8g2.drawLine(0, 10, 128, 10);

  u8g2.setFont(u8g2_font_6x10_tf);
  snprintf(buf, sizeof(buf), "Red:   %s", apName.c_str());
  u8g2.drawStr(2, 22, buf);
  // Clave: si es larga se achica la letra y, si aun no cabe, se recorta
  snprintf(buf, sizeof(buf), "Clave: %s", AP_PASS[0] ? AP_PASS : "(sin clave)");
  if (u8g2.getStrWidth(buf) > 126) u8g2.setFont(u8g2_font_5x7_tf);
  for (int n = strlen(buf); n > 10 && u8g2.getStrWidth(buf) > 126; n--) { buf[n - 2] = '~'; buf[n - 1] = 0; }
  u8g2.drawStr(2, 33, buf);
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(2, 44, "IP:    192.168.4.1");

  u8g2.setFont(u8g2_font_4x6_tf);
  if (wifiOn)          snprintf(buf, sizeof(buf), "Encendida - %u conectado(s)", (unsigned)WiFi.softAPgetStationNum());
  else if (wifiFailed) snprintf(buf, sizeof(buf), "Error: no se pudo crear la red");
  else                 snprintf(buf, sizeof(buf), "Apagada. Al encender: %s", WIFI_BOOT_ON ? "ON" : "OFF");
  u8g2.drawStr(2, 54, buf);
  u8g2.drawStr(0, 63, wifiOn ? "OK:Apagar   BK/Enc:Menu" : "OK:Encender BK/Enc:Menu");
}

// -------- ACTUALIZACION POR WIFI (OTA) --------
// Mientras llega el archivo el loop esta detenido en la web: la pantalla se
// dibuja desde la OTA misma (otaPantalla) y despues desde updateDisplay()
void drawOtaView() {
  char buf[32];
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr((128 - u8g2.getStrWidth("Actualizacion WiFi")) / 2, 8, "Actualizacion WiFi");
  u8g2.drawLine(0, 10, 128, 10);
  u8g2.setFont(u8g2_font_6x10_tf);
  if (ota.st == OTA_RX) {
    u8g2.drawStr(2, 23, "Recibiendo firmware");
    size_t kb = ota.recibido / 1024;
    if (ota.esperado) {          // sin el tamano (curl) no hay barra: solo los KB
      u8g2.drawFrame(2, 28, 124, 10);
      int pct = (int)min((size_t)100, ota.recibido * 100 / ota.esperado);
      if (pct > 0) u8g2.drawBox(4, 30, 120 * pct / 100, 6);
      snprintf(buf, sizeof(buf), "%d%%  %u/%u KB", pct, (unsigned)kb, (unsigned)(ota.esperado / 1024));
    } else {
      snprintf(buf, sizeof(buf), "%u KB", (unsigned)kb);
    }
    u8g2.drawStr((128 - u8g2.getStrWidth(buf)) / 2, 50, buf);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr((128 - u8g2.getStrWidth("No apague el equipo")) / 2, 63, "No apague el equipo");
  } else if (ota.st == OTA_OK) {
    snprintf(buf, sizeof(buf), "Firmware %s", ota.ver);
    if (u8g2.getStrWidth(buf) > 124) snprintf(buf, sizeof(buf), "%s", ota.ver);   // version larga (hasta 15)
    u8g2.drawStr((128 - u8g2.getStrWidth(buf)) / 2, 25, buf);
    u8g2.drawStr((128 - u8g2.getStrWidth("grabado y verificado")) / 2, 37, "grabado y verificado");
    u8g2.drawStr((128 - u8g2.getStrWidth("Reiniciando...")) / 2, 51, "Reiniciando...");
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr((128 - u8g2.getStrWidth("No apague el equipo")) / 2, 63, "No apague el equipo");
  } else {                       // OTA_ERROR (unos segundos)
    u8g2.drawStr((128 - u8g2.getStrWidth("No se actualizo")) / 2, 25, "No se actualizo");
    u8g2.drawStr((128 - u8g2.getStrWidth(ota.corto)) / 2, 39, ota.corto);
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr((128 - u8g2.getStrWidth("Sigue el firmware actual")) / 2, 54, "Sigue el firmware actual");
    u8g2.drawStr((128 - u8g2.getStrWidth("Detalle en la pagina web")) / 2, 63, "Detalle en la pagina web");
  }
}

// Redibuja la pantalla de la OTA en el momento (el loop no corre mientras
// llega el archivo) y el LED, que recibe basura con cada envio a la pantalla
void otaPantalla() {
  if (oledPresent) {
    u8g2.clearBuffer();
    drawOtaView();
    oledSend();
  }
  ledUpdate();
}

// ============================================
// MENU Y DATOS POR EL USB SERIE (115200)
// ============================================
// El mismo menu de la pantalla, con numeros, con o sin pantalla y sin WiFi.
// Cada pantalla se imprime al entrar (por los botones, la web o un comando) y
// cada numero hace lo mismo que el boton de esa pantalla: la pantalla y el
// monitor serie muestran siempre lo mismo. Corriente, Datos RAW, Temp & Hum,
// los tests, Soil-QC y la descarga imprimen lineas "Clave: valor;..." (nan =
// sin dato); UART Monitor reenvia lo que llega por GP20.

// Agrega "clave: valor" a la linea, con ";" entre datos
void serAdd(char* line, size_t n, const char* key, float v, int dec) {
  size_t l = strlen(line);
  if (l + 1 >= n) return;
  if (isnan(v) || isinf(v)) snprintf(line + l, n - l, "%s%s: nan", l ? ";" : "", key);
  else                      snprintf(line + l, n - l, "%s%s: %.*f", l ? ";" : "", key, dec, (double)v);
}

void serAddStr(char* line, size_t n, const char* key, const char* val) {
  size_t l = strlen(line);
  if (l + 1 >= n) return;
  snprintf(line + l, n - l, "%s%s: %s", l ? ";" : "", key, val);
}

// Corriente: actual, promedio (Imean), mediana, maxima, minima, voltaje y carga
void serialCurrentLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  if (inaFailed) { Serial.println("INA228: no responde (revise SDA GP8 / SCL GP9)"); return; }
  float median = 0, avg = 0;
  bool ok = false;
  computeCurrentStats(median, avg, ok);
  char line[240] = "";
  serAdd(line, sizeof(line), "I",     currentCurrent, 3);
  serAdd(line, sizeof(line), "Imean", ok ? avg : NAN, 3);
  serAdd(line, sizeof(line), "Imed",  ok ? median : NAN, 3);
  serAdd(line, sizeof(line), "IMax",  max_current_mA > 0.0f ? max_current_mA : NAN, 3);
  serAdd(line, sizeof(line), "Imin",  min_current_mA > 0.0f ? min_current_mA : NAN, 3);
  serAdd(line, sizeof(line), "V",     currentVoltage, 3);
  serAdd(line, sizeof(line), "mAh",   estMAh, 3);
  serAdd(line, sizeof(line), "Uso_h", useHours(), 1);
  // Mismo orden que el estado de la pantalla (abajo a la derecha)
  serAddStr(line, sizeof(line), "Estado", dischState == DISCH_RUNNING ? "PAUSA" :
            currentCurrent > OC_THRESHOLD ? "SOBRECORRIENTE" :
            isRecording ? (endingRecording ? "TERMINANDO" : "GRABANDO") : recordingComplete ? "TERMINADA" : "ESPERANDO");
  serAdd(line, sizeof(line), "Muestras", (float)sampleCount, 0);
  Serial.println(line);
}

// Muestras de la grabacion: al terminar (estando en Corriente) y al abrir la tabla
void serialSamplesDump() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  Serial.printf("# Grabacion: %d muestras\r\n", sampleCount);
  Serial.println("t_s;I_mA;mAh");
  for (int i = 0; i < sampleCount; i++)
    Serial.printf("%.1f;%.3f;%.3f\r\n", recordedTimes[i] / 1000.0f, recordedCurrents[i], recordedMAh[i]);
}

// Datos RAW: todo lo que muestran sus 4 paginas
void serialRawLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  float median = 0, avg = 0;
  bool ok = false;
  computeCurrentStats(median, avg, ok);
  float I = inaFailed ? NAN : currentCurrent, V = inaFailed ? NAN : currentVoltage;
  char line[480] = "";
  serAdd(line, sizeof(line), "I",    I, 3);
  serAdd(line, sizeof(line), "Imax", inaFailed ? NAN : max_current_mA, 3);
  serAdd(line, sizeof(line), "Iavg", inaFailed ? NAN : (ok ? avg : currentCurrent), 3);
  serAdd(line, sizeof(line), "V",    V, 4);
  serAdd(line, sizeof(line), "P_mW", I * V, 2);
  serAdd(line, sizeof(line), "mAh",  inaFailed ? NAN : currentMAh, 3);
  const char* an[4] = {"A0", "A1", "A2", "A3"};
  for (int ch = 0; ch < 4; ch++)
    serAdd(line, sizeof(line), an[ch], adsPresent ? ads.readADC_SingleEnded(ch) * 0.000125f : NAN, 4);
  serAdd(line, sizeof(line), "Bat_V",   batteryVoltage, 2);
  serAdd(line, sizeof(line), "Bat_pct", adsPresent ? (float)batteryPercent : NAN, 0);
  serAdd(line, sizeof(line), "P1",      digitalRead(PULSE1_PIN), 0);
  serAdd(line, sizeof(line), "P2",      digitalRead(PULSE2_PIN), 0);
  serAdd(line, sizeof(line), "UART_RX", digitalRead(UART_RX_PIN), 0);
  serAdd(line, sizeof(line), "BME_T",   bmePresent ? bme.readTemperature() : NAN, 1);
  serAdd(line, sizeof(line), "BME_H",   bmePresent ? bme.readHumidity() : NAN, 0);
  serAdd(line, sizeof(line), "BME_P",   bmePresent ? bme.readPressure() / 100.0f : NAN, 0);
  serAdd(line, sizeof(line), "SHT30_T", sht30Present ? sht30.readTemperature() : NAN, 1);
  serAdd(line, sizeof(line), "SHT30_H", sht30Present ? sht30.readHumidity() : NAN, 0);
  Serial.println(line);
}

// Estado de un sensor de T/H contra el BME280 (las mismas tolerancias del equipo)
const char* thStatus(float t, float h, float bt, float bh) {
  if (isnan(t) || isnan(h)) return "NA";
  if (isnan(bt) || isnan(bh)) return "SIN_REF";
  return (fabs(t - bt) <= WX_TEMP_TOL && fabs(h - bh) <= WX_HUM_TOL) ? "OK" : "FUERA";
}

// Temp & Hum: BME280 de referencia y SHT30 con su diferencia y estado
void serialTempHumLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  float bt = bmePresent ? bme.readTemperature() : NAN, bh = bmePresent ? bme.readHumidity() : NAN;
  float s30t = sht30Present ? sht30.readTemperature() : NAN, s30h = sht30Present ? sht30.readHumidity() : NAN;
  char line[300] = "";
  serAdd(line, sizeof(line), "BME_T",    bt, 1);
  serAdd(line, sizeof(line), "BME_H",    bh, 0);
  serAdd(line, sizeof(line), "SHT30_T",  s30t, 1);
  serAdd(line, sizeof(line), "SHT30_H",  s30h, 0);
  serAdd(line, sizeof(line), "SHT30_dT", s30t - bt, 1);
  serAddStr(line, sizeof(line), "SHT30", thStatus(s30t, s30h, bt, bh));
  Serial.println(line);
}

// Menu por serie: imprime la pantalla al entrar o al cambiar su estado, y las
// lineas de datos de la opcion que muestra (se llama en cada loop)
void serialTick() {
  static uint32_t shown = 0xFFFFFFFFUL;          // al arrancar: menu principal
  static MenuState prevState = MENU_MAIN;
  static unsigned long last = 0, lastSoil = 0;
  static bool wasComplete = false;
  unsigned long now = millis();
  if (currentState != MENU_CONFIG || isEditingConfig) serCfgAskReset = false;
  // Al abrir la tabla (y sin grabar) salen las muestras, como en la pantalla
  if (currentState == MENU_TABLE_VIEW && prevState != MENU_TABLE_VIEW && !isRecording && sampleCount > 0)
    serialSamplesDump();
  prevState = currentState;
  uint32_t key = serialScreenKey();
  bool fresh = (key != shown);
  if (fresh) {
    shown = key;
    last = now;                                  // tests y descarga: primera linea al segundo
    lastSoil = lastSoilParse;
    if (currentState != MENU_SDI12) serialScreen();   // SDI-12 lo imprime sdi12SerialTick
  }
  bool cur = currentState == MENU_CURRENT_VIEW || currentState == MENU_GRAPH_VIEW || currentState == MENU_TABLE_VIEW;
  if (cur) {
    if (!inaFailed && (fresh || now - last >= 500)) { last = now; serialCurrentLine(); }
    if (recordingComplete && !wasComplete) serialSamplesDump();
  } else if (currentState == MENU_RAW_DATA || currentState == MENU_TEMP_HUM) {
    if (fresh || now - last >= 1000) {
      last = now;
      if (currentState == MENU_RAW_DATA) serialRawLine();
      else                               serialTempHumLine();
    }
  } else if (now - last >= 1000) {               // tests y descarga: una linea por segundo mientras corren
    if (currentState == MENU_TESTER_SA && testerStateSA == SA_TESTING)              { last = now; serialSaLine(); }
    else if (currentState == MENU_TESTER_WEATHER && testerStateWX == WX_TESTING)    { last = now; serialWxLine(); }
    else if (currentState == MENU_BATTERY_DISCHARGE && dischState == DISCH_RUNNING) { last = now; serialDischLine(); }
  }
  if (currentState == MENU_TESTER_SOIL && soil_dataReady && lastSoilParse != lastSoil) {
    lastSoil = lastSoilParse;                    // llego un dato nuevo de la sonda
    serialSoilLine();
  }
  wasComplete = recordingComplete;
  serEchoRedraw();                               // lo escrito tecla a tecla, de nuevo si se corto
}

// ---------- SDI-12 por el USB serie: el menu de la pantalla, con numeros ----------
// Cada numero hace lo mismo que el boton correspondiente en esa pantalla, asi
// la pantalla y el monitor serie siempre muestran lo mismo.

// Ajusta el scroll de la lista de la pantalla para que se vea la seleccion
void sdi12FixTop(int sel) {
  if (sel < sdi12TopIndex) sdi12TopIndex = sel;
  else if (sel >= sdi12TopIndex + SDI12_VISIBLE) sdi12TopIndex = sel - SDI12_VISIBLE + 1;
}

// Datos del sensor en vista: las mismas filas de la pantalla
void sdi12SerialSensor() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  char buf[64];
  Serial.printf("\r\nSensor %c (medido con a%c!)\r\n", sdi12CurAddr, sdi12MeasMode);
  if (sdi12NumValues == 0 && sdi12InfoCount == 0) Serial.println("Sin datos: el sensor no respondio");
  else for (int i = 0; i < sdi12ViewRows(); i++) { sdi12ViewRow(i, buf, sizeof(buf)); Serial.println(buf); }
  Serial.println("1) Medir de nuevo con aC!   2) Medir con aM!   0) Volver a la lista");
}

// Menu del estado actual del modulo SDI-12
void sdi12SerialMenu() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  switch (sdi12State) {
    case SDI12_IDLE:
      Serial.println("\r\n=== 8) SDI-12 (TX=GP7, RX=GP6) ===");
      Serial.println("1) Escanear sensores");
      Serial.println("0) Volver al menu");
      break;
    case SDI12_SCANNING:
      Serial.println("Escaneando las 62 direcciones... (0 = cancelar)");
      return;
    case SDI12_LIST:
      Serial.printf("\r\nSensores encontrados: %d\r\n", sdi12Count);
      for (int i = 0; i < sdi12Count; i++) Serial.printf("%d) Sensor %c\r\n", i + 1, sdi12Found[i]);
      Serial.printf("%d) Cambiar ID\r\n", sdi12Count + 1);
      Serial.println("0) Volver");
      break;
    case SDI12_SENSOR:
      if (sdi12NeedMeasure) Serial.printf("Midiendo sensor %c con a%c!...\r\n", sdi12CurAddr, sdi12UseConcurrent ? 'C' : 'M');
      else sdi12SerialSensor();
      return;
    case SDI12_CHG_SELSRC:
      Serial.println("\r\nCambiar ID: elija el sensor a renombrar");
      if (sdi12Count == 0) Serial.println("(no hay sensores: escanee primero)");
      for (int i = 0; i < sdi12Count; i++) Serial.printf("%d) Sensor %c\r\n", i + 1, sdi12Found[i]);
      Serial.println("0) Volver");
      break;
    case SDI12_NEWID:
      Serial.printf("\r\nSensor %c -> ID nuevo. Libres: ", sdi12ChgSrc);
      for (int i = 0; i < SDI12_NUM_ADDR; i++) if (!sdi12AddrUsed(sdi12AddrAt(i))) Serial.print(sdi12AddrAt(i));
      Serial.println();
      Serial.println("Escriba el ID nuevo (un caracter) o '-' para volver");
      break;
    case SDI12_CHANGING:
      Serial.printf("Cambiando ID %c -> %c...\r\n", sdi12ChgSrc, sdi12AddrAt(sdi12NewIdIndex));
      return;
    case SDI12_CHGRESULT:
      Serial.printf("%s: %s\r\n", sdi12ChgOk ? "OK" : "FALLO", sdi12ChgMsg.c_str());
      Serial.println("Envie cualquier tecla para volver al inicio");
      break;
  }
}

// Un comando del monitor serie en el menu SDI-12
void sdi12SerialCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) { sdi12SerialMenu(); return; }   // Enter solo: repetir el menu
  bool num = true;
  for (unsigned int i = 0; i < cmd.length(); i++) if (!isDigit(cmd.charAt(i))) num = false;
  int n = num ? cmd.toInt() : -1;
  switch (sdi12State) {
    case SDI12_IDLE:
      if (n == 1)      handleConfirmButton();               // escanear
      else if (n == 0) handleBackButton();                  // menu principal
      else             sdi12SerialMenu();
      break;
    case SDI12_SCANNING:
      if (n == 0) handleBackButton();                       // cancelar
      else        Serial.println("Escaneando, espere... (0 = cancelar)");
      break;
    case SDI12_LIST:
      if (n >= 1 && n <= sdi12Count + 1) { sdi12Sel = n - 1; sdi12FixTop(sdi12Sel); handleConfirmButton(); }
      else if (n == 0) handleBackButton();
      else             sdi12SerialMenu();
      break;
    case SDI12_SENSOR:
      if (sdi12NeedMeasure) Serial.println("Midiendo, espere...");
      else if (n == 1)      handleConfirmButton();          // aC!
      else if (n == 2)      handleEncoderButton();          // aM!
      else if (n == 0)      handleBackButton();             // volver a la lista
      else                  sdi12SerialSensor();
      break;
    case SDI12_CHG_SELSRC:
      if (n >= 1 && n <= sdi12Count) { sdi12ChgSrcSel = n - 1; sdi12FixTop(sdi12ChgSrcSel); handleConfirmButton(); }
      else if (n == 0) handleBackButton();
      else             sdi12SerialMenu();
      break;
    case SDI12_NEWID: {
      char c = cmd.length() == 1 ? cmd.charAt(0) : 0;
      if (cmd == "-") handleBackButton();
      else if (sdi12IndexOf(c) >= 0 && !sdi12AddrUsed(c)) { sdi12NewIdIndex = sdi12IndexOf(c); handleConfirmButton(); }
      else { Serial.println("ID no valido o en uso"); sdi12SerialMenu(); }
      break;
    }
    case SDI12_CHANGING:
      Serial.println("Cambiando ID, espere...");
      break;
    case SDI12_CHGRESULT:
      handleConfirmButton();                                // volver al inicio
      break;
  }
}

// Avisos por serie de lo que pasa en el modulo SDI-12: cambio de pantalla (por
// los botones o por un comando), avance del escaneo, fin de una medicion y bus
// ocupado por la web o por un test
void sdi12SerialTick() {
  static bool inSdi = false, lastNeed = false, busyShown = false;
  static Sdi12State last = SDI12_IDLE;
  static int lastTen = -1;
  if (currentState != MENU_SDI12) {   // al salir, serialTick imprime la pantalla nueva
    inSdi = false;
    return;
  }
  if (!inSdi || sdi12State != last) {
    inSdi = true;
    last = sdi12State;
    lastNeed = sdi12NeedMeasure;
    busyShown = false;
    lastTen = -1;
    sdi12SerialMenu();
    return;
  }
  if (sdi12State == SDI12_SENSOR && lastNeed != sdi12NeedMeasure) {
    if (sdi12NeedMeasure) { serEchoBreak(); Serial.printf("Midiendo sensor %c con a%c!...\r\n", sdi12CurAddr, sdi12UseConcurrent ? 'C' : 'M'); }
    else                  sdi12SerialSensor();     // termino la medicion
    lastNeed = sdi12NeedMeasure;
  }
  if (sdi12State == SDI12_SCANNING && sdi12ScanIndex / 10 != lastTen) {
    lastTen = sdi12ScanIndex / 10;
    serEchoBreak();
    Serial.printf("  %d/62 (encontrados: %d)\r\n", sdi12ScanIndex, sdi12Count);
  }
  bool pending = sdi12State == SDI12_SCANNING || sdi12State == SDI12_CHANGING ||
                 (sdi12State == SDI12_SENSOR && sdi12NeedMeasure);
  bool busy = wJob.type != WJOB_NONE || sdi12PinsBusy();
  if (pending && busy && !busyShown) {
    serEchoBreak();
    Serial.println(wJob.type != WJOB_NONE ? "Bus SDI-12 ocupado por la web: esperando..."
                                          : "GP6/GP7 ocupados por Sense-QC: esperando...");
    busyShown = true;
  }
  if (!busy) busyShown = false;
}

// ---------- Menu completo por el USB serie (0.1.9) ----------

// Cuantos separadores de datos (',' o ';') tiene una linea
int serSeparators(const String& s) {
  int n = 0;
  for (unsigned int i = 0; i < s.length(); i++) if (s.charAt(i) == ',' || s.charAt(i) == ';') n++;
  return n;
}

// Numero de opcion (de 1 a 4 cifras); -1 si no es un numero
int serNum(const String& s) {
  if (s.length() == 0 || s.length() > 4) return -1;
  for (unsigned int i = 0; i < s.length(); i++) if (!isDigit(s.charAt(i))) return -1;
  return (int)s.toInt();
}

// Valor escrito por serie, con coma o punto decimal; false si no es un numero
bool serParseNum(String s, float& out) {
  s.trim();
  s.replace(',', '.');
  if (s.length() == 0 || s.length() > 15) return false;
  int digits = 0, dots = 0;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (isDigit(c))    digits++;
    else if (c == '.') dots++;
    else if (i > 0 || (c != '-' && c != '+')) return false;   // signo solo al principio
  }
  if (digits == 0 || dots > 1) return false;
  out = s.toFloat();
  return true;
}

// Numero sin ceros de mas: 0.800 -> 0.8, 120.0 -> 120
void serFmt(char* b, size_t n, float v, int dec) {
  snprintf(b, n, "%.*f", dec, (double)v);
  if (strchr(b, '.')) {
    char* e = b + strlen(b) - 1;
    while (*e == '0') *e-- = 0;
    if (*e == '.') *e = 0;
  }
}

// Por que no se puede iniciar un test (pins = usa GP6/GP7) o la descarga;
// nullptr = se puede. Son las condiciones del boton OK de esas pantallas.
const char* serTestBlocked(bool pins) {
  if (inaFailed)             return "el INA228 no responde";
  if (anyTestRunning())      return "hay otra prueba en curso";
  if (pins && gp67BusySdi()) return "el bus SDI-12 esta usando GP6/GP7";
  return nullptr;
}

// Lo que se ve en la pantalla actual: si cambia, el menu serie la reimprime.
// Grafico y tabla son parte de Corriente; la seleccion del encoder no cuenta.
uint32_t serialScreenKey() {
  MenuState opt = currentState;
  if (opt == MENU_GRAPH_VIEW || opt == MENU_TABLE_VIEW) opt = MENU_CURRENT_VIEW;
  uint32_t k = 0;
  switch (opt) {
    case MENU_TESTER_SA:         k = (uint32_t)testerStateSA; break;
    case MENU_TESTER_WEATHER:    k = (uint32_t)testerStateWX; break;
    case MENU_BATTERY_DISCHARGE: k = (uint32_t)dischState;    break;
    case MENU_WIFI:              k = (wifiOn ? 1 : 0) + (wifiFailed ? 2 : 0); break;
    case MENU_CONFIG:            // editando un item, pidiendo RESET ALL o con valores nuevos
      k = (isEditingConfig ? 100UL + configSelection : (serCfgAskReset ? 50UL : 0UL)) + 1000UL * cfgVersion;
      break;
    default: break;
  }
  return ((uint32_t)opt << 24) | k;
}

// Imprime la pantalla actual
void serialScreen() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  switch (currentState) {
    case MENU_MAIN:              serialMainMenu();      break;
    case MENU_CURRENT_VIEW:
    case MENU_GRAPH_VIEW:
    case MENU_TABLE_VIEW:        serialCurrentScreen(); break;
    case MENU_TESTER_SA:         serialSaScreen();      break;
    case MENU_TESTER_WEATHER:    serialWxScreen();      break;
    case MENU_TESTER_SOIL:       serialSoilScreen();    break;
    case MENU_RAW_DATA:
      Serial.println("\r\n=== 5) Datos RAW ===");
      Serial.println("Cada 1 s: INA228, ADS1115 (A0 a A3 en V), bateria, entradas P1, P2 y UART_RX, y sensores");
      Serial.println("0) Volver al menu");
      break;
    case MENU_TEMP_HUM:
      Serial.println("\r\n=== 6) Temp & Hum ===");
      Serial.println("Cada 1 s: BME280 (referencia) y SHT30 con su diferencia dT y su estado:");
      Serial.printf("OK = dentro de +-%.0f C y +-%.0f %%, FUERA, NA = sin sensor, SIN_REF = sin BME280\r\n",
                    WX_TEMP_TOL, WX_HUM_TOL);
      Serial.println("0) Volver al menu");
      break;
    case MENU_UART:
      Serial.println("\r\n=== 7) UART Monitor ===");
      Serial.println("Se reenvia tal cual lo que llega por GP20 (115200 baud)");
      Serial.println("0) Volver al menu");
      break;
    case MENU_SDI12:             sdi12SerialMenu();     break;
    case MENU_BATTERY_DISCHARGE: serialDischScreen();   break;
    case MENU_CONFIG:
      if (isEditingConfig) serialConfigEdit();
      else if (serCfgAskReset) {
        Serial.println("\r\nRESET ALL: TODOS los valores de Config vuelven a los de fabrica");
        Serial.println("Escriba s para confirmar (otra cosa = cancelar)");
      } else serialConfigList();
      break;
    case MENU_PINOUT:            serialPinout();        break;
    case MENU_WIFI:              serialWifiScreen();    break;
  }
}

// Opcion que no existe en esta pantalla: avisar y repetirla
void serBad(const String& cmd) {
  Serial.printf("Opcion no valida: %s\r\n", cmd.c_str());
  serialScreen();
}

// Un comando del monitor serie. Cada numero hace lo mismo que el boton de esa
// pantalla, asi la pantalla sigue al monitor serie y al reves.
void serialCommand(String cmd) {
  cmd.trim();
  if (cmd.length() && !serKeyMode) { Serial.print("> "); Serial.println(cmd); }   // eco (tecla a tecla ya se vio)
  if (cmd.equalsIgnoreCase("menu")) {                              // desde cualquier pantalla
    if (currentState == MENU_MAIN) serialScreen();
    else                           goMainMenu();                   // como el boton del encoder
    return;
  }
  if (cmd == "?") cmd = "";                                        // ? = repetir la pantalla
  if (currentState == MENU_SDI12)  { sdi12SerialCommand(cmd); return; }
  if (cmd.length() == 0)           { serialScreen(); return; }     // Enter solo
  if (currentState == MENU_CONFIG) { serialConfigCommand(cmd); return; }
  int n = serNum(cmd);
  switch (currentState) {
    case MENU_MAIN:
      if (n >= 1 && n <= menuItems) {
        menuSelection = n - 1;                                     // como girar hasta ahi y OK
        if (menuSelection < menuTopIndex) menuTopIndex = menuSelection;
        else if (menuSelection >= menuTopIndex + MENU_VISIBLE) menuTopIndex = menuSelection - MENU_VISIBLE + 1;
        selectMenuItem();
      } else if (n == 0) serialScreen();                           // ya esta en el menu principal
      else serBad(cmd);
      break;
    case MENU_CURRENT_VIEW:
    case MENU_GRAPH_VIEW:
    case MENU_TABLE_VIEW:
      if (n == 1) {                                                // como en la web
        if (inaFailed)                        Serial.println("El INA228 no responde");
        else if (dischState == DISCH_RUNNING) Serial.println("Hay una descarga de bateria en curso: no se reinicia");
        else { resetRecording(); Serial.println("Medicion reiniciada"); }
      } else if (n == 2) {
        if (sampleCount > 0) serialSamplesDump();
        else                 Serial.println("Sin muestras grabadas");
      } else if (n == 0) goMainMenu();
      else serBad(cmd);
      break;
    case MENU_TESTER_SA:
    case MENU_TESTER_WEATHER: {
      bool testing = (currentState == MENU_TESTER_SA) ? testerStateSA == SA_TESTING : testerStateWX == WX_TESTING;
      if (n == 1) {
        const char* why = serTestBlocked(currentState == MENU_TESTER_SA);   // solo Sense-QC usa GP6/GP7
        if (testing)  Serial.println("Prueba en curso: espere el resultado (0 = cancelar)");
        else if (why) Serial.printf("No se puede iniciar: %s\r\n", why);
        else          handleConfirmButton();                       // iniciar / repetir
      } else if (n == 0) handleBackButton();                       // cancelar y volver al menu
      else serBad(cmd);
      break;
    }
    case MENU_BATTERY_DISCHARGE:
      if (n == 0) handleBackButton();                              // en curso: parar; si no: menu
      else if (n == 1 && dischState == DISCH_RUNNING) Serial.println("Descarga en curso (0 = parar)");
      else if (n == 1 && dischState == DISCH_IDLE) {
        const char* why = serTestBlocked(false);
        if (why) Serial.printf("No se puede iniciar: %s\r\n", why);
        else     handleConfirmButton();                            // iniciar
      } else if (n == 1) handleConfirmButton();                    // terminada: volver al inicio
      else serBad(cmd);
      break;
    case MENU_WIFI:
      if (n == 1)      handleConfirmButton();                      // encender / apagar la red
      else if (n == 0) goMainMenu();
      else             serBad(cmd);
      break;
    default:                                                       // Soil-QC, RAW, Temp & Hum, UART, Pinout
      if (n == 0) goMainMenu();
      else        serBad(cmd);
      break;
  }
}

// ----- Pantallas -----
void serialMainMenu() {
  static const char* const names[] = {"Corriente", "Sense-QC", "Weather-QC", "Soil-QC", "Datos RAW", "Temp & Hum",
                                      "UART Monitor", "SDI-12", "Descarga Bat", "Config", "Pinout", "WiFi"};
  char bat[24], run[80] = "";
  if (adsPresent) snprintf(bat, sizeof(bat), "%.2f V (%d %%)", batteryVoltage, batteryPercent);
  else            strcpy(bat, "sin dato");
  Serial.println("\r\n=== QC LemBot " FW_VERSION " (ESP32-C3): menu principal ===");
  Serial.printf("Bateria: %s | WiFi: %s | Pantalla: %s\r\n", bat,
                wifiOn ? "encendida" : wifiFailed ? "error" : "apagada", oledPresent ? "si" : "no");
  Serial.printf("INA228: %s | ADS1115: %s | BME280: %s | SHT30: %s\r\n", inaFailed ? "NO RESPONDE" : "ok",
                adsPresent ? "ok" : "no", bmePresent ? "ok" : "no", sht30Present ? "ok" : "no");
  if (isRecording)                 strcat(run, ", grabando corriente");
  if (testerStateSA == SA_TESTING) strcat(run, ", Sense-QC");
  if (testerStateWX == WX_TESTING) strcat(run, ", Weather-QC");
  if (dischState == DISCH_RUNNING) strcat(run, ", descarga de bateria");
  if (run[0]) Serial.printf("En curso: %s\r\n", run + 2);
  for (int i = 0; i < menuItems; i++) Serial.printf("%2d) %s\r\n", i + 1, names[i]);
  Serial.println("Numero + Enter = elegir | 0 = volver | Enter = repetir la pantalla | menu = este menu");
}

void serialCurrentScreen() {
  char a[16], b[16];
  Serial.println("\r\n=== 1) Corriente ===");
  if (inaFailed) {
    Serial.println("El INA228 no responde: revise el I2C (SDA GP8 / SCL GP9)");
  } else {
    serFmt(a, sizeof(a), CURRENT_START_THRESHOLD, 3);
    serFmt(b, sizeof(b), CURRENT_END_THRESHOLD, 3);
    Serial.println("Cada 0,5 s: I (actual), Imean (promedio), Imed (mediana), IMax e Imin en mA, V, mAh, Uso_h y Estado");
    Serial.printf("Graba desde I > %s mA hasta I < %s mA, MaxTime o Samples (Config); al terminar salen las muestras\r\n", a, b);
  }
  Serial.println("1) Reiniciar la medicion   2) Ver las muestras   0) Volver al menu");
}

void serialSaScreen() {
  char lo[16], hi[16], vr[16], vt[16];
  Serial.println("\r\n=== 2) Sense-QC ===");
  if (testerStateSA == SA_IDLE) {
    serFmt(lo, sizeof(lo), SA_CURR_MIN, 3);
    serFmt(hi, sizeof(hi), SA_CURR_MAX, 3);
    serFmt(vr, sizeof(vr), SA_VOLT_REF, 3);
    serFmt(vt, sizeof(vt), SA_VOLT_TOL * 100.0f, 2);
    Serial.println("Conecte la placa hija y envie 1");
    Serial.printf("Prueba de 5 s: I de %s a %s mA, A0 y A1 = %s V +-%s %%, P1 y P2 deben cambiar\r\n", lo, hi, vr, vt);
    const char* why = serTestBlocked(true);
    if (why) Serial.printf("Ahora no se puede iniciar: %s\r\n", why);
    Serial.println("1) Iniciar la prueba   0) Volver al menu");
  } else if (testerStateSA == SA_TESTING) {
    Serial.println("Prueba en curso (5 s): una linea por segundo");
    Serial.println("0) Cancelar y volver al menu");
  } else {
    String why = sa_failReason;
    why.trim();
    if (sa_passed) Serial.println("Resultado: PASS");
    else           Serial.printf("Resultado: FAIL (%s)\r\n", why.c_str());
    Serial.printf("I: %s;A0: %s;A1: %s;P1: %s;P2: %s\r\n", sa_currentOk ? "OK" : "X", sa_a0Ok ? "OK" : "X",
                  sa_a1Ok ? "OK" : "X", sa_pulse1Ok ? "OK" : "X", sa_pulse2Ok ? "OK" : "X");
    char line[120] = "";
    serAdd(line, sizeof(line), "I_mA", sa_current, 1);
    serAdd(line, sizeof(line), "A0_V", sa_a0v, 3);
    serAdd(line, sizeof(line), "A1_V", sa_a1v, 3);
    Serial.println(line);
    Serial.println("1) Repetir la prueba   0) Volver al menu");
  }
}

// Sense-QC en curso: lo mismo que la pantalla, una vez por segundo
void serialSaLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  unsigned long el = millis() - sa_testStart;
  char line[160] = "";
  serAdd(line, sizeof(line), "Prueba_pct", el >= SA_TEST_DURATION ? 100.0f : el * 100.0f / SA_TEST_DURATION, 0);
  serAdd(line, sizeof(line), "I",  sa_current, 1);
  serAdd(line, sizeof(line), "A0", sa_a0v, 3);
  serAdd(line, sizeof(line), "A1", sa_a1v, 3);
  serAdd(line, sizeof(line), "P1", digitalRead(PULSE1_PIN), 0);
  serAdd(line, sizeof(line), "P2", digitalRead(PULSE2_PIN), 0);
  Serial.println(line);
}

void serialWxScreen() {
  char lo[16], hi[16];
  Serial.println("\r\n=== 3) Weather-QC ===");
  if (testerStateWX == WX_IDLE) {
    serFmt(lo, sizeof(lo), SA_CURR_MIN, 3);
    serFmt(hi, sizeof(hi), SA_CURR_MAX, 3);
    Serial.println("Conecte la placa hija y envie 1");
    Serial.printf("Prueba de 4 s: I de %s a %s mA y el SHT30 contra el BME280: T +-%.0f C, H +-%.0f %%\r\n",
                  lo, hi, WX_TEMP_TOL, WX_HUM_TOL);
    const char* why = serTestBlocked(false);          // Weather-QC no usa GP6/GP7
    if (why) Serial.printf("Ahora no se puede iniciar: %s\r\n", why);
    Serial.println("1) Iniciar la prueba   0) Volver al menu");
  } else if (testerStateWX == WX_TESTING) {
    Serial.println("Prueba en curso (4 s): una linea por segundo");
    Serial.println("0) Cancelar y volver al menu");
  } else {
    String why = wx_failReason;
    why.trim();
    if (wx_passed) Serial.println("Resultado: PASS");
    else           Serial.printf("Resultado: FAIL (%s)\r\n", why.c_str());
    Serial.printf("I: %s;SHT: %s;T_H: %s\r\n", wx_currentOk ? "OK" : "X", wx_shtOk ? "OK" : "X", wx_thOk ? "OK" : "X");
    char line[120] = "";
    serAdd(line, sizeof(line), "BME_T", wx_bme_temp, 1);
    serAdd(line, sizeof(line), "SHT_T", wx_sht_temp, 1);
    serAdd(line, sizeof(line), "BME_H", wx_bme_hum, 0);
    serAdd(line, sizeof(line), "SHT_H", wx_sht_hum, 0);
    Serial.println(line);
    Serial.println("1) Repetir la prueba   0) Volver al menu");
  }
}

// Weather-QC en curso: lo mismo que la pantalla, una vez por segundo
void serialWxLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  unsigned long el = millis() - sa_testStart;
  char line[160] = "";
  serAdd(line, sizeof(line), "Prueba_pct", el >= 4000UL ? 100.0f : el * 100.0f / 4000.0f, 0);
  serAdd(line, sizeof(line), "I",     wx_current, 1);
  serAdd(line, sizeof(line), "BME_T", wx_bme_temp, 1);
  serAdd(line, sizeof(line), "BME_H", wx_bme_hum, 0);
  serAdd(line, sizeof(line), "SHT_T", wx_sht_temp, 1);
  serAdd(line, sizeof(line), "SHT_H", wx_sht_hum, 0);
  Serial.println(line);
}

void serialSoilScreen() {
  Serial.println("\r\n=== 4) Soil-QC (sonda DFM) ===");
  Serial.println("La sonda manda por este mismo puerto (115200) lineas con 12 humedades y 13 temperaturas");
  Serial.println("separadas por ',' o ';'. Con cada dato nuevo sale una linea con los promedios y extremos.");
  if (soil_dataReady) {
    Serial.printf("Ultimo dato, hace %lu s:\r\n", (millis() - lastSoilParse) / 1000);
    serialSoilLine();
  } else {
    Serial.println("Esperando datos de la sonda...");
  }
  Serial.println("0) Volver al menu");
}

// Lo que muestra la pantalla de Soil-QC: promedios y extremos
void serialSoilLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  float hs = 0, ts = 0;
  float hmin = soil_hum[0], hmax = soil_hum[0], tmin = soil_temp[0], tmax = soil_temp[0];
  for (int i = 0; i < 12; i++) { hs += soil_hum[i];  if (soil_hum[i]  < hmin) hmin = soil_hum[i];  if (soil_hum[i]  > hmax) hmax = soil_hum[i]; }
  for (int i = 0; i < 13; i++) { ts += soil_temp[i]; if (soil_temp[i] < tmin) tmin = soil_temp[i]; if (soil_temp[i] > tmax) tmax = soil_temp[i]; }
  char line[200] = "";
  serAdd(line, sizeof(line), "Hum_prom",  hs / 12.0f, 1);
  serAdd(line, sizeof(line), "Hmin",      hmin, 1);
  serAdd(line, sizeof(line), "Hmax",      hmax, 1);
  serAdd(line, sizeof(line), "Temp_prom", ts / 13.0f, 1);
  serAdd(line, sizeof(line), "Tmin",      tmin, 1);
  serAdd(line, sizeof(line), "Tmax",      tmax, 1);
  Serial.println(line);
}

void serialDischScreen() {
  char b[16];
  Serial.println("\r\n=== 9) Descarga Bat ===");
  if (dischState == DISCH_IDLE) {
    serFmt(b, sizeof(b), DISCH_CURR_LIMIT, 1);
    Serial.println("Conecte la bateria y la resistencia y envie 1");
    Serial.printf("Se corta sola con V < 3.0 V o I > %s mA (DischLim)\r\n", b);
    const char* why = serTestBlocked(false);
    if (why) Serial.printf("Ahora no se puede iniciar: %s\r\n", why);
    Serial.println("1) Iniciar la descarga   0) Volver al menu");
  } else if (dischState == DISCH_RUNNING) {
    Serial.println("Descarga en curso: una linea por segundo (t_s, V, I en mA, mAh, mWh)");
    Serial.println("0) Parar la descarga   (menu = cancelarla y volver al menu)");
  } else {
    float pct = BAT_CAPACITY_MAH > 0.0f ? disch_mAh / BAT_CAPACITY_MAH * 100.0f : NAN;
    serFmt(b, sizeof(b), BAT_CAPACITY_MAH, 0);
    if (isnan(pct)) Serial.println("Descarga terminada");
    else Serial.printf("Descarga terminada: %s (%.0f %% de %s mAh)\r\n",
                       pct >= 70.0f ? "BUENA" : pct >= 40.0f ? "REGULAR" : "MALA", pct, b);
    char line[160] = "";
    serAdd(line, sizeof(line), "mAh",        disch_mAh, 1);
    serAdd(line, sizeof(line), "mWh",        disch_mWh, 1);
    serAdd(line, sizeof(line), "Ipico_mA",   disch_peakCurrent, 1);
    serAdd(line, sizeof(line), "Duracion_s", (float)(disch_duration / 1000), 0);
    Serial.println(line);
    Serial.println("1) Volver al inicio   0) Volver al menu");
  }
}

// Descarga en curso: una linea por segundo
void serialDischLine() {
  serEchoBreak();                      // lo que se esta escribiendo, en otra linea
  char line[160] = "";
  serAdd(line, sizeof(line), "t_s", (float)(disch_duration / 1000), 0);
  serAdd(line, sizeof(line), "V",   disch_voltage, 3);
  serAdd(line, sizeof(line), "I",   disch_current, 1);
  serAdd(line, sizeof(line), "mAh", disch_mAh, 2);
  serAdd(line, sizeof(line), "mWh", disch_mWh, 2);
  Serial.println(line);
}

void serialConfigList() {
  char v[20];
  Serial.println("\r\n=== 10) Config (se guarda en la EEPROM) ===");
  for (int i = 0; i < configItems - 1; i++) {
    if (i == 12) strcpy(v, WIFI_BOOT_ON ? "ON" : "OFF");
    else         serFmt(v, sizeof(v), configValue(i), SER_CFG[i].dec);
    Serial.printf("%2d) %-12s %-8s %s\r\n", i + 1, SER_CFG[i].label, v, SER_CFG[i].desc);
  }
  Serial.printf("%2d) RESET ALL: todos los valores de fabrica\r\n", configItems);
  Serial.println("Numero = editar ese valor   0) Volver al menu");
}

// Editando un item (por serie o con OK en la pantalla)
void serialConfigEdit() {
  int i = configSelection;
  if (i < 0 || i >= configItems - 1) return;
  char v[20], d[20], lo[20], hi[20];
  if (i == 12) {
    strcpy(v, WIFI_BOOT_ON ? "ON" : "OFF");
    strcpy(d, DEF_WIFI_BOOT ? "ON" : "OFF");
  } else {
    serFmt(v, sizeof(v), configValue(i), SER_CFG[i].dec);
    serFmt(d, sizeof(d), SER_CFG[i].def, SER_CFG[i].dec);
  }
  Serial.printf("\r\nEditando %d) %s - %s: ahora %s, por defecto %s\r\n", i + 1, SER_CFG[i].label, SER_CFG[i].desc, v, d);
  if (i == 12) {
    Serial.println("Escriba ON u OFF (1 / 0)");
  } else {
    serFmt(lo, sizeof(lo), SER_CFG[i].lo, 2);
    serFmt(hi, sizeof(hi), SER_CFG[i].hi, 2);
    Serial.printf("Escriba el valor nuevo, de %s a %s (coma o punto decimal)\r\n", lo, hi);
  }
  Serial.println("d) Valor por defecto   -) Cancelar");
}

// Comandos de Config. "0" vuelve al menu sin pasar por BACK: en la pantalla,
// BACK sobre RESET ALL restaura todo.
void serialConfigCommand(const String& cmd) {
  if (isEditingConfig) {
    int i = configSelection;
    if (i < 0 || i >= configItems - 1) { isEditingConfig = false; return; }
    if (cmd == "-") { isEditingConfig = false; Serial.println("Sin cambios"); return; }
    if (cmd.equalsIgnoreCase("d")) {                 // como BACK al editar
      restoreOneDefault(i);
      isEditingConfig = false;
      Serial.println("Guardado el valor por defecto");
      return;
    }
    float v = 0;
    bool ok;
    if (i == 12) {
      ok = true;
      if (cmd.equalsIgnoreCase("on") || cmd == "1")       v = 1.0f;
      else if (cmd.equalsIgnoreCase("off") || cmd == "0") v = 0.0f;
      else ok = false;
    } else {
      ok = serParseNum(cmd, v) && v >= SER_CFG[i].lo && v <= SER_CFG[i].hi;
    }
    if (!ok) { Serial.printf("Valor no valido: %s\r\n", cmd.c_str()); serialConfigEdit(); return; }
    tempConfigValue = v;                             // como girar y OK
    applyConfigValue();
    isEditingConfig = false;
    Serial.println(i == 12 ? "Guardado en la EEPROM (vale desde el proximo arranque)" : "Guardado en la EEPROM");
    return;
  }
  if (serCfgAskReset) {
    serCfgAskReset = false;
    if (cmd.equalsIgnoreCase("s")) { restoreDefaults(); Serial.println("Valores de fabrica restaurados"); }
    else                           Serial.println("Cancelado: no se cambio nada");
    return;
  }
  int n = serNum(cmd);
  if (n >= 1 && n < configItems) {                   // como girar hasta el item y OK
    configSelection = n - 1;
    if (configSelection < configTopIndex) configTopIndex = configSelection;
    else if (configSelection >= configTopIndex + CONFIG_VISIBLE) configTopIndex = configSelection - CONFIG_VISIBLE + 1;
    isEditingConfig = true;
    loadTempConfigValue();
  } else if (n == configItems) {
    serCfgAskReset = true;                           // RESET ALL: pedir confirmacion
  } else if (n == 0) {
    goMainMenu();
  } else {
    serBad(cmd);
  }
}

void serialPinout() {
  Serial.println("\r\n=== 11) Pinout (ESP32-C3 SuperMini, placa del tester) ===");
  Serial.println("Conector de la placa (como el dibujo de la pantalla, con el circulo a la izquierda):");
  Serial.println("  GND   SDA   SCL   10      TX      RX1   RX2   RX3");
  Serial.println("  VCC   INA+  INA-  SDI_RX  SDI_TX  ADC3  ADC2  ADC1");
  Serial.println("GPIO:");
  Serial.println("  GP0  Encoder A            GP6  Pulse1 / SDI-12 RX");
  Serial.println("  GP1  Encoder B            GP7  Pulse2 / SDI-12 TX");
  Serial.println("  GP2  Boton BACK           GP8  SDA I2C (y LED RGB del C3 Pro)");
  Serial.println("  GP3  Boton CONFIRM        GP9  SCL I2C");
  Serial.println("  GP5  Boton del encoder    GP20 UART Monitor RX");
  Serial.println("  GP4, GP10 y GP21 libres");
  Serial.println("  Bateria: ADS1115 A3 (divisor 2:1)");
  Serial.println("0) Volver al menu");
}

void serialWifiScreen() {
  Serial.println("\r\n=== 12) WiFi / Web ===");
  Serial.printf("Red:   %s\r\n", apName.c_str());
  Serial.printf("Clave: %s\r\n", AP_PASS[0] ? AP_PASS : "(sin clave)");
  Serial.printf("IP:    %s (el telefono abre la pagina solo al conectarse)\r\n", AP_IP.toString().c_str());
  if (wifiOn)          Serial.printf("Estado: encendida - %u conectado(s)\r\n", (unsigned)WiFi.softAPgetStationNum());
  else if (wifiFailed) Serial.println("Estado: error, no se pudo crear la red");
  else                 Serial.println("Estado: apagada");
  Serial.printf("Al arrancar: %s (Config > WiFi inicio)%s\r\n", WIFI_BOOT_ON ? "ON" : "OFF",
                oledPresent ? "" : "; sin pantalla se enciende siempre");
  Serial.printf("Firmware %s en %s. Actualizar por WiFi: pagina web > Equipo > Actualizar firmware\r\n",
                FW_VERSION, otaPartRun ? otaPartRun->label : "?");
  Serial.println(wifiOn ? "1) Apagar la red   0) Volver al menu" : "1) Encender la red   0) Volver al menu");
}

// ---------- Encabezado del menu serie (0.1.10) ----------

// Version del firmware y como se usa el menu
void serialBanner() {
  Serial.println();
  Serial.println("##########################################################");
  Serial.println("  QC LemBot - firmware " FW_VERSION " (ESP32-C3 SuperMini)");
  Serial.println("  Menu por este puerto: escriba el numero y pulse Enter");
  Serial.println("  menu = menu principal | Enter = repetir | 0 = volver");
  Serial.println("##########################################################");
}

// Se abrio el monitor serie: encabezado y pantalla actual
void serialHello() {
  serEchoBreak();
  serialBanner();
  serialScreen();
}

// Tecla a tecla, lo que se va escribiendo queda en la linea de la terminal.
// Si mientras tanto sale otra cosa (lineas de datos, una pantalla nueva, el
// UART Monitor), primero se baja de linea y despues se vuelve a mostrar lo
// escrito, para que no quede pegado ("0BME_T: ...").
void serEchoBreak() {
  if (serKeyMode && soilBuffer.length() && !serEchoCut) {
    Serial.print("\r\n");
    serEchoCut = true;
  }
}

void serEchoRedraw() {
  if (!serEchoCut) return;
  serEchoCut = false;
  if (serKeyMode && soilBuffer.length()) Serial.print(soilBuffer);
}

// El C3 no recibe la senal DTR, pero la PC pide datos al equipo (tokens IN del
// endpoint de la consola) solo mientras un programa tiene el puerto abierto.
// Devuelve true si llego alguno desde la ultima vez (y borra la marca).
bool usbInToken() {
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  if (usb_serial_jtag_ll_get_intraw_mask() & USB_SERIAL_JTAG_INTR_TOKEN_REC_IN_EP1) {
    usb_serial_jtag_ll_clr_intsts_mask(USB_SERIAL_JTAG_INTR_TOKEN_REC_IN_EP1);
    return true;
  }
#endif
  return false;
}

// Se abrio un monitor serie? Cuando la PC vuelve a leer el puerto se imprimen
// el encabezado y la pantalla actual (salvo si llega o recien llego un
// comando: lo que sale es su respuesta).
//  - Un token IN es la PC pidiendo datos: el puerto esta abierto.
//  - Lo normal es que la PC los pida sin parar mientras el puerto esta
//    abierto, aunque el equipo no tenga nada que enviar. Se comprueba una vez,
//    en el menu principal (alli no se mide nada): con el buffer vacio, 3 ms
//    para que salga lo que quedaba y otros 3 ms en que ya no sale nada. Si
//    llegan tokens, 2 s sin tokens = puerto cerrado.
//  - Mientras no se compruebe, solo cuenta como cerrado que lo que se
//    imprime no salga (Serial = false: nadie lo lee).
void serialHostTick() {
  static bool reading = true;              // el arranque ya imprimio el encabezado
  static bool pollIdle = false;            // la PC pide datos aunque no haya nada que enviar
  static unsigned long lastTok = 0, lastTry = 0;
  unsigned long now = millis();
  bool tok = usbInToken();
  if (tok) lastTok = now;
  if (!pollIdle && currentState == MENU_MAIN && now - lastTry >= 2000UL) {
    lastTry = now;
    if (serTxCap > 0 && Serial.availableForWrite() >= serTxCap) {
      usbInToken(); delay(3);              // sale lo que quedaba en el FIFO del USB
      usbInToken(); delay(3);              // aqui ya no hay datos que enviar
      if (usbInToken() && Serial.availableForWrite() >= serTxCap) {
        pollIdle = true;
        tok = true;
        now = millis();
        lastTok = now;
      }
    }
  }
  if (tok) {
    if (!reading) {
      reading = true;
      if (now - serLastRx > 1000UL && !Serial.available()) serialHello();
    }
  } else if (reading && (pollIdle ? now - lastTok > 2000UL : !Serial)) {
    reading = false;
  }
}

// =====================================================================
//  PORTAL WEB: red propia LemPDA-XXXX, portal cautivo y API JSON.
//  La red arranca segun Config > "WiFi inicio" (apagada por defecto) y siempre
//  encendida si no hay pantalla. El menu "12: WiFi" la enciende o la apaga.
// =====================================================================
#include "index_html.h"      // pagina web (PAGE)

// ---------- SDI-12: lectura de una linea (aviso de fin de aM!) ----------
String sdi12ReadLine(uint16_t waitMs) {
  String resp = "";
  unsigned long t0 = millis();
  while (millis() - t0 < waitMs) {
    int ch = sdi12ReadChar(waitMs - (millis() - t0));
    if (ch < 0 || ch == '\n') break;
    if (ch == '\r') continue;
    if (ch >= ' ' && ch < 127) resp += (char)ch;
    if (resp.length() >= 80) break;
  }
  resp.trim();
  return resp;
}

// En el C3 el bus SDI-12 comparte GP6/GP7 con Pulse1/Pulse2: mientras corre
// Sense-QC no se usa el bus (Weather-QC no usa esos pines)
bool sdi12PinsBusy() {
  return testerStateSA == SA_TESTING;
}

// La pantalla esta usando el bus SDI-12 (escaneo, medicion o cambio de ID)
bool sdi12OledBusy() {
  return currentState == MENU_SDI12 &&
         (sdi12State == SDI12_SCANNING || sdi12State == SDI12_CHANGING ||
          (sdi12State == SDI12_SENSOR && sdi12NeedMeasure));
}

// ---------- tareas SDI-12 de la web (por pasos, igual que el gestor S2) ----------
int wFindSensor(char a) {
  for (int i = 0; i < wNSensors; i++) if (wSensors[i].addr == a) return i;
  return -1;
}

void wFinishJob(const String& msg, bool err) {
  wLastMsg = msg;
  wLastErr = err;
  wJob.type = WJOB_NONE;
  wJob.target = 0;
  sdi12ReleaseIfIdle();            // GP6/GP7 vuelven a Pulse1/Pulse2 (salvo que la pantalla siga en SDI-12)
}

void wRebuildList() {
  WSensor old[WEB_MAX_SENSORS];
  int nOld = wNSensors;
  for (int i = 0; i < nOld; i++) old[i] = wSensors[i];
  wNSensors = 0;
  for (int f = 0; f < wScanCount && wNSensors < WEB_MAX_SENSORS; f++) {
    WSensor s;
    s.addr = wScanFound[f];
    for (int i = 0; i < nOld; i++) if (old[i].addr == s.addr) { s = old[i]; break; }
    wSensors[wNSensors++] = s;
  }
}

void wReadInfo(int idx) {
  String r = sdi12Command(String(wSensors[idx].addr) + "I!", 400);
  if (r.length() > 1 && r.charAt(0) == wSensors[idx].addr) wSensors[idx].info = r.substring(1);
}

void wStoreMeas() {
  int idx = wFindSensor(wJob.target);
  if (idx < 0) return;
  WMeas& m = (wJob.mode == 'C') ? wSensors[idx].c : wSensors[idx].m;
  m.n   = wJob.n;
  m.t   = wJob.t;
  m.at  = millis() / 1000;
  m.raw = wJob.raw;
}

void wJobStep() {
  if (wJob.type == WJOB_NONE) return;
  if (!sdi12Active) sdi12Begin();  // toma GP6/GP7 para el bus

  if (wJob.type == WJOB_SCAN) {
    if (wJob.phase == 0) {
      char a = sdi12AddrAt(wJob.i);
      if (sdi12Probe(a)) wScanFound[wScanCount++] = a;
      if (++wJob.i >= SDI12_NUM_ADDR) { wRebuildList(); wJob.phase = 1; wJob.k = 0; }
      return;
    }
    if (wJob.k < wNSensors) {
      if (wSensors[wJob.k].info.length() == 0) wReadInfo(wJob.k);
      wJob.k++;
      return;
    }
    String msg = wNSensors == 1 ? "1 sensor encontrado" : String(wNSensors) + " sensores encontrados";
    if (wScanCount > WEB_MAX_SENSORS) msg += " (se muestran " + String(WEB_MAX_SENSORS) + ")";
    wFinishJob(msg, false);
    return;
  }

  if (wJob.type == WJOB_INFO) {
    int idx = wFindSensor(wJob.target);
    if (idx >= 0) wReadInfo(idx);
    wFinishJob(idx >= 0 && wSensors[idx].info.length() ? String("Identificación de ") + wJob.target + " leída"
                                                        : String("El sensor ") + wJob.target + " no respondió a aI!", idx < 0);
    return;
  }

  if (wJob.type == WJOB_MEASURE) {
    if (wJob.phase == 0) {                       // enviar aC! o aM!
      String r = sdi12Command(String(wJob.target) + wJob.mode + "!", 400);
      bool ok = r.length() >= 5 && r.charAt(0) == wJob.target;
      if (!ok && wJob.mode == 'C') {
        int idx = wFindSensor(wJob.target);
        if (idx >= 0) { wSensors[idx].c.n = -2; wSensors[idx].c.raw = ""; }
        wJob.mode = 'M';                         // sin aC!: se mide con aM!
        return;
      }
      if (!ok) { wFinishJob(String("El sensor ") + wJob.target + " no respondió a a" + wJob.mode + "!", true); return; }
      wJob.t = r.substring(1, 4).toInt();
      wJob.n = r.substring(4).toInt();
      wJob.raw = "";
      wJob.waitStart = millis();
      wJob.waitMs = (unsigned long)min(wJob.t, WEB_MAX_WAIT_S) * 1000UL + 150UL;
      wJob.phase = 1;
      return;
    }
    if (wJob.phase == 1) {                       // esperar sin bloquear
      bool ready = millis() - wJob.waitStart >= wJob.waitMs;
      if (!ready && wJob.mode == 'M' && digitalRead(SDI12_RX_PIN) != SDI12_RX_MARK) {
        String sr = sdi12ReadLine(60);           // aviso "a<CR><LF>" de fin de aM!
        ready = sr.length() > 0 && sr.charAt(0) == wJob.target;
      }
      if (ready) { wJob.phase = 2; wJob.k = 0; }
      return;
    }
    String dr = sdi12Command(String(wJob.target) + "D" + String(wJob.k) + "!", 900);
    String body = (dr.length() > 1 && dr.charAt(0) == wJob.target) ? dr.substring(1) : "";
    bool hasValues = body.indexOf('+') >= 0 || body.indexOf('-') >= 0;
    if (hasValues) wJob.raw += body;
    if (hasValues && ++wJob.k <= 9) return;
    wStoreMeas();
    if (wJob.both && wJob.mode == 'C') { wJob.mode = 'M'; wJob.phase = 0; return; }
    wFinishJob(String("Medición de ") + wJob.target + " lista", false);
    return;
  }

  if (wJob.type == WJOB_CHID) {
    char oldA = wJob.target, newA = wJob.newAddr;
    if (sdi12Probe(newA))  { wFinishJob(String("El ID ") + newA + " ya está en uso", true); return; }
    if (!sdi12Probe(oldA)) { wFinishJob(String("El sensor ") + oldA + " no responde", true); return; }
    sdi12Command(String(oldA) + "A" + newA + "!", 400);
    bool newOk = sdi12Probe(newA);
    bool oldGone = !sdi12Probe(oldA);
    if (!newOk) { wFinishJob(String("No se pudo cambiar el ID de ") + oldA, true); return; }
    int idx = wFindSensor(oldA);
    if (idx >= 0) wSensors[idx].addr = newA;
    for (int a = 0; a < wNSensors; a++)
      for (int b = a + 1; b < wNSensors; b++)
        if (sdi12IndexOf(wSensors[b].addr) < sdi12IndexOf(wSensors[a].addr)) { WSensor t = wSensors[a]; wSensors[a] = wSensors[b]; wSensors[b] = t; }
    wFinishJob(String("ID cambiado: ") + oldA + " -> " + newA + (oldGone ? "" : " (la dirección anterior aún responde)"), false);
    return;
  }
}

String wJobText(int& p, int& t) {
  p = 0; t = 0;
  switch (wJob.type) {
    case WJOB_SCAN:
      if (wJob.phase == 0) { p = wJob.i; t = SDI12_NUM_ADDR; return "Escaneando " + String(wJob.i) + "/62"; }
      p = wJob.k; t = wNSensors;
      return "Leyendo identificación " + String(min(wJob.k + 1, wNSensors)) + "/" + String(wNSensors);
    case WJOB_INFO:    return String("Leyendo aI! de ") + wJob.target;
    case WJOB_CHID:    return String("Cambiando ID ") + wJob.target + " -> " + wJob.newAddr;
    case WJOB_MEASURE: {
      String m = String("a") + wJob.mode + "!";
      if (wJob.phase == 0) return "Enviando " + m + " a " + wJob.target;
      if (wJob.phase == 1) {
        p = millis() - wJob.waitStart; t = wJob.waitMs;
        long rest = ((long)wJob.waitMs - p) / 1000;
        return "Midiendo " + m + " en " + wJob.target + ": faltan " + String(max(rest, 0L)) + " s";
      }
      return "Leyendo datos " + m + " (aD" + String(wJob.k) + "!) de " + wJob.target;
    }
    default: return "";
  }
}

// ---------- JSON ----------
String jsonEsc(const String& s) {
  String o;
  o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

// Numero JSON; NaN/inf -> null (JSON no admite NaN)
void jNum(String& j, float v, int dec) {
  if (isnan(v) || isinf(v)) j += "null";
  else j += String(v, dec);
}

float useHours() {
  unsigned long el = millis() - estStartTime;
  if (estMAh <= 0.002f || el <= 5000UL) return NAN;
  float rate = estMAh / (el / 3600000.0f);          // mAh por hora
  if (rate <= 0.0001f) return NAN;
  return BAT_CAPACITY_MAH / rate;
}

String buildDataJson() {
  float median = 0, avg = 0;
  bool statsOk = false;
  computeCurrentStats(median, avg, statsOk);
  unsigned long now = millis();
  String j;
  j.reserve(3000);
  j += "{\"fw\":\"" FW_VERSION "\",\"up\":"; j += now / 1000;
  j += ",\"ap\":\""; j += apName; j += "\",\"cl\":"; j += (unsigned int)WiFi.softAPgetStationNum();
  j += ",\"heap\":"; j += (unsigned long)ESP.getFreeHeap();
  // Actualizacion por WiFi: particion en uso, si el firmware aun no se
  // confirmo, si este arranque viene de una OTA y el tamano maximo del .bin
  j += ",\"ota\":{\"p\":\""; j += otaPartRun ? otaPartRun->label : "";
  j += "\",\"pend\":"; j += otaPendiente ? "true" : "false";
  j += ",\"boot\":"; j += otaArranque ? "true" : "false";
  j += ",\"max\":"; j += (unsigned long)(otaPartNext ? otaPartNext->size : 0);
  j += "}";
  j += ",\"sdib\":"; j += gp67BusySdi() ? "true" : "false";   // el bus SDI-12 tiene GP6/GP7
  j += ",\"err\":\""; if (inaFailed) j += "El INA228 no responde: revise el I2C (SDA GP8 / SCL GP9). La medición de corriente y los tests están detenidos; el gestor SDI-12 funciona."; j += "\"";

  // Bateria: v = null si no hay ADS1115 (la bateria se mide en su A3)
  j += ",\"bat\":{\"v\":"; jNum(j, batteryVoltage, 3); j += ",\"p\":"; j += batteryPercent; j += "}";

  j += ",\"cur\":{\"i\":"; jNum(j, inaFailed ? NAN : currentCurrent, 3);
  j += ",\"med\":"; jNum(j, statsOk ? median : NAN, 2);
  j += ",\"max\":"; jNum(j, max_current_mA > 0.0f ? max_current_mA : NAN, 2);
  j += ",\"min\":"; jNum(j, min_current_mA > 0.0f ? min_current_mA : NAN, 3);
  j += ",\"v\":";   jNum(j, inaFailed ? NAN : currentVoltage, 3);
  j += ",\"mah\":"; jNum(j, inaFailed ? NAN : estMAh, 2);
  j += ",\"avg\":"; jNum(j, statsOk ? avg : NAN, 2);
  j += ",\"use\":"; jNum(j, useHours(), 1);
  j += ",\"st\":\""; j += isRecording ? (endingRecording ? "fin" : "rec") : (recordingComplete ? "done" : "wait"); j += "\"";
  j += ",\"n\":"; j += sampleCount;
  j += ",\"oc\":"; j += currentCurrent > OC_THRESHOLD ? "true" : "false";
  j += ",\"paused\":"; j += dischState == DISCH_RUNNING ? "true" : "false";
  j += ",\"thS\":"; jNum(j, CURRENT_START_THRESHOLD, 2);
  j += ",\"thO\":"; jNum(j, OC_THRESHOLD, 1);
  j += "}";

  j += ",\"env\":{\"bt\":"; jNum(j, bmePresent ? envBmeT : NAN, 1);
  j += ",\"bh\":"; jNum(j, bmePresent ? envBmeH : NAN, 0);
  j += ",\"bp\":"; jNum(j, bmePresent ? envBmeP : NAN, 0);
  j += ",\"s30t\":"; jNum(j, sht30Present ? envS30T : NAN, 1);
  j += ",\"s30h\":"; jNum(j, sht30Present ? envS30H : NAN, 0);
  j += ",\"age\":"; j += envAt ? (long)((now - envAt) / 1000) : -1L;
  j += "}";

  j += ",\"ads\":";
  if (adsPresent) {
    j += "[";
    for (int ch = 0; ch < 4; ch++) { if (ch) j += ','; jNum(j, adsV[ch], 4); }
    j += "]";
  } else j += "null";
  j += ",\"p1\":"; j += gpioP1 ? 1 : 0;
  j += ",\"p2\":"; j += gpioP2 ? 1 : 0;
  j += ",\"urx\":"; j += gpioUrx ? 1 : 0;

  j += ",\"uart\":[";
  for (int i = 0; i < UART_BUF_LINES; i++) {
    if (i) j += ',';
    j += '"'; j += jsonEsc(String(uartLines[i])); j += '"';
  }
  j += "]";

  j += ",\"soil\":{\"ok\":"; j += soil_dataReady ? "true" : "false";
  j += ",\"age\":"; j += soil_dataReady ? (long)((now - lastSoilParse) / 1000) : -1L;
  j += ",\"h\":["; for (int i = 0; i < 12; i++) { if (i) j += ','; jNum(j, soil_hum[i], 1); }
  j += "],\"t\":["; for (int i = 0; i < 13; i++) { if (i) j += ','; jNum(j, soil_temp[i], 1); }
  j += "]}";

  unsigned long el = now - sa_testStart;
  j += ",\"sa\":{\"st\":\""; j += testerStateSA == SA_TESTING ? "test" : (testerStateSA == SA_RESULT ? "res" : "idle"); j += "\"";
  j += ",\"prog\":"; j += testerStateSA == SA_TESTING ? (int)min(100UL, el * 100UL / SA_TEST_DURATION) : 0;
  j += ",\"pass\":"; j += sa_passed ? "true" : "false";
  j += ",\"why\":\""; j += jsonEsc(sa_failReason); j += "\"";
  j += ",\"i\":"; jNum(j, sa_current, 1); j += ",\"a0\":"; jNum(j, sa_a0v, 3); j += ",\"a1\":"; jNum(j, sa_a1v, 3);
  j += ",\"ok\":["; j += sa_currentOk ? 1 : 0; j += ','; j += sa_a0Ok ? 1 : 0; j += ','; j += sa_a1Ok ? 1 : 0;
  j += ','; j += sa_pulse1Ok ? 1 : 0; j += ','; j += sa_pulse2Ok ? 1 : 0; j += "]}";

  j += ",\"wx\":{\"st\":\""; j += testerStateWX == WX_TESTING ? "test" : (testerStateWX == WX_RESULT ? "res" : "idle"); j += "\"";
  j += ",\"prog\":"; j += testerStateWX == WX_TESTING ? (int)min(100UL, el * 100UL / 4000UL) : 0;
  j += ",\"pass\":"; j += wx_passed ? "true" : "false";
  j += ",\"why\":\""; j += jsonEsc(wx_failReason); j += "\"";
  j += ",\"i\":"; jNum(j, wx_current, 1);
  j += ",\"bt\":"; jNum(j, wx_bme_temp, 1); j += ",\"bh\":"; jNum(j, wx_bme_hum, 0);
  j += ",\"tt\":"; jNum(j, wx_sht_temp, 1); j += ",\"th\":"; jNum(j, wx_sht_hum, 0);
  j += ",\"ok\":["; j += wx_currentOk ? 1 : 0; j += ','; j += wx_shtOk ? 1 : 0; j += ','; j += wx_thOk ? 1 : 0; j += "]}";

  j += ",\"dis\":{\"st\":\""; j += dischState == DISCH_RUNNING ? "run" : (dischState == DISCH_DONE ? "done" : "idle"); j += "\"";
  j += ",\"v\":"; jNum(j, disch_voltage, 3); j += ",\"i\":"; jNum(j, disch_current, 1);
  j += ",\"mah\":"; jNum(j, disch_mAh, 2); j += ",\"mwh\":"; jNum(j, disch_mWh, 1);
  j += ",\"s\":"; j += disch_duration / 1000; j += ",\"pk\":"; jNum(j, disch_peakCurrent, 1);
  j += ",\"pct\":"; jNum(j, BAT_CAPACITY_MAH > 0 ? disch_mAh / BAT_CAPACITY_MAH * 100.0f : NAN, 0);
  j += "}}";
  return j;
}

String buildSamplesJson() {
  String j;
  j.reserve(64 + sampleCount * 30);
  j += "{\"n\":"; j += sampleCount;
  j += ",\"t\":["; for (int i = 0; i < sampleCount; i++) { if (i) j += ','; jNum(j, recordedTimes[i] / 1000.0f, 1); }
  j += "],\"i\":["; for (int i = 0; i < sampleCount; i++) { if (i) j += ','; jNum(j, recordedCurrents[i], 3); }
  j += "],\"q\":["; for (int i = 0; i < sampleCount; i++) { if (i) j += ','; jNum(j, recordedMAh[i], 3); }
  j += "]}";
  return j;
}

void wMeasJson(String& j, const WMeas& m) {
  j += "{\"n\":"; j += m.n;
  j += ",\"t\":"; j += m.t;
  j += ",\"at\":"; j += m.at;
  j += ",\"raw\":\""; j += jsonEsc(m.raw); j += "\"}";
}

String buildSdiJson() {
  int p, t;
  String txt = wJobText(p, t);
  String j;
  j.reserve(1024 + wNSensors * 400);
  j += "{\"up\":"; j += millis() / 1000;
  j += ",\"ap\":\""; j += apName; j += "\"";
  j += ",\"busy\":"; j += wJob.type != WJOB_NONE ? "true" : "false";
  j += ",\"dev\":"; j += sdi12OledBusy() || sdi12PinsBusy() ? "true" : "false";
  j += ",\"a\":\""; if (wJob.target) j += wJob.target; j += "\"";
  j += ",\"p\":"; j += p; j += ",\"t\":"; j += t;
  j += ",\"txt\":\""; j += jsonEsc(txt); j += "\"";
  j += ",\"msg\":\""; j += jsonEsc(wLastMsg); j += "\"";
  j += ",\"err\":"; j += wLastErr ? "true" : "false";
  j += ",\"sensors\":[";
  for (int i = 0; i < wNSensors; i++) {
    if (i) j += ',';
    j += "{\"a\":\""; j += wSensors[i].addr; j += "\"";
    j += ",\"i\":\""; j += jsonEsc(wSensors[i].info); j += "\"";
    j += ",\"c\":"; wMeasJson(j, wSensors[i].c);
    j += ",\"m\":"; wMeasJson(j, wSensors[i].m);
    j += "}";
  }
  j += "]}";
  return j;
}

String buildCfgJson() {
  String j = "{";
  j += "\"start\":";   jNum(j, CURRENT_START_THRESHOLD, 3);
  j += ",\"end\":";    jNum(j, CURRENT_END_THRESHOLD, 3);
  j += ",\"period\":"; jNum(j, SAMPLE_PERIOD / 1000.0f, 2);
  j += ",\"maxt\":";   jNum(j, MAX_RECORD_TIME / 1000.0f, 1);
  j += ",\"oc\":";     jNum(j, OC_THRESHOLD, 2);
  j += ",\"samples\":"; j += MAX_SAMPLES_CONFIG;
  j += ",\"bat\":";    jNum(j, BAT_CAPACITY_MAH, 0);
  j += ",\"vref\":";   jNum(j, SA_VOLT_REF, 3);
  j += ",\"vtol\":";   jNum(j, SA_VOLT_TOL * 100.0f, 2);
  j += ",\"imin\":";   jNum(j, SA_CURR_MIN, 3);
  j += ",\"imax\":";   jNum(j, SA_CURR_MAX, 2);
  j += ",\"dlim\":";   jNum(j, DISCH_CURR_LIMIT, 1);
  j += ",\"wifi\":";   j += WIFI_BOOT_ON ? 1 : 0;
  j += "}";
  return j;
}

// ---------- handlers HTTP ----------
void webJson(int code, const String& body) {
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(code, "application/json; charset=utf-8", body);
}
void webOk() { webJson(200, "{\"ok\":true}"); }
void webErr(int code, const String& msg) { webJson(code, "{\"ok\":false,\"err\":\"" + jsonEsc(msg) + "\"}"); }

bool inaGuard() {
  if (!inaFailed) return false;
  webErr(503, "El INA228 no responde: la medición y los tests están detenidos");
  return true;
}

void hRoot() {
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send_P(200, "text/html; charset=utf-8", PAGE);
}

void hData() {
  if (webServer.hasArg("sen")) {         // pestana Sensores abierta: leerlos
    if (millis() - webSenHit > WEB_ACTIVE_MS) { webTAds = 0; webTEnv = 0; }   // refresco inmediato
    webSenHit = millis();
  }
  webJson(200, buildDataJson());
}

void hSamples() { webJson(200, buildSamplesJson()); }

void hCurReset() {
  if (inaGuard()) return;
  if (dischState == DISCH_RUNNING) { webErr(409, "Hay una descarga de batería en curso"); return; }
  resetRecording();
  webOk();
}

bool anyTestRunning() {
  return testerStateSA == SA_TESTING || testerStateWX == WX_TESTING || dischState == DISCH_RUNNING;
}

void hTest() {
  if (inaGuard()) return;
  if (anyTestRunning()) { webErr(409, "Ya hay una prueba en curso"); return; }
  String t = webServer.arg("t");
  if (t == "sa") {
    // Sense-QC lee Pulse1/Pulse2 en GP6/GP7, los pines del bus SDI-12
    if (gp67BusySdi()) { webErr(409, "El bus SDI-12 está usando GP6/GP7 (tarea web o pantalla en el menú SDI-12): espere o salga de ese menú"); return; }
    pinsToTestInputs();                  // GP6/GP7 como entradas (antes los pudo usar el SDI-12)
    testerStateSA = SA_TESTING;
    sa_testStart  = millis();
    sa_pulseReset = true;
    sa_passed     = false;
    sa_failReason = "";
  } else if (t == "wx") {
    testerStateWX = WX_TESTING;
    sa_testStart  = millis();
    wx_passed     = false;
    wx_failReason = "";
  } else { webErr(400, "Prueba desconocida"); return; }
  webOk();
}

void hDisch() {
  if (inaGuard()) return;
  String op = webServer.arg("op");
  if (op == "start") {
    if (anyTestRunning()) { webErr(409, "Ya hay una prueba en curso"); return; }
    if (isRecording) { stopRecording(); endingRecording = false; }
    dischState        = DISCH_RUNNING;
    disch_startTime   = millis();
    disch_lastSample  = millis();
    disch_mAh         = 0;
    disch_mWh         = 0;
    disch_peakCurrent = 0;
    inaResetAcc();
  } else if (op == "stop") {
    if (dischState == DISCH_RUNNING) dischState = DISCH_DONE;
  } else { webErr(400, "Operación desconocida"); return; }
  webOk();
}

void hCfgGet() { webJson(200, buildCfgJson()); }

// Lee un parametro numerico de la peticion; false si no vino o no es valido
bool cfgArg(const char* key, float& out, float lo, float hi) {
  if (!webServer.hasArg(key)) return false;
  String s = webServer.arg(key);
  s.trim();
  if (s.length() == 0) return false;
  float v = s.toFloat();
  if (isnan(v) || v < lo || v > hi) return false;
  out = v;
  return true;
}

void hCfgSet() {
  float v;
  int oldSamples = MAX_SAMPLES_CONFIG;
  if (cfgArg("start", v, 0, 100000))  CURRENT_START_THRESHOLD = v;
  if (cfgArg("end", v, 0, 100000))    CURRENT_END_THRESHOLD   = v;
  if (cfgArg("period", v, 0.1f, 3600)) SAMPLE_PERIOD          = (unsigned long)(v * 1000.0f);
  if (cfgArg("maxt", v, 1, 86400))    MAX_RECORD_TIME         = (unsigned long)(v * 1000.0f);
  if (cfgArg("oc", v, 0, 100000))     OC_THRESHOLD            = v;
  if (cfgArg("samples", v, 10, 2000)) MAX_SAMPLES_CONFIG      = (int)v;
  if (cfgArg("bat", v, 1, 1000000))   BAT_CAPACITY_MAH        = v;
  if (cfgArg("vref", v, 0, 10))       SA_VOLT_REF             = v;
  if (cfgArg("vtol", v, 0, 100))      SA_VOLT_TOL             = v / 100.0f;
  if (cfgArg("imin", v, 0, 100000))   SA_CURR_MIN             = v;
  if (cfgArg("imax", v, 0, 100000))   SA_CURR_MAX             = v;
  if (cfgArg("dlim", v, 0, 100000))   DISCH_CURR_LIMIT        = v;
  if (cfgArg("wifi", v, 0, 1))        WIFI_BOOT_ON            = v > 0.5f;
  if (MAX_SAMPLES_CONFIG != oldSamples) {
    reallocArrays();
    if (!inaFailed) resetRecording();
  }
  saveConfig();
  webOk();
}

void hCfgReset() {
  restoreDefaults();                // incluye reallocArrays() y saveConfig()
  if (!inaFailed) resetRecording();
  webOk();
}

// SDI-12 desde la web
bool wBusy() {
  if (wJob.type != WJOB_NONE) { webErr(409, "Ocupado: espere a que termine la operación en curso"); return true; }
  if (sdi12OledBusy())        { webErr(409, "El equipo está usando el bus SDI-12 desde su pantalla"); return true; }
  if (sdi12PinsBusy())        { webErr(409, "Hay una prueba (Sense-QC) usando GP6/GP7, los pines del bus SDI-12"); return true; }
  return false;
}

bool wArgSensor(char& a) {
  String s = webServer.arg("a");
  a = s.length() == 1 ? s.charAt(0) : 0;
  if (sdi12IndexOf(a) < 0 || wFindSensor(a) < 0) { webErr(400, "Sensor no válido: escanee de nuevo"); return false; }
  return true;
}

void hSdi() { webJson(200, buildSdiJson()); }

void hSdiScan() {
  if (wBusy()) return;
  wJob = WJob();
  wJob.type = WJOB_SCAN;
  wScanCount = 0;
  wLastMsg = "";
  webOk();
}

void hSdiInfo() {
  char a;
  if (wBusy() || !wArgSensor(a)) return;
  wJob = WJob();
  wJob.type = WJOB_INFO;
  wJob.target = a;
  webOk();
}

void hSdiMeasure() {
  char a;
  if (wBusy() || !wArgSensor(a)) return;
  String m = webServer.arg("m");
  wJob = WJob();
  wJob.type = WJOB_MEASURE;
  wJob.target = a;
  wJob.both = (m == "B");
  wJob.mode = (m == "M") ? 'M' : 'C';
  webOk();
}

void hSdiChid() {
  char a;
  if (wBusy() || !wArgSensor(a)) return;
  String n = webServer.arg("n");
  char na = n.length() == 1 ? n.charAt(0) : 0;
  if (sdi12IndexOf(na) < 0 || wFindSensor(na) >= 0) { webErr(400, "El ID nuevo no es válido o ya está en uso"); return; }
  wJob = WJob();
  wJob.type = WJOB_CHID;
  wJob.target = a;
  wJob.newAddr = na;
  webOk();
}

// Portal cautivo: cualquier otra URL (pruebas de conexion de Android, iOS y
// Windows incluidas) redirige a la pagina del equipo
void hPortal() {
  webServer.sendHeader("Location", String("http://") + AP_IP.toString() + "/", true);
  webServer.send(302, "text/plain", "");
}

// =====================================================================
//  ACTUALIZACION POR WIFI (OTA) - 0.1.11
//  POST /api/ota?k=<clave>&size=<bytes>  con el .bin de la app en un
//       formulario multipart (el campo del archivo puede tener cualquier
//       nombre; desde una PC: curl -F "fw=@archivo.bin" ...).
//  GET  /api/ota/check?k=<clave>&size=<bytes>  la pagina pregunta antes de
//       enviar (clave, equipo ocupado, tamano) para no mandar 1 MB en vano.
//  El archivo se graba en la particion que no esta corriendo (app0 <-> app1)
//  y la actual no se toca: si algo falla, sigue el firmware de siempre. Solo
//  con el archivo completo y verificado (chip, suma y SHA-256 de la imagen)
//  se elige la particion nueva para el proximo arranque.
// =====================================================================

// El core da por bueno el firmware nuevo al arrancar, antes del setup(). Con
// esto lo hace otaConfirm() despues de OTA_CONFIRMA_MS funcionando: si antes
// se reinicia (o se cuelga y alguien lo reinicia), el bootloader vuelve solo
// al firmware anterior.
bool verifyRollbackLater() { return true; }

// Al arrancar: particiones, si este firmware espera confirmacion y si se
// viene de una actualizacion (marca en la RAM del RTC)
void otaBootCheck() {
  otaPartRun  = esp_ota_get_running_partition();
  otaPartNext = esp_ota_get_next_update_partition(NULL);
  esp_ota_img_states_t st;
  otaPendiente = otaPartRun && esp_ota_get_state_partition(otaPartRun, &st) == ESP_OK &&
                 (st == ESP_OTA_IMG_PENDING_VERIFY || st == ESP_OTA_IMG_NEW);
  otaArranque  = otaRtc == OTA_RTC_WIFI && esp_reset_reason() != ESP_RST_POWERON;
  if (!otaPendiente) otaRtc = 0;   // ya confirmado (o volvio al anterior): la marca no sirve mas
}

// El firmware nuevo funciono OTA_CONFIRMA_MS: queda como el de siempre
void otaConfirm() {
  if (!otaPendiente) return;
  otaPendiente = false;
  otaRtc = 0;
  esp_ota_mark_app_valid_cancel_rollback();
  serEchoBreak();
  Serial.println("OTA: el firmware nuevo funciona y queda confirmado");
}

// Desde el loop
void otaTick() {
  unsigned long now = millis();
  // El archivo llega entero dentro de una sola vuelta del servidor web: si el
  // loop ve la OTA recibiendo, el envio se corto sin que el servidor avisara
  if (ota.st == OTA_RX) otaFail(400, "El envío del archivo se interrumpió: el firmware actual sigue igual", "Envio cortado");
  if (otaPendiente && now >= OTA_CONFIRMA_MS) otaConfirm();
  if (ota.st == OTA_ERROR && now - ota.tFin >= 5000UL) ota.st = OTA_IDLE;   // fin del aviso en pantalla
  if (otaRebootAt && (long)(now - otaRebootAt) >= 0) otaReiniciar();
}

// La pagina ya tiene la respuesta: reiniciar con el firmware nuevo
void otaReiniciar() {
  otaRebootAt = 0;
  otaRtc = OTA_RTC_WIFI;           // el firmware nuevo enciende la red al arrancar
  serEchoBreak();
  Serial.println("OTA: reiniciando con el firmware nuevo...");
  delay(100);                      // que salgan esta linea y la respuesta de la web
  ESP.restart();
}

// Algo en curso que la actualizacion (y su reinicio) cortaria
const char* otaOcupado() {
  if (testerStateSA == SA_TESTING || testerStateWX == WX_TESTING) return "Hay una prueba en curso: espere a que termine";
  if (dischState == DISCH_RUNNING) return "Hay una descarga de batería en curso: deténgala antes de actualizar";
  if (wJob.type != WJOB_NONE)      return "Hay una tarea SDI-12 de la web en curso: espere a que termine";
  if (sdi12OledBusy())             return "El equipo está usando el bus SDI-12 desde su pantalla: espere a que termine";
  return nullptr;
}

// Se puede actualizar ahora? Devuelve 200 o el codigo HTTP del problema,
// con el mensaje para la web (err) y uno corto para la pantalla (corto)
int otaPuede(const String& clave, const String& tam, String& err, const char*& corto) {
  if (otaRebootAt || ota.st == OTA_OK) {
    err = "El equipo ya se actualizó y se está reiniciando"; corto = "Ya se actualizo"; return 409;
  }
  if (OTA_CLAVE[0] && clave != OTA_CLAVE) { err = "Clave incorrecta"; corto = "Clave incorrecta"; return 403; }
  const char* oc = otaOcupado();
  if (oc) { err = oc; corto = "Equipo ocupado"; return 409; }
  if (!otaPartNext) {
    err = "El firmware actual se cargó con un esquema de particiones sin OTA: cárguelo una vez por USB "
          "con Partition Scheme \"Default 4MB with spiffs\"";
    corto = "Sin particion OTA"; return 500;
  }
  if (tam.length()) {
    long n = tam.toInt();
    if (n <= 0) { err = "Tamaño de archivo no válido"; corto = "Archivo no valido"; return 400; }
    if ((unsigned long)n > otaPartNext->size) {
      err = "El archivo (" + String((unsigned long)n / 1024UL) + " KB) no entra en la partición (" +
            String((unsigned long)otaPartNext->size / 1024UL) + " KB)";
      corto = "Archivo muy grande"; return 413;
    }
  }
  return 200;
}

// El servidor web la llama al empezar el archivo, con cada trozo (1436
// bytes), al terminar y si se corta la conexion
void otaUpload(HTTPUpload& up) {
  switch (up.status) {
    case UPLOAD_FILE_START: {
      if (ota.archivo || ota.st == OTA_RX) return;     // solo el primer archivo del formulario
      ota.archivo = true;
      String err, tam = webServer.arg("size");
      const char* corto = "";
      int code = otaPuede(webServer.arg("k"), tam, err, corto);
      if (code != 200) { otaFail(code, err, corto); return; }
      otaConfirm();                // si este firmware aun no estaba confirmado: funciona
      ota.st = OTA_RX;
      ota.began = false;
      ota.esperado = tam.length() ? (size_t)tam.toInt() : 0;
      ota.recibido = 0; ota.hdrLen = 0;
      ota.marca = 0; ota.marcaOk = false; ota.ver[0] = 0; ota.verLen = 0;
      ota.code = 200; ota.err = ""; ota.corto = "";
      ota.t0 = millis(); ota.tDraw = 0; ota.lastDec = 0;
      serEchoBreak();
      if (ota.esperado) Serial.printf("OTA: recibiendo %s (%u bytes) para %s\r\n", up.filename.c_str(), (unsigned)ota.esperado, otaPartNext->label);
      else              Serial.printf("OTA: recibiendo %s para %s\r\n", up.filename.c_str(), otaPartNext->label);
      otaPantalla();
      break;
    }
    case UPLOAD_FILE_WRITE:
      if (ota.st == OTA_RX) otaData(up.buf, up.currentSize);
      break;
    case UPLOAD_FILE_END:
      if (ota.st == OTA_RX) otaFinish(up.totalSize);
      break;
    case UPLOAD_FILE_ABORTED:      // se corto la conexion: el servidor no llama a hOtaDone
      ota.archivo = false;
      if (ota.st == OTA_RX) otaFail(400, "Se cortó la conexión durante el envío: el firmware actual sigue igual", "Envio cortado");
      break;
  }
}

// Un trozo del archivo: se busca la marca, se revisa el encabezado (no se
// graba nada hasta tenerlo completo) y se graba en la otra particion
void otaData(uint8_t* d, size_t n) {
  // La libreria Update solo revisa el tamano al grabar cada sector de 4 KB:
  // el archivo no puede pasar de la particion ni de lo que anuncio la pagina
  if (ota.recibido + n > otaPartNext->size) {
    otaFail(413, "El archivo es más grande que la partición (" + String((unsigned long)otaPartNext->size / 1024UL) +
                 " KB). El firmware actual sigue igual", "Archivo muy grande");
    return;
  }
  if (ota.esperado && ota.recibido + n > ota.esperado) {
    otaFail(400, "Llegaron más bytes que los anunciados por la página. El firmware actual sigue igual", "Archivo no valido");
    return;
  }
  otaMarca(d, n);
  size_t i = 0;
  if (!ota.began) {
    while (ota.hdrLen < OTA_HDR && i < n) ota.hdr[ota.hdrLen++] = d[i++];
    if (ota.hdrLen < OTA_HDR) { ota.recibido += n; return; }
    String err;
    if (!otaHeaderOk(ota.hdr, err)) { otaFail(415, err, "No es app ESP32-C3"); return; }
    if (!Update.begin(ota.esperado ? ota.esperado : UPDATE_SIZE_UNKNOWN)) {
      otaFail(500, String("No se pudo preparar la partición ") + otaPartNext->label + ": " + Update.errorString(), "Error de flash");
      return;
    }
    ota.began = true;
    if (Update.write(ota.hdr, OTA_HDR) != OTA_HDR) { otaFailUpdate(); return; }
  }
  if (i < n && Update.write(d + i, n - i) != n - i) { otaFailUpdate(); return; }
  ota.recibido += n;
  otaProgreso();
}

// Busca la marca OTA_ID ("QCLB-OTA1|C3|<version>|") en lo que va llegando,
// sin guardar el archivo. La 'Q' aparece una sola vez en el prefijo: alcanza
// con contar cuantos caracteres van coincidiendo.
void otaMarca(const uint8_t* d, size_t n) {
  for (size_t i = 0; i < n && !ota.marcaOk; i++) {
    char c = (char)d[i];
    if (ota.marca < OTA_ID_PFX) {
      if (c == OTA_ID[ota.marca]) ota.marca++;
      else                        ota.marca = (c == OTA_ID[0]) ? 1 : 0;
      if (ota.marca == OTA_ID_PFX) ota.verLen = 0;
    } else if (c == '|' && ota.verLen > 0) {                 // fin de la version: marca completa
      ota.ver[ota.verLen] = 0;
      ota.marcaOk = true;
    } else if (ota.verLen < sizeof(ota.ver) - 1 && (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_')) {
      ota.ver[ota.verLen++] = c;
    } else {                                                 // no era la marca: seguir buscando
      ota.marca = (c == OTA_ID[0]) ? 1 : 0;
    }
  }
}

// El .bin debe ser una app para el ESP32-C3: encabezado de imagen (0xE9),
// chip 5 y la descripcion de la app al principio. El bootloader y el
// _completo (que empieza con el bootloader) no la tienen.
bool otaHeaderOk(const uint8_t* h, String& err) {
  if (h[0] != 0xE9) {
    err = (h[0] == 0xAA && h[1] == 0x50) ? "Ese archivo es la tabla de particiones, no el firmware: use el archivo _app_0x10000.bin"
                                         : "Ese archivo no es un firmware de ESP32 (.bin)";
    return false;
  }
  unsigned chip = h[12] | (h[13] << 8);
  if (chip != 5) {
    const char* nom = chip == 0 ? "ESP32" : chip == 2 ? "ESP32-S2" : chip == 9 ? "ESP32-S3" : chip == 12 ? "ESP32-C2" :
                      chip == 13 ? "ESP32-C6" : chip == 16 ? "ESP32-H2" : "otro chip";
    err = String("Ese firmware es para ") + nom + ", no para el ESP32-C3";
    return false;
  }
  uint32_t m = h[32] | (h[33] << 8) | ((uint32_t)h[34] << 16) | ((uint32_t)h[35] << 24);
  if (m != 0xABCD5432UL) {
    err = "Ese archivo es el bootloader o el _completo, no la app: use el archivo _app_0x10000.bin o el .ino.bin";
    return false;
  }
  return true;
}

// Llego todo el archivo: se completa, se verifica la imagen y, si esta bien,
// la particion nueva queda elegida para el proximo arranque
void otaFinish(size_t total) {
  if (!ota.began) { otaFail(415, "El archivo es demasiado corto para ser un firmware", "No es app ESP32-C3"); return; }
  if (ota.esperado && total != ota.esperado) {
    otaFail(400, "Llegaron " + String((unsigned long)total) + " de " + String((unsigned long)ota.esperado) +
                 " bytes: el envío quedó incompleto. El firmware actual sigue igual", "Envio cortado");
    return;
  }
  if (!ota.marcaOk) {
    otaFail(415, "Ese firmware no se puede cargar por WiFi: no es del tester C3 o no trae la actualización por WiFi "
                 "(como la 0.1.10 y anteriores), y después habría que actualizar por USB. Si de verdad lo necesita, "
                 "cárguelo por USB.", "Firmware sin OTA");
    return;
  }
  if (!Update.end(ota.esperado == 0)) {      // completa, verifica la imagen y la elige para arrancar
    otaFail(422, String("El archivo no pasó la verificación (") + Update.errorString() +
                 "): está dañado o incompleto. El firmware actual sigue igual", "Archivo danado");
    return;
  }
  ota.began = false;
  ota.st = OTA_OK;
  ota.tFin = millis();
  otaRebootAt = millis() + 1500UL;           // tiempo para que la respuesta llegue a la pagina
  if (!otaRebootAt) otaRebootAt = 1;
  serEchoBreak();
  Serial.printf("OTA: firmware %s grabado y verificado en %s (%u bytes en %lu s). Reinicio en 1,5 s\r\n",
                ota.ver, otaPartNext->label, (unsigned)total, (millis() - ota.t0) / 1000UL);
  otaPantalla();
}

// No se actualiza: se descarta lo grabado (la particion nueva no se elige)
void otaFail(int code, const String& err, const char* corto) {
  if (ota.began) { Update.abort(); ota.began = false; }
  ota.code = code;
  ota.err = err;
  serEchoBreak();
  if (ota.st == OTA_OK) {          // otro pedido mientras se reinicia con el nuevo
    Serial.println("OTA: pedido rechazado: el equipo ya se actualizo y se reinicia");
    return;
  }
  ota.corto = corto;
  ota.st = OTA_ERROR;
  ota.tFin = millis();
  Serial.printf("OTA: no se actualizo (%d: %s). Sigue el firmware actual\r\n", code, corto);
  otaPantalla();
}

// Fallo al grabar con la libreria Update
void otaFailUpdate() {
  if (Update.getError() == UPDATE_ERROR_SPACE)
    otaFail(413, "El archivo es más grande que la partición o que el tamaño anunciado", "Archivo muy grande");
  else
    otaFail(500, String("Error al grabar la memoria flash: ") + Update.errorString() + ". El firmware actual sigue igual", "Error de flash");
}

// Avance: pantalla cada medio segundo y USB serie cada 10 %
void otaProgreso() {
  unsigned long now = millis();
  if (now - ota.tDraw >= 500UL) { ota.tDraw = now; otaPantalla(); }
  int dec = ota.esperado ? (int)(ota.recibido * 10 / ota.esperado) : (int)(ota.recibido / 131072UL);
  if (dec != ota.lastDec) {
    ota.lastDec = dec;
    serEchoBreak();
    if (ota.esperado) Serial.printf("OTA: %d%% (%u KB)\r\n", dec * 10, (unsigned)(ota.recibido / 1024));
    else              Serial.printf("OTA: %u KB\r\n", (unsigned)(ota.recibido / 1024));
  }
}

// La pantalla muestra la OTA mientras llega el archivo, mientras se reinicia
// y unos segundos si fallo
bool otaPantallaActiva() {
  return ota.st != OTA_IDLE;
}

// GET /api/ota/check: la pagina pregunta antes de enviar el archivo
void hOtaCheck() {
  String err;
  const char* corto = "";
  int code = otaPuede(webServer.arg("k"), webServer.arg("size"), err, corto);
  if (code != 200) { webErr(code, err); return; }
  String j = "{\"ok\":true,\"part\":\""; j += otaPartNext->label;
  j += "\",\"max\":"; j += (unsigned long)otaPartNext->size; j += "}";
  webJson(200, j);
}

// POST /api/ota: el servidor la llama cuando termino de llegar el formulario
void hOtaDone() {
  bool archivo = ota.archivo;
  ota.archivo = false;
  if (!archivo)        { webErr(400, "No llegó ningún archivo: elija el .bin en la página"); return; }
  if (ota.code != 200) { webErr(ota.code, ota.err); return; }
  if (ota.st != OTA_OK) { webErr(500, "La actualización no terminó"); return; }
  String j = "{\"ok\":true,\"ver\":\""; j += jsonEsc(String(ota.ver));
  j += "\",\"bytes\":"; j += (unsigned long)ota.recibido;
  j += ",\"part\":\""; j += otaPartNext->label; j += "\"}";
  webJson(200, j);
}

// Manejador de /api/ota: recibe el archivo por partes (upload) y al final
// responde (handle). El archivo "crudo" (sin formulario) no se acepta.
class OtaHandler : public RequestHandler {
public:
  using RequestHandler::canHandle;
  using RequestHandler::canUpload;
  using RequestHandler::handle;
  using RequestHandler::upload;
  // El servidor la llama una vez al empezar cada peticion (para elegir el
  // manejador): ahi empieza un pedido nuevo de actualizacion
  bool canHandle(WebServer& s, HTTPMethod m, const String& uri) override {
    (void)s;
    if (m != HTTP_POST || uri != "/api/ota") return false;
    ota.archivo = false;
    return true;
  }
  bool canUpload(WebServer& s, const String& uri) override { (void)s; return uri == "/api/ota"; }
  bool handle(WebServer& s, HTTPMethod m, const String& uri) override { (void)s; (void)m; (void)uri; hOtaDone(); return true; }
  void upload(WebServer& s, const String& uri, HTTPUpload& up) override { (void)s; (void)uri; otaUpload(up); }
};
OtaHandler otaHandler;

// Nombre de la red a partir de la MAC del AP, sin encender el WiFi
void apNameInit() {
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  char ssid[16];
  snprintf(ssid, sizeof(ssid), "LemPDA-%02X%02X", mac[4], mac[5]);
  apName = ssid;
}

// Enciende la red WiFi y el portal (las rutas se registran una sola vez)
void webStart() {
  if (wifiOn) return;
  static bool routes = false;
  if (!routes) {
    webServer.on("/", HTTP_GET, hRoot);
    webServer.on("/api/data", HTTP_GET, hData);
    webServer.on("/api/samples", HTTP_GET, hSamples);
    webServer.on("/api/cur/reset", HTTP_POST, hCurReset);
    webServer.on("/api/test", HTTP_POST, hTest);
    webServer.on("/api/disch", HTTP_POST, hDisch);
    webServer.on("/api/cfg", HTTP_GET, hCfgGet);
    webServer.on("/api/cfg", HTTP_POST, hCfgSet);
    webServer.on("/api/cfg/reset", HTTP_POST, hCfgReset);
    webServer.on("/api/sdi", HTTP_GET, hSdi);
    webServer.on("/api/sdi/scan", HTTP_POST, hSdiScan);
    webServer.on("/api/sdi/info", HTTP_POST, hSdiInfo);
    webServer.on("/api/sdi/measure", HTTP_POST, hSdiMeasure);
    webServer.on("/api/sdi/chid", HTTP_POST, hSdiChid);
    webServer.on("/api/ota/check", HTTP_GET, hOtaCheck);
    webServer.addHandler(&otaHandler);          // POST /api/ota (archivo por partes)
    webServer.onNotFound(hPortal);
    routes = true;
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK, IPAddress((uint32_t)0), AP_IP);   // DNS = el equipo
  serEchoBreak();
  if (!WiFi.softAP(apName.c_str(), AP_PASS)) {
    Serial.println("ERROR: no se pudo crear la red WiFi");
    WiFi.mode(WIFI_OFF);
    wifiFailed = true;
    return;
  }
  WiFi.setTxPower(WIFI_TX_POWER);
  webDns.start(53, "*", AP_IP);
  webServer.begin();
  wifiOn = true;
  wifiFailed = false;
  Serial.printf("Red %s (clave %s) -> http://%s/\r\n", apName.c_str(), AP_PASS, AP_IP.toString().c_str());
}

// Apaga la red WiFi (ahorra bateria)
void webStop() {
  if (!wifiOn) return;
  // Las tareas SDI-12 de la web avanzan solo con la red encendida: si queda
  // una a medias, la pantalla y los tests quedarian esperando para siempre
  if (wJob.type != WJOB_NONE) wFinishJob("Tarea cancelada: se apagó la red WiFi", true);
  webServer.stop();
  webDns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiOn = false;
}

// Llamada en cada vuelta del loop
void webLoop() {
  webDns.processNextRequest();      // en el core 3.x el DNS es asincrono; no hace dano
  webServer.handleClient();
  wJobStep();

  // Sensores para la web: solo se leen con la pestana Sensores abierta
  unsigned long now = millis();
  if (now - webSenHit > WEB_ACTIVE_MS) return;
  if (now - webTAds >= 1000UL) {
    webTAds = now;
    if (adsPresent) for (int ch = 0; ch < 4; ch++) adsV[ch] = ads.readADC_SingleEnded(ch) * 0.000125f;
    gpioP1  = digitalRead(PULSE1_PIN);
    gpioP2  = digitalRead(PULSE2_PIN);
    gpioUrx = digitalRead(UART_RX_PIN);
  }
  if (now - webTEnv >= 5000UL) {
    webTEnv = now;
    if (bmePresent)   { envBmeT = bme.readTemperature(); envBmeH = bme.readHumidity(); envBmeP = bme.readPressure() / 100.0f; }
    if (sht30Present) { envS30T = sht30.readTemperature(); envS30H = sht30.readHumidity(); }
    envAt = now;
  }
}
