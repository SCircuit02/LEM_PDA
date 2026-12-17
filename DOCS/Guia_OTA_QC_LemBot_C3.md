# Guía: actualizar los tester C3 por WiFi (OTA)

Esta guía es para el QC LemBot con ESP32-C3 SuperMini (normal o "Pro"), desde la
versión 0.1.11. OTA ("over the air") quiere decir cargar el firmware por WiFi, sin
cable USB.

Las otras placas no tienen OTA. Actualiza el S3, el C6 y el S2 por USB. El Arduino
Nano no tiene WiFi.

## Resumen

1. **Una sola vez por equipo:** carga la 0.1.11 por USB. La 0.1.10 y las anteriores
   no tienen OTA.
2. **Desde ahí:** carga cada versión nueva por WiFi, desde el teléfono o desde una PC.

Cada equipo tiene su propia red WiFi. Por eso actualizas un equipo por vez.

## Lo que necesitas

- El archivo de la app de la versión nueva: `tester_esp32_vX_Y_Z_app_0x10000.bin`.
  Está en `CODE/C3 & C3 Pro/VX.Y.Z/bin/`. También sirve el `.ino.bin` de
  "Exportar binario compilado" del Arduino IDE.
- Un teléfono o una PC con WiFi y un navegador: Chrome, Edge, Firefox o Safari.
- La clave de la actualización. Es la misma clave de la red WiFi del equipo:
  `12345678`, si no la cambiaste en el código.
- Solo para el paso 1: un cable USB y esptool (o el Arduino IDE).

## Paso 1: cargar la 0.1.11 por USB (una sola vez)

Haz este paso en cada equipo que tenga la 0.1.10 o una versión anterior.

1. Conecta el equipo a la PC por USB.
2. Cierra el monitor serie, si está abierto.
3. Abre una terminal en la carpeta `CODE/C3 & C3 Pro/V0.1.11/bin/`.
4. Escribe este comando. Cambia `COMx` por el puerto de la placa.

```
python -m esptool --chip esp32c3 --port COMx --baud 460800 write_flash 0x0 tester_esp32_v0_1_11_bootloader_0x0.bin 0x8000 tester_esp32_v0_1_11_partitions_0x8000.bin 0xe000 boot_app0_0xe000.bin 0x10000 tester_esp32_v0_1_11_app_0x10000.bin
```

5. Espera a que esptool termine y reinicie la placa.
6. Abre el monitor serie a 115200 baud.
7. Verifica que el encabezado diga `QC LemBot 0.1.11`.

Este comando conserva la Config. El `README.md` de la carpeta `bin/` explica cómo
encontrar el puerto y qué hacer si esptool no conecta.

El Arduino IDE también sirve. Usa estos ajustes: placa "ESP32C3 Dev Module", USB CDC
On Boot: Enabled, Flash Mode: DIO y Partition Scheme: "Default 4MB with spiffs
(1.2MB APP/1.5MB SPIFFS)".

## Paso 2: actualizar un equipo por WiFi

> **AVISO:** Si el equipo pierde la alimentación durante el envío, o en los 10 s que
> siguen al reinicio, queda con el firmware anterior. El equipo no se daña, pero
> tienes que repetir la actualización. Alimenta el equipo con una fuente estable
> antes de empezar.

1. Descarga el archivo de la app al teléfono o a la PC. Hazlo antes de conectarte a
   la red del equipo: esa red no tiene internet.
2. Enciende la red WiFi del equipo:
   - Con pantalla: en el menú principal, entra a **WiFi** (la última opción). La red
     se enciende al entrar.
   - Sin pantalla: la red se enciende sola al arrancar.
   - Por el USB serie: escribe `12` y pulsa Enter.
3. Lee el nombre de la red en la pantalla **WiFi / Web** o en el monitor serie:
   `LemPDA-XXXX`.
4. Conecta el teléfono a esa red con la clave `12345678`.
5. Si el teléfono avisa que la red no tiene internet, elige seguir conectado.
6. Si el teléfono abre una ventana para iniciar sesión en la red, ciérrala. Esa
   ventana a veces no deja elegir archivos.
7. Abre el navegador y escribe `http://192.168.4.1`.
8. Toca la pestaña **Equipo** y baja hasta **Actualizar firmware (por WiFi)**.
9. Toca el botón del archivo y elige el `.bin`. La página revisa el archivo y
   muestra su versión.
10. Escribe la clave en **Clave**.
11. Toca **Actualizar** y acepta la pregunta.
12. Espera. La barra muestra el envío. Después aparece "Grabando y verificando…".
13. No cierres la página. El equipo se reinicia solo al terminar.
14. Si el teléfono no vuelve solo a la red `LemPDA-XXXX`, conéctalo de nuevo.
15. Espera el mensaje "Listo: el equipo tiene el firmware X.Y.Z". La página se recarga
    sola.
