# Verificación U3 — 30 de octubre de 2026

Alcance: código y simulación, según confirmación del usuario. **No se ejecutó hardware, no se asignan 100 puntos ni se declara certificación ISO.**

## Android

- Versión **0.4.0**, código 7. APK: `../app/build/outputs/apk/debug/app-debug-0.4.0.apk`.
- SHA-256: `9d4d3dc8d6d9980137e018b2cfab4b36027bc9b62c01420d3897bf088b5e16ae`.
- Gradle `:app:testDebugUnitTest :app:assembleDebug :app:lintDebug --offline --console=plain`: BUILD SUCCESSFUL.
- Resultados XML actuales: **24 pruebas, 0 fallos, 0 errores** (Seguridad 7, Simulador 7, WifiIntegracion 7, OrigenNodo 1, ReporteBinario 1, ExampleUnit 1).
- Lint: **0 errores, 24 advertencias**. No se declara lint sin advertencias.
- Regresiones nuevas: origen conocido/desconocido y transporte cifrado de metadatos ESP32/binario, telemetría numérica, fallo de sensores y ACK de interrupción; historial de flotador sin porcentaje ficticio y sin reclasificar datos históricos.
- La prueba Wi-Fi usa sockets locales entre implementaciones Kotlin. No ejecuta firmware ESP32, UI, SQLite ni Android Keystore.
- Keystore y migración de PIN: código compilado e inspeccionado; **validación en dispositivo/emulador pendiente**. No se ejecutó borrado del historial ni migración de datos del usuario.

Reproducción en este PC desde `Smartpet/` (variables solo de esa consola):

```powershell
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$env:ANDROID_HOME = 'C:\Users\Tokyotech\AppData\Local\Android\Sdk'
New-Item -ItemType Directory -Force build/tmp-java | Out-Null
$env:JAVA_TOOL_OPTIONS = '-Djdk.net.unixdomain.tmpdir="' + (Resolve-Path build/tmp-java).Path + '"'
.\gradlew.bat :app:testDebugUnitTest :app:assembleDebug :app:lintDebug --offline --console=plain
```

## Protocolo nativo C++

Ejecutado desde la raíz:

```powershell
python 'SmartPet esp32/verificacion_u3/native/verify_native.py'
```

Resultado: **PASS native** y **PASS cross-provider AES-GCM**. Se compila y ejecuta el header de producción `SmartPetProtocol.h`, con adaptadores mínimos de Arduino y de criptografía Windows CNG para el entorno anfitrión. Se comprueban vector PBKDF2 120.000 iteraciones, AES-GCM en ambas direcciones Python/C++, alteración, cifrado inválido, límites de contadores, transferencia UART, reflexión, replay, expiración/rotación del desafío y límite de trama.

Límite: el harness usa CNG, no mbedTLS del ESP32. No ejecuta el sketch completo ni el circuito. El script requiere MSVC Build Tools y Python `cryptography` instalados; la ruta local del compilador figura en `native/run.cmd`.

## Firmware y montaje

Ver la [guía del firmware activo](../../SmartPet%20esp32/firmware/README_U3.md) para montaje, credenciales y compilación. Los sketches de Wokwi antiguos y el servidor Python anterior no son el sistema integrado U3.

Compilación para `esp32:esp32:esp32`, core Espressif 3.3.2: **los tres nodos pasan, código de salida 0**, incluyendo las dos variantes del hub. [Resultados del firmware](../../SmartPet%20esp32/verificacion_u3/RESULTADOS.md).

| Variante | Flash (bytes) | RAM (bytes) |
|---|---:|---:|
| Sensores | 318055 | 21424 |
| Actuadores | 331875 | 21352 |
| Hub, RTC desactivado | 925123 | 45224 |
| Hub, RTC activado | 960887 | 46720 |

La configuración privada quedó restaurada con RTC desactivado. Se retiró la unidad temporal Q: usada para acortar rutas. No se flasheó ningún dispositivo. El compilador detectó y permitió corregir la API PBKDF2 de mbedTLS y una colisión de nombres; los resultados anteriores a esas correcciones no se presentan como aprobados.

La función RTC autónoma se conserva como opción de configuración `SMARTPET_ENABLE_RTC`, desactivada de fábrica hasta preparar reloj y dosificación. No debe interpretarse la configuración inicial como alimentación automática ya activa. Su activación requiere revisar calibración, registro diario persistente y pruebas de reinicio/parada con el montaje real.

## Antes de presentar la rúbrica

Ejecutar y documentar los ensayos de [aceptación U3](ACEPTACION_U3.md), incluyendo montaje, calibración, actuación física y estabilidad. Instalar la misma APK U3 en los teléfonos que se usen para simular; para el montaje físico, provisionar todos los ESP32 y conectar Android al punto de acceso del hub.

No confundir un ACK `COMPLETED` con una comprobación de masa o caudal: confirma que finalizó la maniobra programada. La calibración de la dosis y el comportamiento mecánico siguen pendientes.
