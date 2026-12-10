# QA Lab · tester de laboratorio (QA Bot)

Equipo fijo de laboratorio para el control de calidad de placas LEM.
No es el QC LemBot / LemPDA portátil: ese está en `CODE/Vx.y.z/` y su historial en `CHANGELOG.md`.

| Versión | Firmware | Uso |
|---|---|---|
| 0.1.0.4 | `V0.1.0.4/qa_bot_v0_1_0_4/qa_bot_v0_1_0_4.ino` | Mininodo: la pantalla de inicio muestra "OK: iniciar prueba". |
| 0.1.0.3 | `V0.1.0.3/qa_bot_v0_1_0_3/qa_bot_v0_1_0_3.ino` | Mininodo: acepta la pila a cualquier carga y compara Vsys y Vcc con Vbat y Vin. Modo carga con UP. |
| 0.1.0.2 | `V0.1.0.2/qa_bot_v0_1_0_2/qa_bot_v0_1_0_2.ino` | Hidro: conversión con 165 Ω (0,66 V = 4 mA = 0 m). Detecta lazo abierto. |
| 0.1.0.1 | `V0.1.0.1/qa_bot_v0_1_0_1/qa_bot_v0_1_0_1.ino` | Referencias del mininodo tomadas de una placa buena (±5 %). Revisa el divisor ADCBAT. |
| 0.1.0.0 | `V0.1.0.0/qa_bot_v0_1_0_0/qa_bot_v0_1_0_0.ino` | Detecta la placa hija y abre su test. INA228 en 0x41. Probada en el tester. |
| 0.0.4 | `V0.0.4/qa_bot_v0_0_4/qa_bot_v0_0_4.ino` | Versión original (2 INA219, vistas fijas de canales). |

```
CODE/QA_LAB/
  README.md                   este archivo
  V0.0.4/qa_bot_v0_0_4/       firmware original
  V0.1.0.0/qa_bot_v0_1_0_0/   primera versión con detección de placas
  V0.1.0.1/qa_bot_v0_1_0_1/   referencias del mininodo
  V0.1.0.2/qa_bot_v0_1_0_2/   conversión del hidro con 165 Ω
  V0.1.0.3/qa_bot_v0_1_0_3/   pila a cualquier carga y modo carga
  V0.1.0.4/qa_bot_v0_1_0_4/   firmware actual
  V0.1.0.4/sim_pc/            simulador en PC de la v0.1.0.4
```

Cada sketch está en una carpeta con su mismo nombre. El IDE de Arduino lo exige.
Anotar aquí los cambios de cada versión nueva del QA Lab.

# LEM QA Bot · v0.1.0.4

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

## Resistencias R_ID de cada PCB

Cada placa hija lleva **una** resistencia R_ID, soldada **entre el pin DET y GND**.
Si la R_ID va entre DET y 3V3, queda en paralelo con los 10 kΩ del tester y DET siempre marca 3,3 V.

| PCB | R_ID (1 %) | Código SMD | Bandas (4 bandas) | V_DET esperado | Ventana de DET |
|---|---:|:---:|---|---:|---|
| MININODO | 1,0 kΩ | 102 / 1001 | marrón, negro, rojo | 0,30 V | 0,15 a 0,36 V |
| SENSE-ADAPT | 1,5 kΩ | 152 / 1501 | marrón, verde, rojo | 0,43 V | 0,36 a 0,50 V |
| SOIL-ADAPT | 2,2 kΩ | 222 / 2201 | rojo, rojo, rojo | 0,59 V | 0,50 a 0,69 V |
| WEATHER-ADAPT | 3,3 kΩ | 332 / 3301 | naranjo, naranjo, rojo | 0,81 V | 0,69 a 0,92 V |
| HIDROESTÁTICO | 4,7 kΩ | 472 / 4701 | amarillo, violeta, rojo | 1,05 V | 0,92 a 1,17 V |
| LEMBOX | 6,8 kΩ | 682 / 6801 | azul, gris, rojo | 1,32 V | 1,17 a 1,53 V |
| LEMCONTROL | 12 kΩ | 123 / 1202 | marrón, rojo, naranjo | 1,77 V | 1,53 a 2,04 V |
| reservada | 27 kΩ | 273 / 2702 | rojo, violeta, naranjo | 2,35 V | 2,04 a 2,74 V |
| (DET en corto) | 0 Ω | — | — | 0,00 V | bajo 0,15 V |
| (sin placa) | sin R_ID | — | — | 3,20 V | sobre 2,74 V |

