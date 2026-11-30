# LEM · firmwares de testers

| Versión | Firmware | Uso |
|---|---|---|
| QA Bot 0.1.0.0 | `CODE/QA_BOT/V0.1.0.0/qa_bot_v0_1_0_0/qa_bot_v0_1_0_0.ino` | Tester de laboratorio ESP8266. Detecta la placa hija y abre su test. |
| QA Bot 0.0.4 | `CODE/QA_BOT/V0.0.4/qa_bot_v0_0_4/qa_bot_v0_0_4.ino` | Versión anterior del tester de laboratorio (2 INA219). |
| QC LemBot 0.1.0.1 | `CODE/QC_LEMBOT_C3/V0.1.0.1/tester_esp32_v0_1_0_1/tester_esp32_v0_1_0_1.ino` | Tester portátil ESP32-C3 con OLED y encoder. |

Cada sketch está en una carpeta con su mismo nombre. El IDE de Arduino lo exige.

```
CODE/
  QA_BOT/                  tester de laboratorio (ESP8266, LCD 20x4)
    V0.0.4/qa_bot_v0_0_4/
    V0.1.0.0/qa_bot_v0_1_0_0/
    V0.1.0.0/sim_pc/       simulador en PC de la v0.1.0.0
  QC_LEMBOT_C3/            tester portátil (ESP32-C3, OLED)
    V0.1.0.1/tester_esp32_v0_1_0_1/
```

# LEM QA Bot · v0.1.0.0

Tester de laboratorio con ESP8266, LCD 20x4 y 3 botones (UP, OK, DOWN).
Cada placa hija tiene una resistencia R_ID. El tester la lee, reconoce la placa
y abre su test. No hay menú.

- El INA219 de la dirección 0x41 pasa a ser un **INA228** (20 bit) para medir µA.
- El tester abre los 2 relés al cambiar de placa, al retirarla y al terminar un test.
- La salida serie (115 200 baud) registra cada resultado.

Librerías: *Adafruit ADS1X15* (con *Adafruit BusIO*) y *LiquidCrystal I2C* (Frank de Brabander).
El INA219 y el INA228 usan un driver propio por registros, sin librería.
Core: esp8266 3.x, placa *LOLIN(WEMOS) D1 mini* o *NodeMCU 1.0*.

## Hardware

| Elemento | Dirección / GPIO | Nota |
|---|---|---|
| LCD 20x4 (PCF8574) | 0x27 | |
| ADS1115 de los canales A0_x | 0x49 | A0_0 ÷3, A0_1 ÷2, A0_2 ÷3, A0_3 ÷2 |
| ADS1115 de los canales A1_x | 0x48 | directos, de 0 a 3,3 V |
| INA219 (INA1) | 0x40 | shunt 0,1 Ω |
| INA228 (INA2) | 0x41 | shunt según el módulo (ver *INA228*) |
| I2C SDA / SCL | GPIO4 (D2) / GPIO5 (D1) | 100 kHz |
| Botones UP / OK / DOWN | GPIO12 (D6) / GPIO13 (D7) / GPIO14 (D5) | activos en HIGH, pull-down externo |
| Relé Vin | GPIO0 (D3) | activo en LOW. Era RELAY1 en la v0.0.4 |
| Relé BAT | GPIO2 (D4) | activo en LOW. Era RELAY2 en la v0.0.4 |
| DET | A0 | 10 kΩ a 3V3 en el tester |

El canal A0_i es la entrada AIN(3 − i) de su ADS, igual que en la v0.0.4.

## Conector a placas hijas

Es una **propuesta** para un IDC 2x12. Si el PCB ya tiene otra numeración,
cambiar solo la columna *Pin* en la sección 3 del firmware. Las señales no cambian.

