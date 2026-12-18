# Changelog - QC LemBot / LemPDA

Convenciones:
- `CODE/` se ordena por MCU: `C3 & C3 Pro`, `S3`, `C6`, `S2` y `Arduino Nano`.
- Cada versión va en su propia carpeta `CODE/<MCU>/Vx.y.z/`.
- La serie 0.x es de desarrollo. La 1.0 queda reservada para el firmware listo para terreno.
- El encabezado de cada `.ino` indica el MCU para el que está hecho.
- Nombres de archivo del S3: `esp-s3-v0.2.x`.

## 0.1.11 - ESP32-C3 SuperMini (normal o "Pro") con pantalla, botones y web
Carpeta `CODE/C3 & C3 Pro/V0.1.11/tester_esp32_v0_1_11/`, con `tester_esp32_v0_1_11.ino` e `index_html.h` en la misma carpeta. El firmware compilado está en `CODE/C3 & C3 Pro/V0.1.11/bin/`. La guía para actualizar los equipos por WiFi está en `DOCS/Guia_OTA_QC_LemBot_C3.md`. El manual de usuario de esta versión es `DOCS/QC_LemBot_Manual_v0.1.11.docx`. Mismo pinout que la 0.1.10.
- **Actualización por WiFi (OTA)** desde la página web: pestaña Equipo > "Actualizar firmware (por WiFi)".
  - Eliges el `_app_0x10000.bin` de la carpeta `bin/` (o el `.ino.bin` de "Exportar binario compilado") y escribes la clave. Por defecto, la clave es la misma de la red WiFi (`OTA_CLAVE`).
  - La página revisa el archivo antes de enviarlo: que sea una app del ESP32-C3 con la marca de OTA del tester, y su versión. Avisa si el archivo tiene la misma versión que el equipo o una más vieja.
  - Desde una PC también sirve curl: `curl -F "fw=@archivo.bin" "http://192.168.4.1/api/ota?k=<clave>"`.
  - La primera vez hay que cargar la 0.1.11 por USB: la 0.1.10 y las anteriores no tienen OTA.
- **El firmware actual no cambia** hasta que el nuevo llega completo y pasa la verificación (chip, suma y SHA-256). El equipo graba el nuevo en la otra partición (app0 o app1) y después se reinicia con él.
- **Archivos y pedidos que el equipo rechaza**, sin tocar el firmware actual:
  - Clave incorrecta (403). Equipo ocupado con una prueba, la descarga de batería o una tarea SDI-12 (409).
  - Archivo más grande que la partición (413).
  - Firmware de otro chip, el `_completo`, el bootloader, la tabla de particiones o un firmware sin OTA, como la 0.1.10 (415). Con un firmware sin OTA, la próxima actualización tendría que ser por USB.
  - Archivo dañado (422). Envío cortado, o con más o menos bytes que los anunciados (400).
- **Vuelta al anterior (rollback):** si el firmware nuevo se reinicia, se cuelga o pierde la alimentación en sus primeros 10 s, el bootloader vuelve al anterior. Pasados los 10 s, el nuevo queda confirmado.
- Después de una OTA, la red WiFi arranca encendida (aunque Config > WiFi inicio esté en OFF), para que la página vea la versión nueva. La pantalla de bienvenida muestra "Actualizado por WiFi" o "Volvio al anterior".
- La pantalla y el USB serie muestran el avance de la actualización. Equipo > Sistema muestra la partición en uso.
- Partition Scheme: "Default 4MB with spiffs", el de siempre. La app ocupa 1.208.320 de los 1.310.720 bytes de la partición. El bootloader y la tabla de particiones son iguales a los de la 0.1.10.
- Interno: `verifyRollbackLater()` devuelve true, así que el core no confirma solo el firmware nuevo. `otaConfirm()` lo confirma a los 10 s. La marca `otaRtc` (RAM del RTC) avisa al firmware nuevo que viene de una OTA. `OTA_ID` ("QCLB-OTA1|C3|<versión>|") marca los firmwares que se pueden cargar por WiFi.
- Pruebas: el arnés de lógica (381 pruebas), 151 mutaciones (todas detectadas), 120 pantallas OLED y la página en un teléfono emulado (Playwright). La OTA también se probó en el emulador QEMU con el bootloader real: OTA buena en los dos sentidos, vuelta al anterior, cortes de luz y archivos malos. Falta probarla en el equipo real.

