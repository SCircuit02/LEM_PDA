#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <Adafruit_INA219.h>
#include <LiquidCrystal_I2C.h>

//Pantalla I2C
LiquidCrystal_I2C lcd(0x27, 20, 4);

// ADS1115
Adafruit_ADS1115 ads1; // 0x49 → A0_x
Adafruit_ADS1115 ads2; // 0x48 → A1_x

// INA219
Adafruit_INA219 ina1(0x40);
Adafruit_INA219 ina2(0x41);

// Pines
const int BTN_UP = 12;
const int BTN_OK = 13;
const int BTN_DOWN = 14;
const int RELAY1 = 0;
const int RELAY2 = 2;

uint8_t screenState = 0; //selector de menús de la pantalla
uint8_t barra_state = 0; //variable para l abarra de carga del boot
bool lastOk = false; //???
bool relay1State = false; //posiblemente se borre
uint8_t t_screen = 200; //tiempo de delay de la pantalla de boot entre test de componnetes y coneccion a net
bool err_OK = true; //falla de la pantalla de boot para mensaje acorde (0 no error, 1 ADS_1, 2 ADS_2, 3 INA_1, 4 INA_2, 5 No WIFI)

void setup() {
  Wire.begin();
  Serial.begin(115200);

  pinMode(BTN_UP, INPUT);
  pinMode(BTN_OK, INPUT);
  pinMode(BTN_DOWN, INPUT);
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);

  digitalWrite(RELAY1, HIGH);
  digitalWrite(RELAY2, HIGH);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...");
  lcd.setCursor(0, 3);
  lcd.print("v0.0.4 by Ian Wolter");
  delay(500);
  lcd.setCursor(0, 1); lcd.print("LCD OK"); barra();

  if (ads1.begin(0x49)) {ads1.setGain(GAIN_ONE); barra(); lcd.setCursor(0, 1); lcd.print("ADS1115_1 OK    "); }
  if (!ads1.begin(0x49)) {barra(); err_boot(1);}
  delay(t_screen);
  if (ads2.begin(0x48)) {ads2.setGain(GAIN_ONE); barra(); lcd.setCursor(0, 1); lcd.print("ADS1115_2 OK    "); }
  if (!ads2.begin(0x48)) {barra(); err_boot(2);}
  delay(t_screen);
  if (ina1.begin()) {barra(); lcd.setCursor(0, 1); lcd.print("INA219_1 OK     "); }
  if (!ina1.begin()) {barra(); err_boot(3);}
  delay(t_screen);
  if (ina2.begin()) {barra(); lcd.setCursor(0, 1); lcd.print("INA219_2 OK     "); }
  if (!ina2.begin()) {barra(); err_boot(4);}
  delay(t_screen);

  barra_state =  0;
  lcd.clear();
}

void err_boot(int err){
  switch (err) {
    case 1:
      lcd.setCursor(0, 1); lcd.print("ADS_1 faltante      ");
      lcd.setCursor(0, 3); lcd.print("OK para continuar   ");
      break;

    case 2:
      lcd.setCursor(0, 1); lcd.print("ADS_2 faltante      ");
      lcd.setCursor(0, 3); lcd.print("OK para continuar   ");
      break;

    case 3:
      lcd.setCursor(0, 1); lcd.print("INA_1 faltante      ");
      lcd.setCursor(0, 3); lcd.print("OK para continuar   ");
      break;

    case 4:
      lcd.setCursor(0, 1); lcd.print("INA_2 faltante      ");
      lcd.setCursor(0, 3); lcd.print("OK para continuar   ");
      break;

    case 5:
      lcd.setCursor(0, 1); lcd.print("No WI-FI            ");
      lcd.setCursor(0, 3); lcd.print("OK para continuar   ");
      break;
  }

  err_OK = true;
  while (err_OK) { if( digitalRead(BTN_OK) == HIGH) {err_OK = false;} delay(50);}
  err_OK = true;
  lcd.setCursor(0, 1); lcd.print("Continuando...      ");
  lcd.setCursor(0, 3); lcd.print("v0.0.4 by Ian Wolter");
  delay(500);
}