V_DET = 3,3 V × R_ID / (R_ID + 10 kΩ). El tester muestra DET y la R_ID estimada en la
página 3 del mininodo y en la primera página de las otras placas.

- El error del ADC del ESP8266 es proporcional a la lectura. Por eso los valores siguen
  una escala logarítmica y cada ventana llega hasta la media geométrica con sus vecinas.
  El margen mínimo es de ±11 % de la lectura.
- El firmware incluye el divisor 220k/100k de la placa ESP en el pin A0.
- El tester cambia de placa después de 5 lecturas iguales seguidas (0,5 s).
- La salida serie imprime la tabla de ventanas al arrancar.
- Para agregar una placa, usar la R_ID reservada (27 kΩ) y editar la tabla `PLACAS[]`.

### Calibrar DET

En la primera prueba real, la placa mininodo marcó **DET 0,34 V (R_ID 1,10k)**. Lo esperado
con 1,0 kΩ es 0,30 V. El límite de la ventana es 0,36 V, así que el margen quedó en ~5 %.

1. Medir la R_ID soldada en la placa mininodo con el multímetro.
2. Si mide 1,0 kΩ, conectar la placa y medir la tensión entre DET y GND.
3. Calcular `A0_VREF = 1,0 × V_multímetro / V_pantalla`. Ejemplo: 0,30 / 0,34 = 0,88.
4. Poner ese valor en `A0_VREF` (sección 4 del firmware) y volver a cargar.

Si la R_ID mide 1,1 kΩ, el ADC está bien: cambiarla por 1,0 kΩ.

## Botones

| Pantalla | OK | UP / DOWN |
|---|---|---|
| Mininodo en el inicio | inicia el test | UP: abre el modo carga |
| Mininodo en modo carga | — | UP: carga (relé BAT y relé Vin ON). DOWN: apaga todo y vuelve al inicio |
| Mininodo en test | cancela y abre los relés | — |
| Mininodo con resultado | repite el test | DOWN: página siguiente. UP: página anterior; en la página 1 vuelve al inicio |
| Hidro en configuración | inicia la medición | rango −/+ 10 mH2O (mantener = repetir) |
| Hidro midiendo | reinicia para otro sensor | página principal / tabla de puntos |
| Otras placas y sin placa | — | resumen / canales ADS / INA y chips |

En el mininodo, UP y DOWN no se repiten al mantenerlos apretados. Así, mantener UP no arranca la carga.

## Perfil mininodo

Pantalla de inicio:

```
Placa MININODO
UP: carga bateria

OK: iniciar prueba
```

OK inicia el test. UP abre el modo carga.

### Modo carga

Sirve para cargar la pila del mininodo antes del test. El cargador es el del propio nodo.

1. Poner el mininodo en la placa hija y apretar los pernos.
2. En el inicio, apretar UP. El tester abre el modo carga con los relés todavía abiertos.
3. Apretar UP otra vez. El tester cierra el relé BAT y el relé Vin (9 V), y el nodo carga su pila.
4. Para terminar, apretar DOWN. El tester abre los 2 relés y vuelve al inicio.

```
UP:cargar  DN:stop          UP:cargar  DN:stop
Vbat  3.78V  OFF            Vbat  4.06V  12:34
Ponga el mininodo y         I1 Vin  159.1 mA
apriete los pernos          I2   -14.0 uA
  (antes de cargar)            (cargando)
```