## 0.1.10 - ESP32-C3 SuperMini (normal o "Pro") con pantalla, botones y web
Carpeta `CODE/C3 & C3 Pro/V0.1.10/tester_esp32_v0_1_10/`, con `tester_esp32_v0_1_10.ino` e `index_html.h` en la misma carpeta. El firmware compilado está en `CODE/C3 & C3 Pro/V0.1.10/bin/`; su `README.md` explica cómo cargarlo con esptool. Mismo pinout que la 0.1.9, sin el SHT10.
- **El menú serie sale solo al arrancar.** El USB serie imprime un encabezado con la versión del firmware, "Arrancando...", lo que se detectó y el menú principal. No hace falta escribir `menu`.
  - Lo del arranque queda en un buffer de 2 KB hasta que la PC lee el puerto.
  - Si el monitor serie se abre después, el equipo intenta detectarlo (la PC empieza a pedir datos por el USB) y vuelve a imprimir el encabezado y la pantalla actual. Si recién llegó un comando, solo sale su respuesta.
  - Enter siempre repite la pantalla, por si no aparece nada.
- **CR+LF al final de cada línea** del USB serie. Antes era solo LF, y en PuTTY, Tera Term y las terminales web el texto salía en escalera.
- **Terminales que envían cada tecla** (PuTTY, Tera Term, `arduino-cli monitor`, terminales web):
  - El equipo muestra lo que se escribe, Backspace borra y Enter (CR solo) ejecuta.
  - Sin Enter, el comando se toma a los 1,5 s (a los 5 s si la terminal ya mandó algún Enter).
  - Las flechas, las teclas F y las otras teclas especiales (secuencias ESC) se ignoran.
  - Si mientras se escribe llega una línea de datos, una pantalla nueva o algo del UART Monitor, sale en su propia línea y lo escrito se vuelve a mostrar debajo.
  - Con el monitor del IDE (manda la línea entera al pulsar Enter) todo sigue igual, con el eco `> 12`.
- **Se quitó el SHT10.** No se va a usar porque en la placa comparte pines con buses que ya están ocupados. En la 0.1.9 usaba GP7 (el SDI-12 TX) y GP10.
  - Se quitó de Temp & Hum, Datos RAW, el menú serie, la web (botón "Leer SHT10", su fila y `/api/sht10`) y el JSON (`s10t`, `s10h`).
  - Weather-QC compara el SHT30 con el BME280 (±3 °C y ±10 %). Ya no usa GP6/GP7: arranca aunque el bus SDI-12 esté tomado, y una tarea SDI-12 de la web sigue mientras corre.
  - Sense-QC sigue esperando a que se libere el bus, porque usa GP6/GP7.
  - GP10 queda libre (Pinout: "GP4, GP10 y GP21 libres"). Ya no hace falta la librería SHT1x.
- UART Monitor: un LF solo o un CR solo se reenvían como CR+LF. Con CR+LF ya no queda una línea vacía entre líneas en la pantalla y en la web.
- Compilar con "USB CDC On Boot: Disabled" da un error que pide elegir "Enabled". Sin CDC, el menú saldría por la UART0 y el USB quedaría mudo.
- La pantalla de bienvenida, el menú serie y la web toman la versión de `FW_VERSION`.
- Interno: `serialHostTick()` ve si la PC lee el puerto (tokens IN del endpoint de la consola USB). `serEchoBreak()` y `serEchoRedraw()` mantienen en su línea lo que se escribe tecla a tecla.

