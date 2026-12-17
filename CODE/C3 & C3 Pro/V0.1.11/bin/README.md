# QC LemBot v0.1.11: firmware compilado (ESP32-C3 SuperMini)

Compilado desde `../tester_esp32_v0_1_11/` con arduino-esp32 3.0.7. Ajustes de la placa:
"ESP32C3 Dev Module", USB CDC On Boot: Enabled, Flash Mode: DIO, flash de 4 MB y
Partition Scheme "Default 4MB with spiffs". Ese esquema tiene dos particiones de app de
1,25 MB (app0 y app1) para la actualización por WiFi. El bootloader y la tabla de
particiones son iguales a los de la 0.1.10.

| Archivo | Dirección | Contenido |
|---|---|---|
| `tester_esp32_v0_1_11_completo_0x0.bin` | 0x0 | Todo en un archivo: bootloader, particiones, boot_app0 y firmware |
| `tester_esp32_v0_1_11_bootloader_0x0.bin` | 0x0 | Bootloader |
| `tester_esp32_v0_1_11_partitions_0x8000.bin` | 0x8000 | Tabla de particiones |
| `boot_app0_0xe000.bin` | 0xe000 | Selecciona la app0 al arrancar |
| `tester_esp32_v0_1_11_app_0x10000.bin` | 0x10000 | Firmware. Es también el archivo para la actualización por WiFi |

## Actualizar por WiFi (OTA)

Desde la 0.1.11, puedes actualizar el equipo por WiFi desde su página web
(pestaña **Equipo** > **Actualizar firmware**). Usa solo el archivo
`tester_esp32_v0_1_11_app_0x10000.bin`. El `_completo`, el bootloader y la tabla de
particiones no sirven para la OTA: la página y el equipo los rechazan.

La guía completa está en `DOCS/Guia_OTA_QC_LemBot_C3.md`.

Los equipos con la 0.1.10 o una anterior no tienen OTA. Carga la 0.1.11 por USB una
vez (opción A, abajo). Desde ahí, carga las versiones nuevas por WiFi.

## Lo que necesitas

- Python 3 con esptool: `pip install esptool`.
- El puerto de la placa. En Windows es `COMx` (Administrador de dispositivos > Puertos).
  En Linux es `/dev/ttyACM0`. En macOS es `/dev/cu.usbmodemXXXX`.
- Cierra el monitor serie (IDE, PuTTY, Tera Term) antes de cargar: el puerto no puede
  estar abierto por otro programa.

Abre la terminal en esta carpeta (`bin/`) y cambia `COMx` por tu puerto.

## Opción A: conservar la Config (recomendada)

Escribe los 4 archivos en sus direcciones. La zona de la Config (NVS, 0x9000 a 0xDFFF)
no cambia:

```
python -m esptool --chip esp32c3 --port COMx --baud 460800 write_flash 0x0 tester_esp32_v0_1_11_bootloader_0x0.bin 0x8000 tester_esp32_v0_1_11_partitions_0x8000.bin 0xe000 boot_app0_0xe000.bin 0x10000 tester_esp32_v0_1_11_app_0x10000.bin
```

## Opción B: un solo archivo (borra la Config)

```
python -m esptool --chip esp32c3 --port COMx --baud 460800 write_flash 0x0 tester_esp32_v0_1_11_completo_0x0.bin
```

Este archivo también escribe 0xFF de 0x9000 a 0xDFFF, la zona de la Config.
Después de cargarlo, la Config vuelve a los valores por defecto (WiFi inicio = OFF,
etc.).

## Después de una actualización por WiFi

Si el equipo se actualizó por WiFi, puede estar arrancando desde la app1. Para cargar
por USB, usa la opción A o la opción B. No escribas solo la app en 0x10000: el equipo
seguiría arrancando la app1 y no verías el cambio. El archivo `boot_app0_0xe000.bin`
hace arrancar la app0.

## Notas sobre esptool

- Si tienes esptool 5.x y no acepta `write_flash`, usa `write-flash` (con guion).
- Si `python -m esptool` no funciona, prueba con `esptool.py` o `esptool` en lugar de
  `python -m esptool`.
- Sin Python, también puedes cargarlo desde Chrome o Edge en
  https://espressif.github.io/esptool-js/: Connect, dirección 0x0, archivo
  `tester_esp32_v0_1_11_completo_0x0.bin` y Program. Esto borra la Config, como la
  opción B.

## Si esptool no conecta

1. Baja la velocidad: `--baud 115200`.
2. Pon la placa en modo de carga. Mantén apretado BOOT (GP9) mientras conectas el USB
   o mientras pulsas RESET. Suelta BOOT cuando esptool muestre "Connecting...".
3. Al terminar, pulsa RESET o desconecta y vuelve a conectar el USB.

## Después de cargar

Abre el monitor serie a 115200 baud. El equipo imprime el encabezado con la versión del
firmware y el menú principal. Si abres el monitor después del arranque, el equipo lo
detecta y vuelve a imprimir el encabezado y la pantalla actual. Si no aparece nada,
pulsa Enter: Enter siempre repite la pantalla.

## SHA-256

```
53d403ce91bae00b5a587d601160f36ff985d7dc5fc4ff5b6d10b777e8cdfc52  tester_esp32_v0_1_11_completo_0x0.bin
ddf573e2231b00a5bfdcb7161a7d7c77e8ee48d7587a31885878ca59095c5dfc  tester_esp32_v0_1_11_bootloader_0x0.bin
148b959cbff1c38aa8e1d5c0ba9d612c54997b945e56a63f41223eef650653a1  tester_esp32_v0_1_11_partitions_0x8000.bin
f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0  boot_app0_0xe000.bin
7430df37ca083885e71361f374b5b6b8a4f7fe4d03ed69a566cad9836b9711c6  tester_esp32_v0_1_11_app_0x10000.bin
```