- Fila 2: Vbat (A0_1) y el estado: `OFF`, tiempo de carga (mm:ss), `LLENA` o `CORTE`.
- Fila 3: corriente del INA219 en la rama de Vin (carga + consumo del nodo).
- Fila 4: corriente del INA228 en µA.
- `LLENA`: Vbat ≥ 4,10 V e I1 ≤ 10 mA (el cargador terminó). La carga sigue hasta DOWN.
- `CORTE`: si Vbat pasa 4,30 V, el tester abre los relés para proteger la pila.
- OK no hace nada en el modo carga. Al retirar la placa, los relés se abren.

### Test

Al apretar OK en el inicio, el tester corre esta secuencia (unos 8 s):

1. Relés abiertos. Mide la corriente de reposo (solo informativa).
2. Cierra el relé BAT. Sin Vin, Vsys sale de la pila por el diodo.
3. Cierra también el relé Vin. Mide con la fuente de 9 V. Si la pila no está llena, el nodo la carga.
4. Abre los relés y muestra el resultado.

Resultado de una placa buena con la pila a 3,78 V (fotos del 10-12-2026, corregidas en la v0.1.0.3):

```
Vin 8.95✓ Vbt 4.06✓       Sin Vin/solo BAT 2/3
Vsy 8.61✓ Vcc 3.29✓       Vin 0.47✓ Vbt 3.78✓
I1  159mA✓I2  454uA✓      Vsy 3.57✓ Vcc 3.29✓
ADB 0.64✓ APROBADO        I1 -0.1mA I2  454uA✓
```

- La página 1 muestra los valores del paso 3, salvo **I2, que es la del paso 2** (solo BAT).
- La marca de cada tensión resume sus pruebas en los pasos 2 y 3.
- La página 3 muestra el reposo, la razón ADCBAT/Vbat de los pasos 2 y 3 y la R_ID.

**La pila puede estar a cualquier carga.** El tester acepta Vbat de 3,40 a 4,25 V. Después
compara Vsys y Vcc con lo que corresponde a la Vbat y la Vin medidas. Las constantes están
en la sección 7 del firmware (`MN_...`).

| Prueba | Paso 2 (solo BAT) | Paso 3 (BAT + Vin) | Tolerancia |
|---|---|---|---|
| Vin (A0_0) | máx. 1,0 V (fuga normal: 0,48 V) | 9,06 V | ±5 % |
| Vbat (A0_1) | 3,40 a 4,25 V | 3,40 a 4,25 V | rango |
| Vsys (A0_2) | Vbat − 0,21 V | Vin − 0,21 V | ±5 % del valor esperado |
| Vcc (A0_3) | 3,28 V, o Vsys − 0,15 V si Vsys es baja | igual | ±5 % |
| ADCBAT / Vbat (A1_3) | 0,157 | 0,157 | ±5 % |
| I1, INA219 | se muestra | 1,68 a 250 mA | mín. = 2,10 mA − 20 % |
| I2, INA228 | 440 µA | se muestra | ±20 % |

- **Vbat sube con Vin.** Con la pila descargada, el cargador del nodo la carga en el paso 3
  y la tensión en bornes sube: de 3,78 a 4,06 V en la placa de las fotos.
- **Vsys.** El diodo es Schottky: 0,21 V solo con BAT. Con Vin, la caída va de 0,21 V
  (pila llena) a 0,34 V (cargando a 159 mA). Ambas caben en ±5 % de Vin.
- **Vcc.** Con la pila baja, Vsys queda cerca de 3,3 V y el regulador pierde margen. Por eso
  el valor esperado es el menor entre 3,28 V y Vsys − 0,15 V.
- **I1** incluye la carga de la pila: 2,10 mA con la pila llena y 159 mA con la pila a 3,78 V.
  Por eso solo tiene un mínimo (consumo del nodo − 20 %) y un máximo (250 mA, `MN_I1_MAX_MA`).