## 0.1.9 - ESP32-C3 SuperMini (normal o "Pro") con pantalla, botones y web
Carpeta `CODE/C3 & C3 Pro/V0.1.9/tester_esp32_v0_1_9/`, con `tester_esp32_v0_1_9.ino` e `index_html.h` en la misma carpeta. Mismo pinout y misma web que la 0.1.8.
- **Menú completo por el USB serie** (115200 baudios). Funciona con o sin pantalla y sin WiFi. Es el mismo menú del equipo, con números:
  - Enter (o `?`) repite la pantalla actual. `0` vuelve. `menu` va al menú principal desde cualquier pantalla, igual que el botón del encoder.
  - Cada número hace lo mismo que el botón de esa pantalla. Cada pantalla se imprime al entrar, por los botones, la web o un comando. Así la pantalla y el monitor serie muestran siempre lo mismo.
  - Menú principal: las 12 opciones, la batería, la red, si hay pantalla, el estado de los sensores y lo que corre en segundo plano.
  - Corriente: `1` reinicia la medición (no durante una descarga) y `2` imprime las muestras.
  - Sense-QC y Weather-QC: `1` inicia o repite la prueba. Si no puede, dice por qué: otra prueba en curso, INA228 sin respuesta o bus SDI-12 tomado. Mientras la prueba corre, sale una línea por segundo. Al terminar, sale el resultado con el detalle. `0` cancela.
  - Descarga Bat: `1` inicia. Sale una línea por segundo (`t_s;V;I;mAh;mWh`). `0` la para y muestra el resultado: BUENA, REGULAR o MALA, mAh, mWh, corriente pico y duración.
  - Soil-QC: con cada dato nuevo de la sonda sale una línea con los promedios y los extremos.
  - Config: el número del ítem lo edita. Se escribe el valor nuevo, con coma o punto decimal, y se revisa el rango (el mismo de la web). `d` = valor por defecto, `-` = cancelar. WiFi inicio acepta ON/OFF o 1/0. `14` (RESET ALL) pide confirmación con `s`.
  - Pinout: el conector de la placa y los GPIO, en texto.
  - WiFi: la red, la clave, la IP y el estado. `1` enciende o apaga la red. Al elegir la opción, la red se enciende, igual que en la pantalla.
  - Corriente, Datos RAW, Temp & Hum, UART Monitor y SDI-12 imprimen los mismos datos que en la 0.1.8. La línea `# ...` del comienzo es ahora el encabezado `=== n) Nombre ===` de la pantalla.
  - Cada comando recibido sale con eco (`> 10`). Una opción que no existe dice "Opcion no valida" y repite la pantalla.
  - Sirve con cualquier fin de línea (NL, CR, ambos o ninguno). Sin fin de línea, el comando se toma a los 300 ms. Con un terminal que envía cada tecla (por ejemplo PuTTY), espera el Enter, y la tecla de borrar funciona.
- Las líneas con 2 o más `,` o `;` siguen siendo datos de la sonda DFM, en cualquier pantalla. Una línea de más de 40 caracteres sin separadores se ignora.
- SDI-12 por serie: ya no imprime "SDI-12 cerrado" al salir; sale el menú principal. El `> ` que salía después de cada menú se quitó; ahora `> ` marca el eco.
- Interno: `configValue()` da el valor de cada ítem de Config a la pantalla, al encoder y a la serie. `goMainMenu()` hace lo del botón del encoder, y `menu` lo usa también.

## 0.1.8 - ESP32-C3 SuperMini (normal o "Pro") con pantalla, botones y web
Carpeta `CODE/C3 & C3 Pro/V0.1.8/tester_esp32_v0_1_8/`, con `tester_esp32_v0_1_8.ino` e `index_html.h` en la misma carpeta. Mismo pinout que la 0.1.7.
- **Red WiFi al encender**: ítem nuevo "WiFi inicio" en Config, que se guarda en la EEPROM.
  - OFF (por defecto): la red arranca apagada.
  - ON: la red se enciende al arrancar, aunque haya pantalla.
  - Sin pantalla, la red se enciende siempre.
  - Para cambiarlo: OK edita, girar a la derecha = ON, a la izquierda = OFF, OK guarda. BACK al editar vuelve a OFF.
  - También en la web: pestaña Equipo, "Red WiFi al encender" (OFF / ON).
  - Una EEPROM grabada por una versión anterior queda en OFF.
  - La pantalla "12: WiFi" muestra el valor ("Apagada. Al encender: OFF").