| Pin | Señal | Va a (tester) | Rango / uso |
|---:|---|---|---|
| 1, 2 | GND | GND común | |
| 3 | +3V3 | 3V3 del ESP8266 | solo lógica, < 100 mA |
| 4 | VFUENTE | fuente de prueba del tester | 9 V hacia INA1+ (mininodo) |
| 5 | DET | A0 del ESP8266 + 10 kΩ a 3V3 | R_ID entre DET y GND |
| 6 | GND | retorno analógico | |
| 7 | A0_0 | ADS 0x49 AIN3, ÷3 | 0 a 9,9 V. Mininodo: Vin |
| 8 | A0_1 | ADS 0x49 AIN2, ÷2 | 0 a 6,6 V. Mininodo: Vbat |
| 9 | A0_2 | ADS 0x49 AIN1, ÷3 | 0 a 9,9 V. Mininodo: Vsys |
| 10 | A0_3 | ADS 0x49 AIN0, ÷2 | 0 a 6,6 V. Mininodo: Vcc |
| 11 | A1_0 | ADS 0x48 AIN3 | 0 a 3,3 V. Hidro: sensor a probar |
| 12 | A1_1 | ADS 0x48 AIN2 | 0 a 3,3 V. Hidro: presostato guía |
| 13 | A1_2 | ADS 0x48 AIN1 | 0 a 3,3 V. Libre |
| 14 | A1_3 | ADS 0x48 AIN0 | 0 a 3,3 V. Mininodo: ADCBAT |
| 15 / 16 | INA1+ / INA1− | INA219 0x40 | lado fuente / lado carga |
| 17 / 18 | INA2+ / INA2− | INA228 0x41 | lado fuente / lado carga |
| 19 / 20 | RLV_COM / RLV_NO | relé Vin (GPIO0) | contacto normal abierto |
| 21 / 22 | RLB_COM / RLB_NO | relé BAT (GPIO2) | contacto normal abierto |
| 23 | GND | GND común | |
| 24 | NC | reservado | |

- Los rangos de A0_x suponen VDD = 3,3 V en el ADS. Ningún pin del ADS puede pasar VDD + 0,3 V.
- La placa hija decide cómo conectar en serie la fuente, el INA y el relé. En el mininodo:
  - VFUENTE → INA1 → relé Vin → Vin del DUT.
  - Batería → INA2 → relé BAT → BAT del DUT.

## Identificación de placas (R_ID)

Montar la R_ID en la placa hija, **entre DET y GND**. Si la R_ID va entre DET y 3V3,
queda en paralelo con los 10 kΩ del tester y DET siempre marca 3,3 V.

V_DET = 3,3 V × R_ID / (R_ID + 10 kΩ)

| R_ID (E12, 1 %) | V_DET | Cuentas A0 | Placa |
|---|---:|---:|---|
| 0 Ω (puente) | 0,00 V | 0 | error: DET en corto |
| 1,0 kΩ | 0,30 V | 96 | MININODO |
| 1,5 kΩ | 0,43 V | 137 | SENSE-ADAPT |
| 2,2 kΩ | 0,59 V | 189 | SOIL-ADAPT |
| 3,3 kΩ | 0,81 V | 260 | WEATHER-ADAPT |
| 4,7 kΩ | 1,05 V | 334 | HIDROESTÁTICO |
| 6,8 kΩ | 1,32 V | 422 | LEMBOX |
| 12 kΩ | 1,77 V | 566 | LEMCONTROL |
| 27 kΩ | 2,35 V | 753 | reservada |
| sin R_ID | 3,20 V | 1023 | sin placa |

- El error del ADC del ESP8266 es proporcional a la lectura. Por eso los valores siguen
  una escala logarítmica y cada ventana llega hasta la media geométrica con sus vecinas.
  El margen mínimo es de ±11 % de la lectura.
- El firmware incluye el divisor 220k/100k de la placa ESP en el pin A0.
- El tester cambia de placa después de 5 lecturas iguales seguidas (0,5 s).
- La salida serie imprime la tabla de ventanas al arrancar.
- Para agregar una placa, usar la R_ID reservada (27 kΩ) y editar la tabla `PLACAS[]`.

