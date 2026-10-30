# Integración U3 — diseño y plan, 2026-10-30

Objetivo: cerrar brechas de software de los 12 criterios sin inventar resultados físicos ni certificación ISO.
Diseño: conservar Android V3, Wi-Fi TCP 5050 y AES-GCM; adaptar firmware ESP32 al mismo handshake, PBKDF2, sesión y contadores. Separar UART sensores/hub y actuadores/hub para evitar dos TX unidos. Credenciales provisionadas localmente, límites y fail-safe. Android distingue nodo real/simulado y protege secretos con Android Keystore. Sin dependencias Android nuevas.

## Plan ejecutable
- [x] Firmware: vectores interoperables y harness del encabezado real, V3, validación estricta, permisos y replay; UART separados y actuación segura; tres nodos y hub RTC0/RTC1 compilados. Ejecución en hardware pendiente.
- [x] Android: pruebas de metadatos, origen real/simulado; cifrado de PIN con Keystore y migración; conservar compatibilidad Android V3. Compilación realizada; prueba Keystore en dispositivo pendiente.
- [x] Verificar JVM, APK, lint y protocolo; revisar integración y corregir hallazgos. 24 pruebas JVM, APK 0.4.0, lint 0 errores/24 advertencias, harness nativo y vectores PASS; ver informe.
- [x] Documentar privacidad, trazabilidad ISO y los 12 ensayos de aceptación con estados reales. Montaje y órdenes de compilación detallados en guía de firmware.

Decisión: Wi-Fi satisface la alternativa Bluetooth o Wi-Fi de la guía. No se cambia el protocolo Android para aceptar firmware antiguo inseguro. Evidencia histórica se conserva. No hay Git en esta copia, no se crean commits ni se publica.
