# Protocolo de sesión y derivación del PIN

**Actualización U3 (30-10-2026):** el firmware activo de `SmartPet esp32/firmware/` se adapta a este protocolo V3. El ESP32 anuncia `META;origen;ESP32` y el nodo Android `META;origen;SIMULACION`; se trata de metadatos del par autenticado, no de una prueba de calibración. Las limitaciones de hardware y verificación se registran en `VERIFICACION_U3.md`. Las referencias a ESP32 pendiente en el texto histórico describen el estado U2.

## Flujo entre dos Android actualizados

1. El nodo acepta TCP (Wi-Fi) o RFCOMM (Bluetooth). Dentro de `EnlaceBase.atender` genera 16 bytes con `SecureRandom` **para esa conexión**, incluso al reconectar. Envía en claro `SALT;V3;<sal en Base64>`. La sal no es secreta; el PIN nunca viaja como campo.
2. El panel acepta solo `SALT`, versión `V3`, tres campos y Base64 canónico que decodifique exactamente 16 bytes. Formatos antiguos, campos extra y sal inválida cierran la conexión, sin degradación a sal fija.
3. Ambos ejecutan `PBKDF2WithHmacSHA256(PIN, sal, 120000 iteraciones, 256 bits)`. `Cripto.deriveAESKey` exige seis dígitos y 16 bytes de sal. El nodo prueba su PIN de control y, si no descifra HELLO, su PIN de lectura con **la misma sal de sesión**. Igual PIN y sal producen igual clave; otra sal cambia la clave.
4. El panel envía, cifrado, `HELLO;<rol local>;<nonce panel>`. El nodo responde `CHALLENGE;<nonce panel>;<nonce nodo>`. Los nonces son UUID aleatorios sin guiones (32 caracteres hexadecimales). El panel comprueba su nonce y responde `AUTH;<nonce nodo>`. El nodo confirma `READY;<acceso efectivo>`.
5. El acceso combina el PIN usado y el rol declarado; el PIN de lectura no puede obtener permiso de operador. El identificador de sesión concatena los dos nonces. Solo tras completar el handshake se publica `Conectado`. El plazo del handshake es 10 s.
6. `ProtocoloSesion` construye `V2;<id sesión>;<C o S>;<contador>;<TIPO;CLAVE;VALOR>`. `V2` identifica el formato interno que se conserva; `V3` identifica la nueva negociación de sal. Cada dirección tiene su contador, empieza en 1 y debe crecer. Se rechazan otra sesión, la propia dirección, mensajes inválidos y contadores repetidos o menores. El contador recibido solo avanza tras parsear un mensaje válido.
7. La trama completa se cifra con AES-GCM: IV aleatorio de 12 bytes, texto cifrado y etiqueta de 128 bits, codificados como Base64. Primero se autentica/descifra, después se evalúan sesión, dirección y contador. El nodo vuelve a verificar el permiso al recibir comandos.

## Qué protege cada mecanismo

- PBKDF2 encarece cada derivación; la sal por conexión evita una clave fija y reutilizar tablas precalculadas entre sesiones.
- AES-GCM detecta alteraciones y cifra el contenido; el contador evita aceptar de nuevo un mensaje válido capturado.
- Los nonces vinculan el desafío a la conexión. Los roles limitan las órdenes; los botones usan `Sesion.puedeControlar && !pendiente` y el envío vuelve a comprobar permisos.
- Heartbeat cada 2 s, vigilancia cada 1 s y cierre tras más de 8 s sin mensaje autenticado. El fail-safe detiene actuadores simulados al detectar la pérdida. Debe medirse en equipos reales.

## Límite que debes explicar

**Una sal pública aleatoria no impide la fuerza bruta offline de un PIN de seis dígitos.** Quien capture sal y un mensaje AES-GCM puede derivar claves candidatas y usar el tag para verificar aciertos. El bloqueo de cinco intentos protege el login local, no ese ataque. No afirmar que esta corrección elimina ese riesgo. Para una garantía mayor se necesitaría un secreto aleatorio de alta entropía o un protocolo PAKE de biblioteca revisada, con un diseño específico de vinculación; no se añadió criptografía propia.

Referencia: [OWASP Password Storage Cheat Sheet — sal y ataques offline](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html).

## Compatibilidad y comprobación

Actualizar ambos teléfonos con la misma compilación. No se admite el handshake antiguo con sal fija. El transporte Wi-Fi y Bluetooth comparte `EnlaceBase`; esto no prueba Bluetooth físico. Las fuentes históricas, el simulador Python y el firmware ESP32 conservan otros contratos y necesitan adaptación futura.

Desde `Smartpet/`, ejecutar `./gradlew.bat :app:testDebugUnitTest :app:assembleDebug :app:lintDebug`. Los tests de sockets usan `127.0.0.1`: validan el intercambio entre procesos lógicos locales, no distancia ni estabilidad radioeléctrica.