//Funcion progress bar fila 3 pantalla i2c
void barra(){
  barra_state++;
  for (int i = 0; i < barra_state; i++) {
    lcd.setCursor(i, 2);
    lcd.print((char)255);
  }
}

//Func par adar formato al voltaje en 4 digitos
String formatVoltage(float v) {
  char buf[6];
  if (v < 0)
    snprintf(buf, sizeof(buf), "%-4.2f", v);  // -0.00
  else
    snprintf(buf, sizeof(buf), "%-4.3f", v);  // 0.000
  return String(buf);
}

//Calcula la cantidad de resistencias de 330ohm hay en serie como R2 para el selector automático de placas
int calcularCaseSelector(float voltage) {
  float n = (voltage * 10000.0) / ((3.3 - voltage) * 330.0);
  int resistCount = round(n);
  return constrain(resistCount, 0, 10);
}

void loop() {
  // Toggle con botón DOWN
  static bool lastDown = false;
  bool downNow = digitalRead(BTN_DOWN);
  if (downNow && !lastDown) {
    relay1State = !relay1State;
    digitalWrite(RELAY1, relay1State ? LOW : HIGH);
  }
  lastDown = downNow;

  // Pulso con botón UP
  if (digitalRead(BTN_UP)) {
    digitalWrite(RELAY2, LOW);
    delay(300);
    digitalWrite(RELAY2, HIGH);
  }

  // Cambio de pantalla con botón OK
  bool okNow = digitalRead(BTN_OK);
  if (okNow && !lastOk) {
    screenState = (screenState + 1) % 2;
    lcd.clear();
  }
  lastOk = okNow;

  if (screenState == 0) {
    // ADS1115s

    float voltA0[4];  // ADS1 (0x49)
    for (int i = 0; i < 4; i++) {
      float val = ads1.readADC_SingleEnded(3 - i) * (4.096 / 32767.0);  // A0_0 es canal 3
      if (i == 0 || i == 2) val *= 3;  // A0_0 y A0_1
      else val *= 2;                  // A0_2 y A0_3
      voltA0[i] = val;
    }

    float voltA1[4];  // ADS2 (0x48)
    for (int i = 0; i < 4; i++) {
      voltA1[i] = ads2.readADC_SingleEnded(3 - i) * (4.096 / 32767.0);
    }

    // Mostrar reorganizado
    for (int i = 0; i < 4; i++) {
      lcd.setCursor((i % 2) * 10, i / 2);
      lcd.print("A0_");
      lcd.print(i);
      lcd.print(":");
      lcd.print(formatVoltage(voltA0[i]));
    }

    for (int i = 0; i < 4; i++) {
      lcd.setCursor((i % 2) * 10, (i / 2) + 2);
      lcd.print("A1_");
      lcd.print(i);
      lcd.print(":");
      lcd.print(formatVoltage(voltA1[i]));
    }

  } else {
    // INA219 + ADC interno + selector

    float adc0 = analogRead(A0) * (3.3 / 1023.0);
    int selector = calcularCaseSelector(adc0);

    lcd.setCursor(0, 0);
    lcd.print("INA1 ");
    lcd.print(ina1.getBusVoltage_V(), 2);
    lcd.print("V ");
    lcd.print(ina1.getCurrent_mA(), 1);
    lcd.print("mA  ");

    lcd.setCursor(0, 1);
    lcd.print("INA2 ");
    lcd.print(ina2.getBusVoltage_V(), 2);
    lcd.print("V ");
    lcd.print(ina2.getCurrent_mA(), 1);
    lcd.print("mA  ");

    lcd.setCursor(0, 2);
    lcd.print("ADC0: ");
    lcd.print(adc0, 2);
    lcd.print(" V     ");

    lcd.setCursor(0, 3);
    lcd.print("SwitchCase: ");
    lcd.print(selector);
  }

  delay(300);
}
