# LEM_PDA · firmwares de testers LEM

Este repositorio tiene 2 familias de equipos. No comparten código ni numeración de versiones.

| Familia | Carpeta | Equipo |
|---|---|---|
| **QC LemBot / LemPDA** | `CODE/Vx.y.z/` | Tester **portátil** de terreno. ESP32-C3, C6 o S3, con batería, OLED o GUI web. |
| **QA Lab** | `CODE/QA_LAB/` | Tester **de laboratorio** (QA Bot). ESP8266, LCD 20x4 y placas hijas de test. Queda fijo en el mesón. |

## Orden de las carpetas

```
README.md                       este archivo
CHANGELOG.md                    cambios del QC LemBot / LemPDA (portátil)
CODE/
  V0.1.0.1/ ... V0.2.2/         QC LemBot / LemPDA portátil: una carpeta por versión
  EXTRAS/                       equipos auxiliares
    esp32s2_sdi12_web/          gestor SDI-12 por WiFi (ESP32-S2)
    nano_medidor_corriente/     medidor de corriente (Arduino Nano + INA228 + OLED)
  TEST/                         sketches de prueba de hardware
    test_i2c_oled_c3/           I2C y OLED del ESP32-C3
  QA_LAB/                       tester de laboratorio QA Bot (tiene su propio README)
    V0.0.4/qa_bot_v0_0_4/
    V0.1.0.0/qa_bot_v0_1_0_0/
    V0.1.0.1/qa_bot_v0_1_0_1/
    V0.1.0.2/qa_bot_v0_1_0_2/
    V0.1.0.3/qa_bot_v0_1_0_3/
    V0.1.0.4/qa_bot_v0_1_0_4/
    V0.1.0.4/sim_pc/            simulador en PC del QA Bot
DOCS/                           manual y pinout del QC LemBot
```

## QC LemBot / LemPDA (portátil)

| Versión | Carpeta | MCU | Nota |
|---|---|---|---|
| 0.2.2 | `CODE/V0.2.2/esp-s3-v0.2.2/` | ESP32-S3 LOLIN Mini | portal web cautivo |
| 0.2.1 | `CODE/V0.2.1/` | ESP32-S3 LOLIN Mini | |
| 0.2.0 | `CODE/V0.2.0/` | ESP32-C6 y ESP32-S3 | un `.ino` por MCU |
| 0.1.6 | `CODE/V0.1.6/tester_esp32_v0_1_6/` | ESP32-C3 | sin pantalla, solo web |
| 0.1.5 | `CODE/V0.1.5/` | ESP32-C3 | |
| 0.1.4 | `CODE/V0.1.4/` | ESP32-C3 | versión del manual |
| 0.1.3 | `CODE/V0.1.3/` | ESP32-C3 | |
| 0.1.2 | `CODE/V0.1.2/` | ESP32-C3 | |
| 0.1.0.1 | `CODE/V0.1.0.1/` | ESP32-C3 | firmware original |

- El detalle de cada versión está en `CHANGELOG.md`.
- El manual (v0.1.4) y el pinout del S3 (v0.2.0) están en `DOCS/`.

## QA Lab (laboratorio)

| Versión | Carpeta | Nota |
|---|---|---|
| 0.1.0.4 | `CODE/QA_LAB/V0.1.0.4/qa_bot_v0_1_0_4/` | mininodo: "OK: iniciar prueba" en la pantalla de inicio |
| 0.1.0.3 | `CODE/QA_LAB/V0.1.0.3/qa_bot_v0_1_0_3/` | mininodo: pila a cualquier carga y modo carga |
| 0.1.0.2 | `CODE/QA_LAB/V0.1.0.2/qa_bot_v0_1_0_2/` | hidro: conversión con 165 Ω (0,66 V = 0 m) y lazo abierto |
| 0.1.0.1 | `CODE/QA_LAB/V0.1.0.1/qa_bot_v0_1_0_1/` | referencias de una placa mininodo buena (±5 %) y revisión de ADCBAT |
| 0.1.0.0 | `CODE/QA_LAB/V0.1.0.0/qa_bot_v0_1_0_0/` | detección de placas hijas, INA228, tests de mininodo e hidroestático |
| 0.0.4 | `CODE/QA_LAB/V0.0.4/qa_bot_v0_0_4/` | versión original |

- El hardware, el conector, las R_ID y los tests están en `CODE/QA_LAB/README.md`.

## Reglas del repositorio

- Crear una carpeta nueva para cada versión. No sobrescribir una versión anterior.
- Portátil: carpeta `CODE/Vx.y.z/` y entrada en `CHANGELOG.md`.
- Laboratorio: carpeta `CODE/QA_LAB/Vx.y.z/` y entrada en `CODE/QA_LAB/README.md`.
- El IDE de Arduino pide que cada `.ino` esté en una carpeta con su mismo nombre.
  Las versiones nuevas ya vienen así. En las antiguas, el IDE ofrece crear esa carpeta al abrir el archivo.
- Indicar en el encabezado de cada `.ino` el MCU y la versión.