- **Salida por el USB serie** (115200 baudios), solo en estas opciones:
  - Corriente (también el gráfico y la tabla), cada 0,5 s: `I: x;Imean: x;Imed: x;IMax: x;Imin: x;V: x;mAh: x;Uso_h: x;Estado: x;Muestras: n`. Las corrientes van en mA.
  - Al terminar una grabación y al abrir la tabla, salen las muestras (`t_s;I_mA;mAh`).
  - Datos RAW, cada 1 s: los datos de las 4 páginas (INA228, ADS1115 A0 a A3 y batería, GPIO, BME280, SHT10 y SHT30).
  - Temp & Hum, cada 1 s: BME280, SHT10 y SHT30, con la diferencia de temperatura y el estado de cada SHT. Los estados son `OK`, `FUERA`, `NA` (sin sensor) y `SIN_REF` (sin BME280).
  - UART Monitor: lo que llega por GP20, tal cual.
  - Un dato que falta sale como `nan`. Al entrar a cada opción sale una línea `# ...` que la describe.
  - El resto de las opciones no imprime nada.
- **SDI-12 por el USB serie**: el mismo menú de la pantalla, con números. Cada número hace lo mismo que el botón en esa pantalla, así la pantalla y el monitor serie muestran lo mismo.
  - Inicio: `1` escanea y `0` vuelve al menú principal.
  - Lista: el número de un sensor lo abre y lo mide con aC!. El último número es "Cambiar ID". `0` vuelve.
  - Sensor: `1` mide con aC!, `2` mide con aM! y `0` vuelve a la lista.
  - Cambiar ID: primero el número del sensor a renombrar, después el ID nuevo (un carácter libre; `-` vuelve).
  - Funciona con cualquier fin de línea del monitor serie (NL, CR, ambos o ninguno).
  - Fuera del menú SDI-12, lo que llega por la serie sigue siendo de la sonda DFM (Soil-QC).
- **Pinout** en 3 páginas. La primera es el dibujo del conector de la placa (2×8: GND, SDA, SCL, 10, TX, RX1, RX2, RX3 / VCC, INA+, INA-, SDI_RX, SDI_TX, ADC3, ADC2, ADC1).
- Al arrancar, la pantalla se busca 3 veces, porque algunas tardan en responder al encenderse.
- Arreglos que venían de antes:
  - RAW > INA228: la potencia salía 1000 veces más chica. mA × V ya da mW, y el código lo dividía por 1000.
  - Sin BME280, Temp & Hum decía "no detect." para el SHT10 y el SHT30 aunque estuvieran conectados, porque solo los mostraba si había referencia. Ahora los muestra sin la diferencia, y el estado dice "Sin ref. BME280".
  - Sin BME280, RAW > Sensores mostraba "P:nanhPa".
  - Esas pantallas ya no leen los sensores ausentes, igual que la web.

## 0.1.7 - ESP32-C3 SuperMini (normal o "Pro") con pantalla, botones y web
Carpeta `CODE/C3 & C3 Pro/V0.1.7/tester_esp32_v0_1_7/`, con `tester_esp32_v0_1_7.ino` e `index_html.h` en la misma carpeta.
- Pinout de la placa del tester, el mismo de la 0.1.5:
  - Encoder en GP0/GP1, BACK en GP2, CONFIRM en GP3 y el botón del encoder en GP5.
  - SDI-12 RX / Pulse1 en GP6; SDI-12 TX / Pulse2 / SHT10 data en GP7.
  - **SDA en GP8 y SCL en GP9.**
  - SHT10 clk en GP10 y UART en GP20.