## Botones

| Pantalla | OK | UP / DOWN |
|---|---|---|
| Mininodo en espera | inicia el test | — |
| Mininodo en test | cancela y abre los relés | — |
| Mininodo con resultado | repite el test | cambia de página (1/3, 2/3, 3/3) |
| Hidro en configuración | inicia la medición | rango −/+ 10 mH2O (mantener = repetir) |
| Hidro midiendo | reinicia para otro sensor | página principal / tabla de puntos |
| Otras placas y sin placa | — | resumen / canales ADS / INA y chips |

## Perfil mininodo

Al apretar OK, el tester corre esta secuencia (unos 8 s):

1. Relés abiertos. Mide la corriente de reposo (solo informativa).
2. Cierra el relé BAT. Sin Vin, Vsys sale de la batería por el diodo.
3. Cierra también el relé Vin. Mide con la fuente de 9 V.
4. Abre los relés y muestra el resultado.

Resultado, página 1 (valores del paso 3):

```
Vin 9.02✓ Vbt 4.18✓
Vsy 9.00✓ Vcc 3.30✓
I1 3.40mA✓I2  500uA✓
ADB 2.09  APROBADO
```

La marca de cada tensión resume sus pruebas en los pasos 2 y 3. La página 2 muestra
el paso 2. La página 3 muestra el reposo, la razón ADCBAT/Vbat y la R_ID.

| Señal | Canal | Paso 2 (solo BAT) | Paso 3 (BAT + Vin) |
|---|---|---|---|
| Vin | A0_0 | ≤ 0,5 V | 8,4 a 9,6 V |
| Vbat | A0_1 | 4,00 a 4,35 V | 4,00 a 4,35 V |
| Vsys | A0_2 | Vbat − Vsys de 0,45 a 0,95 V (diodo) | Vin − Vsys de −0,2 a 0,9 V |
| Vcc | A0_3 | 3,18 a 3,42 V | 3,18 a 3,42 V |
| ADCBAT | A1_3 | — | solo se muestra |
| I1 (INA219) | INA1 | se muestra | 2,5 a 4,5 mA |
| I2 (INA228) | INA2 | se muestra | 350 a 650 µA |

- Los límites están en la sección 7 del firmware (constantes `MN_...`).
- ADCBAT no tiene criterio porque falta el divisor del nodo. Para activarlo,
  copiar en `MN_ADB_RAZON` la razón ADCBAT/Vbat de un nodo bueno (página 3).
- **Supuestos por confirmar:**
  - GPIO0 maneja el relé Vin y GPIO2 el relé BAT.
  - INA1 mide la rama de Vin e INA2 la rama de la batería.
  - Si no es así, cambiar `PIN_RELE_VIN` / `PIN_RELE_BAT` o los límites de corriente.
- En este perfil el INA219 trabaja con PGA ±40 mV (máx. 400 mA con 0,1 Ω).
  Su resolución sigue en 0,1 mA por cuenta.
- `MN_RESTAR_REPOSO = true` resta la corriente del paso 1. Usarlo solo si la corriente
  es cero con los relés abiertos.

## INA228

El INA219 con shunt de 0,1 Ω resuelve 10 µV / 0,1 Ω = 100 µA por cuenta.
Su offset puede sumar otros 100 µA o más. Por eso marcaba de 0,6 a 0,7 mA
con un consumo de ~500 µA.

| Shunt del INA228 | Resolución (rango fino) | Error por offset de ±1 µV | Corriente máx. |
|---|---:|---:|---:|
| 15 mΩ (módulo Adafruit) | 5,2 µA | ±67 µA | 2,7 A |
| 0,1 Ω | 0,78 µA | ±10 µA | 410 mA |
| 1 Ω | 0,08 µA | ±1 µA | 41 mA |