16. Verifica la versión en **Equipo > Sistema > Firmware**.

Cuenta con 1 o 2 minutos por equipo.

Después de la actualización, la red WiFi queda encendida aunque Config > WiFi inicio
esté en OFF. Para apagarla, entra a **WiFi** y pulsa OK. En el próximo arranque, la
red vuelve a seguir la Config.

## Qué hace el equipo

- El equipo graba el archivo en la otra partición de la flash (app0 o app1). El
  firmware actual no cambia mientras llega el archivo.
- Al final verifica la imagen: el chip, la suma y el SHA-256. Solo si todo está bien,
  elige la partición nueva para el próximo arranque.
- Responde a la página y 1,5 s después se reinicia.
- Arranca con el firmware nuevo. La pantalla muestra "Actualizado por WiFi".
- Si el firmware nuevo funciona 10 s, queda confirmado. El USB serie muestra
  "OTA: el firmware nuevo funciona y queda confirmado".
- Si el firmware nuevo se reinicia o se cuelga en esos 10 s, el equipo vuelve solo
  al anterior. La pantalla muestra "Volvio al anterior". La página avisa "El equipo
  volvió al firmware anterior".
- Si el equipo pierde la alimentación en esos 10 s, también vuelve al anterior, pero
  sin el aviso.
- Pasados los 10 s, el firmware nuevo queda aunque falle después. En ese caso,
  carga otro firmware por USB.
- La Config (EEPROM) no cambia. El equipo pierde las muestras de corriente grabadas.
- El equipo no acepta la actualización mientras corre una prueba, la descarga de
  batería o una tarea SDI-12.

## Si algo falla

<!-- es-lint-disable -->
| Mensaje de la página | Qué hacer |
|---|---|
| "Clave incorrecta" | Escribe la clave de la red WiFi del equipo. |
| "Hay una prueba en curso…", "Hay una descarga de batería en curso…", "Hay una tarea SDI-12 de la web en curso…", "El equipo está usando el bus SDI-12…" | Espera a que termine o detenla. Después toca **Actualizar** otra vez. |
| "Ese archivo es la tabla de particiones…", "Ese archivo es el bootloader o el _completo…", "Ese archivo no es un firmware de ESP32 (.bin)", "El archivo es muy chico…" | Elige el archivo `_app_0x10000.bin`. |
| "Ese firmware es para ESP32-S3, no para el ESP32-C3" (u otro chip) | El archivo es de otra placa. Elige el del tester C3. |
| "Ese firmware no se puede cargar por WiFi…" | El archivo no trae OTA (por ejemplo, la 0.1.10). Cárgalo por USB solo si de verdad lo necesitas: después, la próxima actualización también tendrá que ser por USB. |
| "El archivo (… KB) no entra en la partición (1280 KB)" | El firmware es demasiado grande. Avisa a quien lo compiló. |
| "El archivo no pasó la verificación…" | El archivo está dañado. Descárgalo de nuevo. |
| "Se cortó la conexión…", "El envío tardó demasiado…", "Sin conexión con el equipo" | Acércate al equipo y repite la actualización. La antena del C3 trabaja con poca potencia (8,5 dBm): quédate a pocos metros. |
| "El equipo volvió al firmware anterior…" | El firmware nuevo no arrancó bien y el equipo sigue con el anterior. Avisa a quien lo compiló. |
| "El firmware actual se cargó con un esquema de particiones sin OTA…" | Haz el paso 1 por USB. |
| "El equipo ya se actualizó y se está reiniciando" | Espera a que el equipo vuelva y recarga la página. |
| "No se pudo ver si terminó…" | Conéctate de nuevo a la red y recarga la página. Verifica la versión en **Sistema**. |
<!-- es-lint-enable -->

En todos estos casos, salvo "El equipo volvió al firmware anterior", el firmware
del equipo no cambió.

## Actualizar varios equipos

1. Descarga el archivo de la app una sola vez.
2. Haz una lista con la red (`LemPDA-XXXX`) y la versión de cada equipo.
3. Haz el paso 1 en los equipos que tengan la 0.1.10 o una versión anterior.
4. Actualiza primero un solo equipo y pruébalo antes de seguir.
5. Actualiza los demás equipos de a uno (paso 2). El teléfono se conecta a una sola
   red a la vez.
6. Anota la versión nueva de cada equipo cuando la página diga "Listo".
7. Si un equipo vuelve al firmware anterior, detén la ronda y avisa a quien compiló
   el firmware.