- Pantalla, encoder y botones como en la 0.1.5, más la web de la 0.2.2 / 0.1.6.
- La red WiFi arranca **apagada**:
  - Se enciende sola si no se detecta la pantalla (0x3C o 0x3D).
  - Si no, se enciende desde el menú nuevo **"12: WiFi"**, que muestra la red (`LemPDA-XXXX`), la clave y la IP (`192.168.4.1`). OK la enciende o la apaga.
  - Mientras está encendida, el menú principal muestra "WiFi" en el pie.
- La clave es `AP_PASS`, al inicio del código. Si tiene de 1 a 7 caracteres, el sketch no compila y explica por qué; `""` crea una red abierta.
- **LED RGB del C3 "Pro" en GP8** (que en esta placa es SDA): el LED recibe el tráfico I2C como colores. `RGB_LED_MODO` elige qué hacer:
  - 0: no tocarlo.
  - 1: mantenerlo apagado.
  - 2: LED de estado.

  En los modos 1 y 2, después de usar el I2C se lo suelta un instante para mandarle al LED su color.
- La pantalla solo envía las franjas que cambiaron.
- La corriente, los tests, el UART y el Soil corren en segundo plano, y se corre una prueba a la vez.
- GP6/GP7 los comparten SDI-12, Sense-QC y el SHT10, y nunca se usan a la vez:
  - El bus SDI-12 toma los pines recién al usarlo y los suelta al terminar.
  - Sense-QC y Weather-QC esperan mientras el bus los tiene.
  - El SHT10 de la web se lee con un botón; en las pantallas, cada 3 s como mucho.
- Sin INA228 el equipo ya no se queda detenido: avisa en la pantalla y en la web, y el resto (SDI-12, sensores, web) funciona.
- Apagar la red WiFi cancela una tarea SDI-12 de la web a medias, para que no queden bloqueados el bus ni los tests.
- Arreglos de pantalla que venían de antes:
  - El mínimo del gráfico caía fuera del marco, sobre el pie.
  - En RAW > INA228, la última fila se encimaba con el pie.
  - En RAW > ADS1115, la batería se encimaba con el pie; ahora va en la fila de A3.
  - "Visor / Editor SDI-12" se cortaba a la derecha.
  - El pie de Config al editar tocaba la barra.
  - La pantalla Pinout atribuía el dato del SHT10 a GP6; el código siempre usó GP7.

## 0.1.6 - ESP32-C3 sin pantalla ni botones (solo web)
Carpeta `CODE/C3 & C3 Pro/V0.1.6/tester_esp32_v0_1_6/`, con `tester_esp32_v0_1_6.ino` e `index_html.h` en la misma carpeta.
- La misma GUI web y la misma red que la 0.2.2 (`LemPDA-XXXX`, clave `12345678`, `http://192.168.4.1`), sin OLED, encoder ni botones.
- **I2C movido a SDA = GP0 y SCL = GP1** (antes GP8/GP9). GP0 y GP1 eran el encoder y no son pines de strapping. GP8 queda para el LED RGB.
- LED RGB de estado en GP8 (`USE_RGB_LED`):
  - rojo fijo: el INA228 no responde;
  - rojo fuerte: sobrecorriente;
  - rojo parpadeando: grabando corriente;
  - azul: un test, la descarga o el bus SDI-12 en curso;
  - verde tenue: listo.
- Libres: GP2, GP3, GP4, GP5, GP9 y GP21.
- La lógica de medición y de los tests es la de la 0.1.5, con sus arreglos.
- En el C3, GP7 es a la vez SDI-12 TX, Pulse2 y el dato del SHT10, y GP6 es SDI-12 RX y Pulse1:
  - La web no usa el bus SDI-12 mientras corre Sense-QC o Weather-QC, y esos tests no arrancan mientras el bus está en uso.
  - El SHT10 se lee solo con el botón "Leer SHT10", nunca en segundo plano.
  - Sense-QC vuelve a poner GP6 y GP7 como entradas antes de empezar.