- El firmware usa el rango fino (±40,96 mV) si `INA2_IMAX_A × INA2_SHUNT_OHM` cabe en él.
- Promedia 64 conversiones de 1 052 µs. Entrega un dato cada ~135 ms.
- Lee el registro VSHUNT (20 bit) y divide por el shunt. No depende de SHUNT_CAL.
- Para medir ~500 µA, usar un shunt de 0,1 Ω. Con el de 15 mΩ el offset puede llegar a ±67 µA.
- Al cambiar el shunt, actualizar `INA2_SHUNT_OHM` e `INA2_IMAX_A`.

## Perfil hidroestático

La placa hija lleva una sense que convierte 4-20 mA a 0-3,3 V.
A1_0 recibe el hidro a probar. A1_1 recibe el presostato guía de 10 bar (102 mH2O).

1. Conectar la placa. El tester abre la configuración.
2. Elegir el rango del hidro con UP/DOWN (de 10 a 200 mH2O, de 10 en 10).
3. Verificar que Ref y Hid marquen cerca de 0 a presión atmosférica.
4. Apretar OK.
5. Subir la presión por escalones. Mantener cada escalón hasta que la fila 4 muestre `*`.
6. Leer el veredicto.
7. Apretar OK para pasar al siguiente sensor. El rango elegido se mantiene.

```
R2=0.99998 Pt 6 100m
Hid 12.00mA  50.00m
Ref  50.01m  e -0.01
APROBADO e 0.01m   ✓
```

Fila 1: R² y número de puntos. Fila 2: corriente y presión del hidro.
Fila 3: presión del presostato y error actual. Fila 4: veredicto.
DOWN muestra la tabla de puntos, con ✗ en los que pasan la tolerancia.

**Puntos.** Una muestra es estable si en 0,8 s (8 muestras) cada sensor varía menos
de 0,3 % de su fondo de escala. Los puntos quedan separados al menos 5 % del rango
comparable. Una muestra estable cerca de un punto existente se promedia con él.
El rango comparable es el menor entre el rango del hidro y los 102 mH2O del presostato.

**Veredicto**, en este orden:

1. Un punto con |hidro − presostato| sobre la tolerancia: `RECHAZADO e=X m`.
2. Menos de 5 puntos: `Faltan N puntos`.
3. Recorrido bajo 50 % del rango comparable: `Falta rango`.
4. R² bajo 0,999: `RECHAZADO R2 bajo`.
5. Si no hay fallas: `APROBADO`.

Tolerancia por punto = 1 % del rango del hidro + 0,5 % del fondo de escala del presostato (0,51 m).
Los criterios están en la sección 8 del firmware (constantes `HI_...`).

- **Hidros de rango bajo.** Con un hidro de 10 m, la tolerancia queda en 0,61 m (6 %),
  porque domina la exactitud del presostato. Para controlar la exactitud de hidros de
  10 a 30 m, usar un presostato de menor rango y cambiar `HI_PRESO_FS_BAR`.
- **R².** El R² ≥ 0,999 detecta faltas graves de linealidad: una comba de 4 % en un
  hidro de 10 m. Una comba de 1 % pasa. La exactitud la controla el error por punto.
- **Hidros sobre 100 m.** El presostato llega a 102 mH2O. El tester compara solo hasta ahí.
- **Sobrepresión.** Si el presostato pasa el 102 % del rango del hidro, la fila 4 avisa
  `SOBREPRESION` y el tester no toma puntos. Bajar la presión.
- **Lazo abierto.** Si la sense entrega 0 V con 4 mA, un lazo abierto se lee como 4 mA.
  Con una resistencia de 165 Ω (0,66 a 3,3 V) el tester detecta el lazo abierto:
  poner `HI_V_4MA_HID` y `HI_V_4MA_REF` en 0,66.

## Otras placas

SENSE-ADAPT, SOIL-ADAPT, WEATHER-ADAPT, LEMBOX y LEMCONTROL ya tienen R_ID, pero todavía
no tienen test. El tester muestra la placa, su R_ID y, con UP/DOWN, los 8 canales ADS,
los 2 INA y el estado de los chips. Los relés quedan abiertos.