- **I2** se revisa solo con BAT, cuando la pila alimenta al nodo: 423 y 454 µA en 2 placas
  buenas. Con Vin depende de la carga de la pila (480 µA llena, −14 µA cargando).
- **Pila bajo 3,40 V.** El nodo sale rechazado por Vbat. Cargar la pila con el modo carga.
- **ADCBAT.** Es un divisor de la batería en el nodo. Da 0,644 V con 4,1 V: la razón es
  0,157, o sea R_arriba = 5,37 × R_abajo. Ejemplos que calzan: 53,6k/10k (E96) o 330k/62k.
  El tester compara la razón y no el voltaje, para que no dependa de la carga de la pila.
- **Confirmado en el tester real:** GPIO0 maneja el relé Vin, GPIO2 el relé BAT, e INA1
  está en la rama de Vin (marca −0,1 mA sin Vin).
- En este perfil el INA219 trabaja con PGA ±40 mV (máx. 400 mA con 0,1 Ω).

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

**Pruebas reales.** Con los relés abiertos (paso 1), el INA228 marcó −73 µA en una placa
y 459 µA en otra. Entonces, según la placa, por el INA228 circula corriente aunque el relé
BAT esté abierto, y el paso 1 no sirve como cero. Por eso `MN_RESTAR_REPOSO` queda en `false`.
Con el shunt de 15 mΩ, el offset puede llegar a ±67 µA. Para medir I2 con más exactitud,
cambiar el shunt por uno de 0,1 Ω (offset de unos ±10 µA).

## Perfil hidroestático

A1_0 recibe el hidro a probar. A1_1 recibe el presostato guía de 10 bar (102 mH2O).
Los 2 canales van al ADS 0x48, que no tiene divisor. En la placa hija, cada lazo
4-20 mA pasa por una resistencia de 165 Ω a GND: V = I × 165 Ω.

| V en A1_x | Corriente | % del rango | Columna de agua (sensor de 0 a X m) |
|---:|---:|---:|---|
| 0,660 V | 4 mA | 0 % | 0 |
| 1,320 V | 8 mA | 25 % | X / 4 |
| 1,980 V | 12 mA | 50 % | X / 2 |
| 2,640 V | 16 mA | 75 % | 3X / 4 |
| 3,300 V | 20 mA | 100 % | X |

columna [m] = (V − 0,66 V) / (3,30 V − 0,66 V) × X

- Hidro: X = rango elegido con UP/DOWN. Presostato: X = 10 bar = 101,97 mH2O.
- Los valores 0,66 V y 3,30 V son teóricos. Si un canal no da justo 0,66 V con 4 mA
  (tolerancia de la resistencia), medir la tensión con 4 mA y con 20 mA y copiarla en
  `HI_V_4MA_HID`, `HI_V_20MA_HID`, `HI_V_4MA_REF` y `HI_V_20MA_REF` (sección 8).

Pantalla de configuración, a presión atmosférica:

```
Vref0.660 Vhid0.660
Rango:  < 100 mH2O >
Ref  0.00 Hid  0.00m
UP/DN rango OK:medir
```

La fila 1 muestra la tensión cruda de cada canal. Sirve para revisar el cero: 0,66 V con 4 mA.


1. Conectar la placa. El tester abre la configuración.
2. Elegir el rango del hidro con UP/DOWN (de 10 a 200 mH2O, de 10 en 10).
3. Verificar que Vref y Vhid marquen cerca de 0,660 V, y Ref y Hid cerca de 0 m, a presión atmosférica.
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
- **Lazo abierto.** Un lazo cortado da 0 V (0 mA). Si un lazo queda fuera de 3,5 a
  20,5 mA, la fila 4 avisa `Hidro fuera 4-20mA` o `Ref fuera 4-20mA` y el tester no toma puntos.
