# Verificación firmware U3 — 2026-10-30

Alcance: código y simulación local; no conexión ni carga en ESP32, no sensores/actuadores físicos. No acredita el100% académico ni conformidad ISO.

## Herramientas

- Arduino CLI1.5.2-rc.1, commitfef6e48df (descarga oficial https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip).
- Core Espressif esp32:esp32@3.3.2 (índice oficial https://espressif.github.io/arduino-esp32/package_esp32_index.json), FQBN esp32:esp32:esp32.
- ArduinoJson6.21.5; ESP32Servo3.2.1; HX711 Arduino Library0.7.5; RTClib2.1.4; Adafruit BusIO1.17.4.
- Toolchain, bibliotecas y builds locales excluidos de Git. config.h privado generado sin valores publicados.

## Resultados observados

| Comprobación | Resultado | Evidencia textual |
|---|---|---|
| Hub V3 base (antes de RTC opcional) | PASS, exit0 | Sketch925027bytes; RAM45216bytes |
| Actuadores con UART cifrado/watchdog | PASS, exit0 | Sketch331875bytes; RAM21352bytes |
| Sensores con UART cifrado/validación HX711 | PASS, exit0 | Sketch318055bytes; RAM21424bytes |
| Hub final RTC habilitado | PASS, exit0 | Sketch960887bytes; RAM46720bytes |
| Hub final RTC deshabilitado | PASS, exit0 | Sketch925123bytes; RAM45224bytes |
| Vector Python público PBKDF2/AES-GCM y rechazo alteración | PASS, exit0 | PASS public PBKDF2/AES-GCM reference vectors (not a hardware result) |

Harness nativo real del encabezado: ver native/README.md y resultados del informe principal. No confundir adaptadores de prueba con mbedtls/ESP32 ejecutándose físicamente.

Comandos: README_U3.md de firmware; cada build usó `compile --fqbn esp32:esp32:esp32 --jobs 2` y build-path local. Se reutilizó build-hub entre sensores y hub para ahorrar recompilación del núcleo. Rama RTC se verifica activando temporalmente el macro en config.h privado, restaurándolo a0 en finally; el resultado público no contiene config.h ni secretos.

## Incidencias corregidas durante verificación

- Compilador oficial bloqueado por el aislamiento Windows con error de DLL; ejecución autorizada fuera del aislamiento solucionó el arranque.
- Rutas internas GCC demasiado largas para acceso a c++config.h; mapeo temporal Q: del mismo proyecto solucionó el límite sin mover archivos. Se elimina el mapeo al terminar.
- API PBKDF2 antigua no disponible en core3.3.2: reemplazada por mbedtls_pkcs5_pbkdf2_hmac_ext. Nombre global access colisionaba con unistd: cambiado a nodeAccess.
- Revisión de seguridad corrigió reloj millis tras KDF, estados periódicos del actuador, correlación de ACK por solicitud, watchdog por sensor inválido, preservación de identificadores en parada y fallo de persistencia STOP del RTC.

No se ejecutó test_wire.py --host ni se enviaron órdenes a hardware.
