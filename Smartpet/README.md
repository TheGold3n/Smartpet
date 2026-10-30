# SmartPet Station — Aplicación Móvil Android para IoT (Unidad 2)

> **Continuación U3:** revisar [aceptación](docs/ACEPTACION_U3.md), [verificación actual](docs/VERIFICACION_U3.md) y [seguridad/privacidad](docs/SEGURIDAD_PRIVACIDAD_U3.md). La descripción U2 y sus resultados históricos se conservan debajo; no equivalen a resultados físicos del ESP32 U3.

**Asignatura:** Aplicaciones Móviles para IoT (TI3042) — INACAP  
**Proyecto:** SmartPet Station (Dispensador e Hidratador Automatizado de Mascotas)  
**Stack:** Android Studio | Kotlin DSL | Jetpack Compose (Material 3) | Bluetooth Clásico (RFCOMM/SPP) | Wi-Fi TCP | SQLite | Notificaciones Locales  
**Referencia de seguridad:** ISO/IEC 27400:2022 (orientación temática, sin certificación ni declaración de conformidad)  

---

## 1. Descripción de la Problemática y Solución Multi-Nodo

El proyecto **SmartPet Station** aborda la necesidad de monitorear e interactuar a distancia con un dispensador e hidratador automatizado para mascotas. En la Unidad 2, la aplicación simula el nodo IoT mediante un dispositivo Android (**Nodo IoT / Teléfono A**) y permite su supervisión y control seguro desde un segundo equipo (**Panel de Control / Teléfono B**). En la Unidad 4, el Panel de Control se conectará directamente a la arquitectura física/simulada en Wokwi (compuesta por 3 microcontroladores ESP32).

---

## 2. Arquitectura del Software Android

El proyecto sigue una arquitectura en capas limpia, modular y orientada a eventos con `StateFlow` y `SharedFlow` sobre Corrutinas de Kotlin.

```
cl.inacap.smartpet
├── MainActivity.kt           <-- Control de Permisos en Tiempo de Ejecución y Navegación
├── Sesion.kt                 <-- Gestor de Estado Global (StateFlows, Fail-Safe OT, Alertas)
├── Notificaciones.kt         <-- Creación de Canal e Impresión de Notificaciones Locales (Android 13+)
│
├── seguridad
│   └── Cripto.kt             <-- PBKDF2-HMAC-SHA256, Cifrado Simétrico AES-256-GCM, Comparación Constant-Time
│
├── enlace
│   ├── Enlace.kt             <-- Interfaz Enlace y Data Class Mensaje (TIPO;CLAVE;VALOR)
│   ├── EnlaceBase.kt         <-- Corrutinas en Dispatchers.IO, Lectura/Escritura Cifrada
│   ├── BluetoothEnlace.kt    <-- Socket RFCOMM (UUID SPP 00001101-0000-1000-8000-00805F9B34FB)
│   └── WifiEnlace.kt         <-- Socket TCP (Puerto 5050) y Obtención de IP Local IPv4
│
├── datos
│   └── BaseDatos.kt          <-- SQLiteOpenHelper (Tablas: usuarios, lecturas), Control de Roles y Parametrización
│
└── ui
    ├── PantallaLogin.kt      <-- UI de Autenticación, Bloqueo tras 5 fallos (30s) y Hash PBKDF2
    ├── PantallaConexion.kt   <-- Selección de Rol, Medio (BT/Wi-Fi) y Derivación de Clave por PIN de 6 dígitos
    ├── PantallaNodo.kt       <-- Simulador de Tolva (Slider g/%), Actuadores y Envío Periódico (2s)
    ├── PantallaPanel.kt      <-- Telemetría en Vivo, Control de Actuadores (Operador) y Alertas de Nivel
    └── PantallaHistorial.kt  <-- LazyColumn con Historial de Lecturas (últimas 50)
```

---

## 3. Justificación de Tecnologías y Conectividad