- **Prueba con 2 presostatos de 10 bar.** Un presostato de 10 bar llega a 101,97 m, no a 100 m.
  Con rango 100 m, el "hidro" lee 1,9 % menos: −1,93 m a 100 m. Pasa la tolerancia
  (1,51 m) solo hasta unos 78 m. Esa diferencia es del rango, no del tester.
- **AVISO: protección del ADS.** Un sensor en falla puede dar 21 a 23 mA: de 3,5 a 3,8 V
  sobre los 165 Ω. Con el ADS alimentado con 3,3 V, sus entradas no pueden pasar 3,6 V.
  Poner una resistencia de 1 kΩ en serie entre los 165 Ω y la entrada del ADS. Limita la
  corriente y el error que agrega es menor que 0,02 %.

## Otras placas

SENSE-ADAPT, SOIL-ADAPT, WEATHER-ADAPT, LEMBOX y LEMCONTROL ya tienen R_ID, pero todavía
no tienen test. El tester muestra la placa, su R_ID y, con UP/DOWN, los 8 canales ADS,
los 2 INA y el estado de los chips. Los relés quedan abiertos.

## Salida serie

```
[DET] placa: MININODO  (A0 = 96 cuentas, R_ID ~ 1000 Ohm)
[MININODO] APROBADO;Vin=9.060;Vin_off=0.480;Vbat=4.090;Vbat_bat=4.090;Vsys=8.850;Vsys_bat=3.880;...
[MININODO]   falla: ADCBAT/Vbat con Vin
[HIDRO] punto 3: ref 40.010 m  hidro 40.002 m
[HIDRO] APROBADO;rango=100;ptos=6;R2=0.999998;pend=0.99990;offset=-0.004;emax=0.006;span=99.99
```

## Cambios en la v0.1.0.4

- Mininodo: la fila 4 de la pantalla de inicio muestra "OK: iniciar prueba".

## Cambios en la v0.1.0.3

- Mininodo: la pila puede estar a cualquier carga (3,40 a 4,25 V). Vsys se compara con
  Vbat − 0,21 V (solo BAT) y con Vin − 0,21 V (con Vin). Vcc considera la caída del regulador.
- I1 incluye la carga de la pila: solo tiene mínimo (1,68 mA) y máximo (250 mA).
- I2 se revisa en el paso 2 (solo BAT) con 440 µA ±20 %. La página 1 muestra esa I2.
- Pantalla de inicio nueva: "Placa MININODO" y "UP: carga bateria".
- Modo carga: UP cierra el relé BAT y el relé Vin, DOWN abre todo y vuelve al inicio.
  Muestra Vbat, tiempo, I1 e I2. Corta si Vbat pasa 4,30 V.
- En el resultado, UP en la página 1 vuelve al inicio.
- En el mininodo, UP y DOWN no se repiten al mantenerlos apretados.

## Cambios en la v0.1.0.2

- Hidro: la conversión usa la resistencia de 165 Ω de la placa hija. 0,66 V = 4 mA = 0 m
  y 3,30 V = 20 mA = rango completo. La v0.1.0.1 suponía 0 V con 4 mA: a presión cero
  marcaba 20 % del rango (unos 20 m en un hidro de 100 m).
- La pantalla de configuración muestra la tensión cruda de los 2 canales (Vref y Vhid).
- Detecta el lazo abierto del hidro y del presostato, y no toma puntos con un lazo fuera de 4-20 mA.

## Cambios en la v0.1.0.1

- Referencias del mininodo tomadas de una placa buena en el tester real, con ±5 % en
  cada tensión y ±20 % en cada corriente. Antes había rangos fijos estimados.
- Vsys sin Vin se compara con su referencia (3,88 V). Antes se pedía una caída de diodo
  de 0,45 a 0,95 V, y el diodo real es Schottky (0,21 V).