- El INA228 se lee cada 50 ms, porque con el promedio de 128 su dato cambia cada ~0,4 s.
- La batería se mide por el ADS1115 (A3). Si falta el ADS1115, la web muestra "Sin dato de batería".
- La potencia WiFi está en 8,5 dBm, porque muchos C3 SuperMini fallan a potencia máxima.
- Sin INA228, la web sigue funcionando: muestra el error y el gestor SDI-12 sigue disponible.
- Arreglado: en la primera subida de la 0.1.6, el JSON de `/api/data` salía inválido por un comentario mal ubicado, y la página no recibía datos.

## 0.2.2 - ESP32-S3 LOLIN Mini (portal web)
Carpeta `CODE/S3/V0.2.2/esp-s3-v0.2.2/`, con `esp-s3-v0.2.2.ino` e `index_html.h` en la misma carpeta.
- Red WiFi propia `LemPDA-XXXX` (últimos 4 dígitos hex de la MAC), clave `12345678` (`AP_PASS`). WPA2 no acepta claves de menos de 8 caracteres.
- Portal cautivo: al conectarse, el teléfono abre `http://192.168.4.1`. Cualquier otra URL redirige a la página.
- GUI web con 5 pestañas, para usar el equipo sin pantalla, encoder ni botones:
  - **Corriente:** actual, mediana, máxima y mínima; voltaje, carga, promedio y uso estimado; estado de la grabación; gráfico; descarga en CSV (`;` y coma decimal); reinicio de la medición.
  - **Sensores:** batería, BME280/SHT30/SHT10 con la diferencia contra el BME280, ADS1115, GPIO, Soil (DFM) y monitor UART.
  - **SDI-12:** escaneo, identificación aI!, mediciones aC! y aM!, y cambio de ID.
  - **Tests:** Sense-QC, Weather-QC y descarga de batería.
  - **Equipo:** configuración (se guarda en EEPROM), valores por defecto e información del sistema.
- El monitor de corriente, los tests, el UART y el Soil corren en segundo plano, aunque la pantalla muestre otro menú. Se corre una prueba a la vez, desde la pantalla o desde la web.
- Durante la descarga de batería el monitor de corriente queda en pausa, porque la descarga usa el acumulador del INA228.
- El bus SDI-12 se turna entre la pantalla y la web.
- Sin INA228, el equipo queda en modo web: la página muestra el error y el gestor SDI-12 sigue funcionando.
- Los sensores ausentes al arrancar no se leen. Un ADS1115 ausente dejaba colgada su lectura.
- ADS1115, BME280, SHT30 y SHT10 se leen para la web solo mientras la pestaña Sensores está abierta.

## 0.2.1 - ESP32-S3 LOLIN Mini
Archivo `CODE/S3/V0.2.1/esp-s3-v0.2.1.ino`.
- Página 1 de corriente en orden actual, mediana, máxima, mínima.
- La vista del sensor SDI-12 muestra el fabricante, el modelo, la versión, la serie y la versión SDI-12 (aI!) junto a los valores.
- Arreglos:
  - Sense-QC ya no arrastra los pulsos de la placa anterior (daba un PASS falso en P1/P2).
  - Cambiar "Samples" ya no deja leer fuera de los arreglos.
  - El SHT10 ausente ya no se lee como -40,1 °C, y el Weather-QC pasa al SHT30.
  - La tabla muestra 4 filas.
  - TX SDI-12 queda en reposo al salir del módulo.

## 0.1.5 - ESP32-C3
Archivo `CODE/C3 & C3 Pro/V0.1.5/tester_esp32_v0_1_5.ino`.
- Los mismos cambios y arreglos que la 0.2.1. En el C3, TX SDI-12 no se toca, porque sus pines son compartidos con Pulse y SHT10.

## 0.2.0 - ESP32-C6 Super Mini y ESP32-S3 LOLIN Mini
- Port al C6 con pines seguros (`CODE/C6/V0.2.0/tester_esp32c6_v0_2_0.ino`). LED RGB para debug visual y menú Zigbee (work in progress).
- Port al S3 (`CODE/S3/V0.2.0/esp-s3-v0.2.0.ino`). Batería por ADC interno en GP1 (ADC1, sigue funcionando con WiFi) y SDI-12 en GP13/GP10.

