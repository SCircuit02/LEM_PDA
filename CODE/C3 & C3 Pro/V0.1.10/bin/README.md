# QC LemBot v0.1.10: firmware compilado (ESP32-C3 SuperMini)

Compilado desde `../tester_esp32_v0_1_10/` con arduino-esp32 3.0.7. Ajustes de la placa:
"ESP32C3 Dev Module", USB CDC On Boot: Enabled, Flash Mode: DIO, flash de 4 MB y
particiones por defecto.

| Archivo | Dirección | Contenido |
|---|---|---|
| `tester_esp32_v0_1_10_completo_0x0.bin` | 0x0 | Todo en un archivo: bootloader, particiones, boot_app0 y firmware |
| `tester_esp32_v0_1_10_bootloader_0x0.bin` | 0x0 | Bootloader |
| `tester_esp32_v0_1_10_partitions_0x8000.bin` | 0x8000 | Tabla de particiones |
| `boot_app0_0xe000.bin` | 0xe000 | Selecciona la app0 al arrancar |
| `tester_esp32_v0_1_10_app_0x10000.bin` | 0x10000 | Firmware |

## Lo que necesitas

- Python 3 con esptool: `pip install esptool`.
- El puerto de la placa. En Windows es `COMx` (Administrador de dispositivos > Puertos).
  En Linux es `/dev/ttyACM0`. En macOS es `/dev/cu.usbmodemXXXX`.
- Cierra el monitor serie (IDE, PuTTY, Tera Term) antes de cargar: el puerto no puede
  estar abierto por otro programa.

Abre la terminal en esta carpeta (`bin/`) y cambia `COMx` por tu puerto.

## Opción A: conservar la Config (recomendada)

Escribe los 4 archivos en sus direcciones. La zona de la Config (NVS, 0x9000 a 0xDFFF)
no se toca:

```
python -m esptool --chip esp32c3 --port COMx --baud 460800 write_flash 0x0 tester_esp32_v0_1_10_bootloader_0x0.bin 0x8000 tester_esp32_v0_1_10_partitions_0x8000.bin 0xe000 boot_app0_0xe000.bin 0x10000 tester_esp32_v0_1_10_app_0x10000.bin
```

## Opción B: un solo archivo (borra la Config)

```
python -m esptool --chip esp32c3 --port COMx --baud 460800 write_flash 0x0 tester_esp32_v0_1_10_completo_0x0.bin
```

Este archivo también escribe 0xFF de 0x9000 a 0xDFFF, que es donde se guarda la Config.
Después de cargarlo, la Config vuelve a los valores por defecto (WiFi inicio = OFF,
etc.).

## Notas sobre esptool

- Si tienes esptool 5.x y no acepta `write_flash`, usa `write-flash` (con guion).
- Si `python -m esptool` no funciona, prueba con `esptool.py` o `esptool` en lugar de
  `python -m esptool`.
- Sin Python también se puede cargar desde Chrome o Edge en
  https://espressif.github.io/esptool-js/: Connect, dirección 0x0, archivo
  `tester_esp32_v0_1_10_completo_0x0.bin` y Program. Esto borra la Config, como la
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
12789dac182bb5bc82f2250e9605c4e02933b58cc18ba44c625365cd39762a47  tester_esp32_v0_1_10_completo_0x0.bin
ddf573e2231b00a5bfdcb7161a7d7c77e8ee48d7587a31885878ca59095c5dfc  tester_esp32_v0_1_10_bootloader_0x0.bin
148b959cbff1c38aa8e1d5c0ba9d612c54997b945e56a63f41223eef650653a1  tester_esp32_v0_1_10_partitions_0x8000.bin
f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0  boot_app0_0xe000.bin
1c180b05fb77d547219ce670abd577dd82222bd8823ffcfcedec75dad0512a4b  tester_esp32_v0_1_10_app_0x10000.bin
```