- Vin sin relé: máximo 1,0 V (la placa buena marca 0,48 V por fuga).
- ADCBAT se revisa: razón ADCBAT/Vbat = 0,157 ±5 %, con y sin Vin.
- La página 3 muestra la razón ADCBAT/Vbat de los 2 pasos, con su marca.
- El log serie agrega Vbat, ADCBAT e I1 del paso 2.

## Cambios de la v0.1.0.0 respecto de la v0.0.4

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
  Para correrlo: `CODE/QA_LAB/V0.1.0.4/sim_pc/correr.sh`.
- **511 pruebas sin fallas:**
  - Detección: 10 placas × 18 combinaciones (R ±2 %, ganancia del ADC ±6 %, 3V3 ±1,5 %).
  - Mininodo: aprueban la placa con la pila llena (4,09 V) y la de las fotos con la pila a
    3,78 V (carga a 159 mA). También aprueba con la pila a 3,45; 3,60; 3,95 y 4,20 V.
  - Modo carga: mantener UP no arranca la carga, UP carga, DOWN apaga y vuelve, `LLENA`,
    corte sobre 4,30 V y relés abiertos al retirar la placa cargando.
    Rechaza Vcc baja, I2 alta, diodo abierto o en corto, caída Vin − Vsys de 0,9 V, Vin baja,
    pila bajo 3,40 V o sobre 4,25 V, fuga de Vin sobre 1 V, divisor ADCBAT equivocado, I1 bajo
    el mínimo o sobre 250 mA, INA219 saturado y falta de INA228.
  - Bordes: Vin, Vcc y la razón ADCBAT pasan con ±4 % y fallan con ±6 %. I2 pasa con
    ±15 % y falla con ±25 %. I1 pasa con −15 % y falla con −25 %.
  - Cancelar con OK y retirar la placa en medio del test: los relés quedan abiertos.
  - Hidro, conversión con 165 Ω: 0,66 V = 0 m, 1,98 V = mitad del rango y 3,30 V = rango
    completo, para 10, 100 y 200 m. A presión cero, la pantalla muestra 0,660 V y 0,00 m.
  - Hidro, veredictos: 10, 100 y 200 m buenos, ganancia +3 %, cero +2 m, combas de 1 %,
    3 % y 4 %, pocos puntos, poco recorrido, presostato de 10 bar como hidro (hasta 100 m
    rechaza, hasta 60 m aprueba), lazo abierto del hidro y del presostato, sobrepresión,
    repetición de UP/DOWN y reinicio con OK.
  - LCD: ninguna escritura pasa la columna 20 y el LCD coincide con el framebuffer.
- **No compilado con el core esp8266.** La red de esta sesión no permite descargar el core
  ni las librerías. El firmware usa las mismas librerías y funciones que la v0.0.4,
  más `Wire` por registros y `Serial.printf`.
- **Probado en hardware (30-11-2026, v0.1.0.0):** perfil mininodo con una placa buena. La secuencia
  de relés, las lecturas, el INA228 y la pantalla funcionan. Las referencias salen de esa prueba.
- **Probado en hardware (01-12-2026, v0.1.0.1):** placa hija del hidro con 2 presostatos.
  Así apareció el error de conversión que corrige la v0.1.0.2.
- **Probado en hardware (10-12-2026, v0.1.0.2):** mininodo bueno con la pila a 3,78 V.
  Salió rechazado por Vbat, Vsys e I1. La v0.1.0.3 corrige esa lógica.
- **No verificado en hardware:** la lógica y el modo carga de la v0.1.0.3, la conversión
  de la v0.1.0.2 con la placa del hidro y la numeración del conector.

# LEM QA Bot · v0.0.4

Versión original del tester de laboratorio. ESP8266, LCD 20x4, 2 INA219 (0x40 y 0x41)
y 2 ADS1115. OK cambia entre 2 vistas de canales. DOWN conmuta el relé 1.
UP da un pulso de 300 ms al relé 2. La placa se identifica con resistencias de 330 Ω en serie.