## Salida serie

```
[DET] placa: MININODO  (A0 = 96 cuentas, R_ID ~ 1000 Ohm)
[MININODO] APROBADO;Vin=9.020;Vin_off=0.000;Vbat=4.180;Vsys=9.000;Vsys_bat=3.490;Vcc=3.300;...
[MININODO]   falla: Vcc con Vin
[HIDRO] punto 3: ref 40.010 m  hidro 40.002 m
[HIDRO] APROBADO;rango=100;ptos=6;R2=0.999998;pend=0.99990;offset=-0.004;emax=0.006;span=99.99
```

## Cambios respecto de la v0.0.4

- INA 0x41: INA219 → INA228.
- Detección de placa por R_ID. Reemplaza el selector de resistencias de 330 Ω en serie.
- Test automático del mininodo con OK. Ya no hay control manual de relés con UP/DOWN.
- WiFi apagado: menos ruido en el ADC del ESP8266.
- El LCD escribe solo los caracteres que cambian. La pantalla no parpadea.
- El arranque prueba cada chip una vez. La v0.0.4 llamaba `begin()` 2 veces.
- Comentario de divisores corregido: A0_0 y A0_2 son ÷3, A0_1 y A0_3 son ÷2.
  El código de la v0.0.4 ya hacía eso.

## Verificación

- **Simulador en PC** (`sim_pc/`). Compila el `.ino` real con g++ contra mocks del core
  ESP8266, del bus I2C (registros del INA219 y del INA228), del ADS1115 y del LCD.
  Sin warnings con `-Wall -Wextra -Wformat=2`, con AddressSanitizer y UBSan.
  Para correrlo: `CODE/QA_BOT/V0.1.0.0/sim_pc/correr.sh`.
- **425 pruebas sin fallas:**
  - Detección: 10 placas × 18 combinaciones (R ±2 %, ganancia del ADC ±6 %, 3V3 ±1,5 %).
  - Mininodo: nodo bueno, Vcc baja, I2 alta, diodo abierto, Vin baja, batería baja,
    INA219 saturado y sin INA228. También cancelar con OK y retirar la placa en medio
    del test: los relés quedan abiertos.
  - Hidro: 10, 100 y 200 m buenos, ganancia +3 %, cero +2 m, combas de 1 %, 3 % y 4 %,
    pocos puntos, poco recorrido, sobrepresión, repetición de UP/DOWN y reinicio con OK.
  - LCD: ninguna escritura pasa la columna 20 y el LCD coincide con el framebuffer.
- **No compilado con el core esp8266.** La red de esta sesión no permite descargar el core
  ni las librerías. El firmware usa las mismas librerías y funciones que la v0.0.4,
  más `Wire` por registros y `Serial.printf`.
- **No verificado en hardware:** INA228 real, tiempos de estabilización del mininodo,
  ganancia real del ADC de la placa ESP, conversor 4-20 mA y numeración del conector.

# LEM QA Bot · v0.0.4

Versión original del tester de laboratorio. ESP8266, LCD 20x4, 2 INA219 (0x40 y 0x41)
y 2 ADS1115. OK cambia entre 2 vistas de canales. DOWN conmuta el relé 1.
UP da un pulso de 300 ms al relé 2. La placa se identifica con resistencias de 330 Ω en serie.

# QC LemBot ESP32-C3 · v0.1.0.1

Tester portátil con ESP32-C3, OLED 128x64, encoder y 2 botones. Usa INA228, ADS1115,
BME280, SHT30 y SHT10. Menús: corriente, gráfico, tabla, testers SA, Weather y Soil,
datos en bruto, temperatura y humedad, UART, descarga de batería, configuración y pinout.

En esta versión solo cambió de carpeta. El código no cambió.
La cabecera del archivo todavía dice "Version: 0.1.0.0".