| Elemento | Elección | Justificación Técnica |
| :--- | :--- | :--- |
| **Lenguaje e IDE** | Kotlin en Android Studio | Estándar oficial "Kotlin-first", manejo nativo de asincronía con Corrutinas y Flujos. |
| **Interfaz de Usuario** | Jetpack Compose + Material 3 | Declarativo, reactivo, libre de archivos XML superfluos y de alto rendimiento. |
| **Conexión Inalámbrica** | Bluetooth Clásico / Wi-Fi TCP | **Bluetooth Clásico (RFCOMM/SPP):** Ideal para corto alcance (~10m), independiente de redes externas.<br>**Wi-Fi TCP Local:** Para mayor distancia en red local (Hotspot/Router, puerto 5050). |
| **Base de Datos** | SQLite local (`SQLiteOpenHelper`) | Autónomo, funciona sin internet en plantas u hogares sin red externa, sin dependencias de terceros. |
| **Seguridad Criptográfica** | PBKDF2 + AES-256-GCM (`javax.crypto`) | Integrado en Android nativo. Cifrado autenticado de extremo a extremo que garantiza confidencialidad e integridad. |

---

## 4. Medidas de Seguridad Aplicadas (ISO/IEC 27400 y Lineamientos OT)

1. **Protección de Credenciales (Hash con sal):**
   - Las contraseñas de usuario nunca se almacenan en texto claro. Se procesan con **PBKDF2WithHmacSHA256** (120.000 iteraciones, sal aleatoria de 16 bytes y clave de 256 bits).
   - Validación de hashes mediante `MessageDigest.isEqual` para prevenir ataques de sincronización por tiempo (*timing attacks*).
2. **Cifrado de Enlace Simétrico (Cifrado en Tránsito):**
   - Después de una cabecera pública `SALT;V3;<Base64>`, los mensajes de autenticación y de aplicación se cifran con **AES-256-GCM**. La clave se deriva del PIN de seis dígitos y de una sal aleatoria de 16 bytes por conexión mediante PBKDF2-HMAC-SHA256 (120.000 iteraciones, 256 bits).
   - La sal pública evita precálculos reutilizables entre conexiones; **no impide probar PIN sin conexión** con tráfico capturado. El bloqueo del login tampoco protege ese ataque. Ambos teléfonos deben actualizarse; no existe compatibilidad automática con el handshake anterior.
   - Incluye Vector de Inicialización (IV) de 12 bytes aleatorio por mensaje y etiqueta de autenticación GCM (128 bits).
3. **Control de Acceso basado en Roles (RBAC - Mínimo Privilegio):**
   - El primer usuario registrado obtiene el rol `operador` (puede enviar comandos al dispensador y bomba).
   - Los usuarios posteriores obtienen el rol `observador` (acceso exclusivo a telemetría en tiempo real e historial).
4. **Protección contra Inyección SQL:**
   - Consultas parametrizadas en SQLite (`rawQuery` con argumentos `?` y `ContentValues`).
5. **Estado Seguro y Resiliencia ante Fallas (Fail-Safe OT):**
   - Cuando se detecta la desconexión, `Sesion` detiene los actuadores **simulados**. El heartbeat se envía cada 2 s y la vigilancia revisa cada 1 s si han pasado más de 8 s sin recepción autenticada. No se afirma una respuesta instantánea ni una notificación de desconexión: el tiempo real y el comportamiento visible deben medirse.
6. **Protección contra Fuerza Bruta:**
   - Bloqueo de 30 segundos tras registrar 5 intentos fallidos consecutivos en el inicio de sesión.
7. **Endurecimiento de Aplicación (`AndroidManifest.xml`):**
   - `android:allowBackup="false"` para evitar la extracción de la base de datos local en respaldos.
   - `android:usesCleartextTraffic="false"` declara una política de tráfico claro para componentes que la respetan. No cifra por sí sola sockets TCP/RFCOMM; esa protección la implementa `EnlaceBase` con AES-GCM.