## Desde una PC (curl)

Conecta la PC a la red del equipo. Después escribe este comando. Cambia el nombre
del archivo por el de la versión que cargas.

```
curl -F "fw=@tester_esp32_v0_1_11_app_0x10000.bin" "http://192.168.4.1/api/ota?k=12345678"
```

- Respuesta buena: `{"ok":true,"ver":"0.1.11","bytes":1208320,"part":"app1"}`. El
  equipo se reinicia 1,5 s después.
- Respuesta con error: `{"ok":false,"err":"…"}`, con el código HTTP del problema
  (400, 403, 409, 413, 415, 422 o 500). El texto de `err` es el mismo de la tabla
  anterior.

Para revisar la clave y el tamaño antes de enviar el archivo:

```
curl "http://192.168.4.1/api/ota/check?k=12345678&size=1208320"
```

## Probar la OTA en tu equipo

Puedes probar la actualización con la misma 0.1.11:

1. Haz el paso 2 con el archivo `tester_esp32_v0_1_11_app_0x10000.bin`.
2. La página pregunta "El equipo ya tiene la versión 0.1.11. ¿Cargarla igual?".
   Acepta.
3. Verifica que la pantalla muestre "Actualizado por WiFi".
4. Verifica que **Equipo > Sistema > Partición** cambie de `app0` a `app1`.

## Volver a cargar por USB

Usa el USB cuando la OTA no sirve: por ejemplo, para cargar un firmware sin OTA o si
el equipo no arranca.

> **AVISO:** Después de una OTA, el equipo puede estar arrancando desde app1. Si
> escribes solo la app en 0x10000, el equipo sigue arrancando la app1 y no ves el
> cambio. Escribe siempre los 4 archivos del paso 1: `boot_app0_0xe000.bin` hace
> arrancar la app0.

El Arduino IDE también escribe los 4 archivos. El archivo `_completo_0x0.bin`
también sirve, pero borra la Config.

## Para preparar una versión nueva (desarrollo)

- Mantén en el código la actualización por WiFi: `OTA_ID`, `verifyRollbackLater()`,
  `otaBootCheck()` al principio del `setup()`, `otaTick()` en el `loop()` y las rutas
  `/api/ota` y `/api/ota/check` de la web. Sin eso, la próxima actualización tendrá
  que ser por USB.
- Cambia `FW_VERSION`. Usa hasta 15 caracteres: letras, números, `.`, `-` y `_`. La
  página compara la versión del archivo con la del equipo.
- Compila con los ajustes del paso 1. La app no puede pasar de 1.310.720 bytes
  (1280 KB). La 0.1.11 ocupa 1.208.320 bytes.
- En el Arduino IDE, usa **Sketch > Export Compiled Binary** (Exportar binario
  compilado). El archivo para la OTA es `build/esp32.esp32.esp32c3/<nombre>.ino.bin`.
  No uses el `.merged.bin`.
- Copia ese archivo a la carpeta `bin/` de la versión, con el nombre
  `tester_esp32_vX_Y_Z_app_0x10000.bin`.
- Antes de repartir el archivo, actualiza un equipo de prueba. Verifica que llegue a
  "Listo" y que siga funcionando después de los 10 s.

## Seguridad

- Cualquiera que esté conectado a la red del equipo y sepa la clave puede cargar un
  firmware.
- Para cambiar la clave, cambia en el código `AP_PASS` (la clave de la red, de 8 a 63
  caracteres) u `OTA_CLAVE` (solo la clave de la actualización). La clave nueva vale
  desde que cargas ese firmware.
- El equipo revisa que el archivo sea una app del tester C3 con OTA. Esa revisión no
  es una firma digital: no protege contra un firmware hecho a propósito para pasarla.

## Pruebas de la 0.1.11

La 0.1.11 pasó estas pruebas en PC y en el emulador QEMU del ESP32-C3, con el
bootloader real y una flash emulada:

- OTA buena de app0 a app1 y de app1 a app0, con la confirmación a los 10 s.
- Una OTA mientras el firmware nuevo espera la confirmación: primero lo confirma.
- Firmware nuevo que se cuelga o se reinicia a los 3 s: el equipo vuelve al anterior,
  también en una segunda OTA y desde app1.
- Corte de luz durante el envío y durante los 10 s: el equipo sigue con el anterior.
- Archivos malos: clave incorrecta, archivo dañado, otro chip, envío cortado, más o
  menos bytes que los anunciados y la 0.1.10 real. En todos, el firmware actual no
  cambió.

Falta probar la OTA en el equipo real, sobre todo el envío por WiFi desde el teléfono.