## 0.1.4 - ESP32-C3
Archivo `CODE/C3 & C3 Pro/V0.1.4/tester_esp32_v0_1_4.ino`.
- SDI-12 mide con aC! por defecto. El click del encoder vuelve a pedir la medición con aM!.

## 0.1.3 - ESP32-C3
Archivo `CODE/C3 & C3 Pro/V0.1.3/tester_esp32_v0_1_3.ino`.
- La vista SDI-12 tiene scroll y muestra todos los valores (aD0!..aD9!) con el formato "- valor".

## 0.1.2 - ESP32-C3
Archivo `CODE/C3 & C3 Pro/V0.1.2/tester_esp32_v0_1_2.ino`.
- Front-end SDI-12 de hardware con 2 pines por bit-bang: TX GPIO7 → SN74LVC1G3157 → SN74LVC1G240 y RX GPIO6 ← SN74AHC1G14.

## 0.1.1 y 0.1.0.2 - ESP32-C3 (archivos perdidos, no están en el repositorio)
- 0.1.0.2: visor y editor SDI-12.
- 0.1.1: cambio de ID con varios sensores, ícono de batería de 0 a 100 %, corriente en 2 páginas, dirección del encoder en RAW y pantallas sin textos superpuestos.
- Estos cambios están incluidos desde la 0.1.2.

## 0.1.0.1 - ESP32-C3
Archivo `CODE/C3 & C3 Pro/V0.1.0.1/tester_esp32_v0_1_0_1.ino`.
- Firmware original: Corriente, Sense-QC, Weather-QC, Soil-QC, RAW, Temp & Hum, UART, Descarga, Config y Pinout.

## Extras
- `CODE/Arduino Nano/nano_medidor_corriente/`: medidor de corriente con Arduino Nano + INA228 + OLED.
  - El botón en D5 cambia de vista; mantenerlo apretado reinicia la medición.
  - Por Serial manda `I:x,Imed:y,Imax:z,Imin:w`.
- `CODE/S2/esp32s2_sdi12_web/`: gestor SDI-12 por WiFi para ESP32-S2 (TX GPIO10, RX GPIO11). Usa la misma red y el mismo portal que la 0.2.2.
- `CODE/C3 & C3 Pro/TEST/test_i2c_oled_c3/`: prueba de I2C y OLED para el ESP32-C3.

## Reorganización de `CODE/` (junto con la 0.1.8)
- Las carpetas se ordenan por MCU. Los archivos no cambiaron, solo de lugar:
  - `CODE/Vx.y.z` de las 0.1.x → `CODE/C3 & C3 Pro/Vx.y.z`.
  - `CODE/TEST/test_i2c_oled_c3` → `CODE/C3 & C3 Pro/TEST/test_i2c_oled_c3`.
  - `CODE/V0.2.0`: el C6 → `CODE/C6/V0.2.0`; el S3 → `CODE/S3/V0.2.0`.
  - `CODE/V0.2.1` y `CODE/V0.2.2` → `CODE/S3/`.
  - `CODE/EXTRAS/esp32s2_sdi12_web` → `CODE/S2/esp32s2_sdi12_web`.
  - `CODE/EXTRAS/nano_medidor_corriente` → `CODE/Arduino Nano/nano_medidor_corriente`.

## Documentos
- `DOCS/Guia_OTA_QC_LemBot_C3.md`: cómo actualizar los tester C3 por WiFi (OTA), desde la 0.1.11.
- `DOCS/QC_LemBot_Manual_v0.1.11.docx`: manual de usuario del firmware 0.1.11 (C3 y C3 Pro). Describe todas las funciones: pantalla y botones, página web, menú por el USB serie, actualización por WiFi, LED de estado, parámetros, pinout y solución de problemas.
- `DOCS/QC_LemBot_Manual_v0.1.4.docx`: manual de usuario del firmware 0.1.4. Queda como historial.
- `DOCS/QC_LemBot_Pinout_v0.2.0_ESP32-S3.docx`: pinout del S3.