---

## 5. Matriz de Pruebas de Funcionamiento (P1 – P14)

Los resultados anteriores carecían de mediciones o evidencias enlazadas. Esta matriz registra pruebas manuales pendientes; las pruebas JVM se informan por separado. No reemplazar el estado por APROBADO sin fecha, resultado observado y captura/video o registro medido. Ver [plan de evidencia física](docs/EVIDENCIA_FISICA_U2.md).

| ID | Caso de Prueba | Pasos de Ejecución | Resultado Esperado | Estado |
| :---: | :--- | :--- | :--- | :---: |
| **P1** | Conexión BT/Wi-Fi | Nodo en modo espera; Panel ingresa PIN de 6 dígitos y se conecta. | Ambos dispositivos muestran estado "Conectado". | **WI-FI VERIFICADO; BT PENDIENTE** |
| **P2** | Telemetría Periódica | Mover el Slider de nivel de alimento en el Nodo. | El Panel actualiza el peso en gramos en 2 segundos o menos. | **PENDIENTE DE EVIDENCIA** |
| **P3** | Alerta de Nivel Bajo | Ajustar Slider del Nodo por debajo de 20.0 g. | El Panel recibe y muestra una notificación local de alerta crítica. | **PENDIENTE DE EVIDENCIA** |
| **P4** | Envío de Comandos | Desde el Panel (Rol Operador), presionar "Dispensar ración" o "Bomba ON". | El Nodo cambia de estado visual y responde con una trama `ACK`. | **VERIFICADO EN DOS TELÉFONOS (SIMULADOR)** |
| **P5** | PIN de Vinculación Distinto | Nodo inicia con PIN `123456`, Panel intenta con `654321`. | Los mensajes no se pueden descifrar y son descartados automáticamente. | **PENDIENTE DE EVIDENCIA** |
| **P6** | Pérdida de Enlace (Fail-Safe) | Interrumpir el enlace con la bomba activada; en este ensayo se desactivó Wi-Fi del Panel. | Al detectar la pérdida, el Nodo apaga actuadores simulados; registrar demora y estado visible. | **VERIFICADO WI-FI (1 CORTE)** |
| **P7** | Rechazo de Permisos | Denegar permisos de Bluetooth/Notificaciones al iniciar la app. | La aplicación maneja el estado sin cerrarse inesperadamente. | **PENDIENTE DE EVIDENCIA** |
| **P8** | Registro y Asignación de Roles | Registrar el primer usuario ("admin") y luego un segundo usuario ("user2"). | "admin" es asignado como `operador` y "user2" como `observador`. | **PENDIENTE DE EVIDENCIA** |
| **P9** | Bloqueo por Fuerza Bruta | Ingresar contraseña errónea 5 veces consecutivas en Login. | La app bloquea los intentos de inicio de sesión durante 30 segundos. | **PENDIENTE DE EVIDENCIA** |
| **P10** | Validación de Contraseña | Intentar registrar un usuario con clave de 5 caracteres. | Se rechaza por no cumplir el requisito mínimo de 8 caracteres. | **PENDIENTE DE EVIDENCIA** |
| **P11** | Restricción de Observador | Iniciar sesión como usuario `observador` y entrar al Panel. | Visualiza la telemetría pero los botones de comando se muestran deshabilitados. | **PENDIENTE DE EVIDENCIA** |
| **P12** | Almacenamiento en SQLite | Dejar el sistema transmitiendo durante 1 minuto. | La tabla `lecturas` registra correctamente las lecturas periódicas. | **PENDIENTE DE EVIDENCIA** |
| **P13** | Persistencia de Datos | Cerrar completamente la aplicación y volver a abrirla. | El historial mantiene intactas las lecturas previas. | **PENDIENTE DE EVIDENCIA** |
| **P14** | Verificación de Hashes DB | Inspeccionar la base de datos mediante *Database Inspector*. | La tabla `usuarios` contiene únicamente el BLOB de sal y hash PBKDF2. | **PENDIENTE DE EVIDENCIA** |

---

## 6. Integración Futura con Unidad 4 (Hardware ESP32)

La integración con el **ESP32 #3 (Hub Maestro)** es futura. El Android activo negocia `SALT;V3`, autentica `HELLO/CHALLENGE/AUTH/READY` y encapsula mensajes en tramas `V2` cifradas. El firmware y servidor Python históricos no implementan este contrato y no son directamente compatibles. Se requiere adaptar y probar ambos extremos antes de afirmar integración. 

El ESP32 #3 procesa las instrucciones recibidas desde la app Android por Bluetooth SPP / Wi-Fi TCP y las redistribuye a los nodos subordinados (**ESP32 #1 Sensores** y **ESP32 #2 Actuadores**) mediante el bus UART interno en formato JSON (`{"cmd":"DISPENSE","portion_g":60}`).

---

## 7. Guion de Demostración (5 a 7 Minutos)

1. **Autenticación (1.5 min):** Mostrar inicio de sesión como `operador`, probar intento fallido para evidenciar el hash PBKDF2 y el bloqueo de 30s.
2. **Establecimiento de Conexión (1 min):** Configurar Teléfono A como Nodo y Teléfono B como Panel con PIN de 6 dígitos. Explicar el cifrado AES-256-GCM.
3. **Monitoreo y Alerta (1.5 min):** Variar el Slider en el Nodo y observar la actualización instantánea en el Panel. Bajar del umbral crítico (20g) para disparar la notificación local.
4. **Control por Rol (1 min):** Enviar comandos de dispensado y bomba desde el operador. Cerrar e ingresar como `observador` para verificar que los controles se deshabilitan.
5. **Fail-Safe OT (1 min):** Forzar la desconexión inalámbrica y medir cuánto tarda el Nodo en mostrar los actuadores simulados apagados.


## 8. Trazabilidad temática con ISO/IEC 27400:2022

La norma aporta directrices de seguridad y privacidad IoT. Esta tabla es una correspondencia temática del prototipo, no una auditoría de todos sus controles ni una identificación de numerales no verificados. La tarjeta de pantalla resume medidas, pero no constituye evidencia de cumplimiento. Referencia: [ficha oficial ISO/IEC 27400:2022](https://www.iso.org/standard/44373.html).

| Objetivo de control relacionado | Medida y ubicación activa | Evidencia disponible / límite |
| --- | --- | --- |
| Autenticación y protección de credenciales | `seguridad/Cripto.kt`: PBKDF2-HMAC-SHA256, sal aleatoria por contraseña y comparación con `MessageDigest.isEqual`; `datos/BaseDatos.kt`: almacena sal y hash | `SeguridadTest.passwordHashesAreSaltedAndRejectWrongPassword`; no cifra el resto de SQLite |
| Resistencia a intentos de autenticación | `ui/PantallaLogin.kt`: bloqueo de 30 s tras 5 fallos | P9 pendiente en teléfono; es un control del login local, no del PIN de red ni de ataques offline |
| Confidencialidad e integridad en comunicación | `seguridad/Cripto.kt` + `enlace/EnlaceBase.kt`: sal pública de sesión de 16 bytes, KDF 120.000 iteraciones, AES-256-GCM, IV de 12 bytes, tag de 128 bits | Pruebas de PIN incorrecto, manipulación, distinta sal, handshake inválido y socket local; PIN corto conserva riesgo offline |
| Control de acceso y mínimo privilegio | `seguridad/Permisos.kt`, `Sesion.puedeControlar`, `EnlaceBase`: cuenta y acceso del nodo; PIN de lectura no concede control aunque el cliente declare operador | Pruebas de permisos y cliente observador manipulado; validación visual P11 pendiente |
| Frescura y rechazo de repetición | `enlace/ProtocoloSesion.kt`: identificador por conexión, dirección C/S y contador creciente dentro de AES-GCM | Pruebas de replay, reflexión, sesión anterior y contador inválido |
| Validación de entradas | `EnlaceBase`: límite de 4096 caracteres y sal/versionado estrictos; `Mensaje.parse` y `Simulador`: comandos válidos; `BaseDatos`: consultas parametrizadas | Pruebas de tramas y comandos; no equivale a evaluación exhaustiva de entradas |
| Disponibilidad y comportamiento seguro | `EnlaceBase`: plazo de handshake 10 s, heartbeat/vigilancia; `Sesion`: detiene simulador tras pérdida; bomba con límite 60 s | Pruebas del simulador; caída de enlace, distancia y reconexión en teléfonos pendientes |
| Protección de datos locales | `AndroidManifest.xml`: `allowBackup=false`; historial local, contraseñas con hash | Inspección de código; sin cifrado integral de SQLite ni evaluación completa de privacidad |

## 9. Explicación para la presentación

Ver [protocolo y derivación del PIN](docs/PROTOCOLO_SESION.md) y [mediciones y evidencia de dos teléfonos](docs/EVIDENCIA_FISICA_U2.md). Las copias Android antiguas dentro de `SmartPet esp32/` son material histórico; el código activo es `Smartpet/app/src/`.


## 10. Validación local de la corrección (22 de octubre de 2026)

Comando ejecutado desde `Smartpet/`: `./gradlew.bat :app:testDebugUnitTest :app:assembleDebug :app:lintDebug --offline --console=plain`.

- Resultado: **BUILD SUCCESSFUL**. 21 pruebas JVM, cero fallos/errores/omitidas: SeguridadTest 7, WifiIntegracionTest 6, SimuladorTest 7 y ExampleUnitTest 1.
- APK debug generada: `app/build/outputs/apk/debug/app-debug-0.3.2.apk`. Instalar esta misma compilación en ambos teléfonos; mantiene la versión existente 0.3.2.
- Lint: cero errores, 23 advertencias (dependencias, contexto estático, recursos y recomendaciones de estilo); no se afirma lint sin advertencias.
- La prueba nueva de sal por conexión falló antes del arreglo por timeout: el nodo anterior no enviaba sal. Tras el arreglo pasa; las pruebas verifican sal nueva al reconectar, derivación con sal explícita, rechazo de sal inválida/versión antigua y conservación de telemetría, comandos, PIN incorrecto y permisos.
- En la verificación inicial la UI solo se inspeccionó en código; la verificación posterior de la sección 11 incluye una prueba Compose en teléfono y pruebas físicas. Las pruebas de sockets son locales (`127.0.0.1`). No acreditan dos teléfonos físicos ni la conectividad ESP32/Python.

En este Windows el directorio temporal largo del entorno provocó `Unable to establish loopback connection` en Java. Se usó temporalmente una ruta corta para `TEMP`, `TMP`, `java.io.tmpdir` y `jdk.net.unixdomain.tmpdir`, y se indicó el SDK Android por variable de entorno. No se cambiaron configuraciones permanentes del sistema ni se añadió una ruta personal al código del proyecto.


## 11. Nueva verificación física y corrección de reactividad

Se probó el S22+ como panel operador y el A52s como nodo por Wi-Fi: dispensado, cambio de telemetría, tres ciclos de bomba, corte de Wi-Fi con apagado seguro y una reconexión manual. Se corrigió un fallo de actualización del estado habilitado de los botones, reproducido antes y verificado después con una prueba de Compose en el S22+.

Ver [informe y evidencia real](docs/VERIFICACION_CONEXION_2026-10-22.md) y [regresión reproducible de UI](verificacion/README.md). Las mediciones de sondeo de la interfaz incluyen USB y no equivalen a RTT de Wi-Fi. Distancia, Bluetooth físico y estabilidad prolongada siguen pendientes.
