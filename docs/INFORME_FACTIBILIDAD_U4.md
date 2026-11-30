<!--
  BORRADOR COMPLETO — INFORME DE FACTIBILIDAD IMPLEMENTATIVA (UNIDAD 4 - TI3042)
  Formato sugerido al pasar a Word/PDF:
  - Papel tamaño carta, márgenes 2,5 cm en los 4 lados.
  - Fuente: Arial o Calibri (Cuerpo), tamaño 11 normal, títulos 14 negrita, subtítulos 12 negrita.
  - Párrafos justificados, interlineado sencillo.
  - Dejar la Tabla de Contenidos en una página independiente de la Introducción.
  - Completar los datos de portada e insertar las capturas de pantalla reales desde:
    Smartpet/docs/evidencias/2026-10-22/
-->

# INFORME FACTIBILIDAD IMPLEMENTATIVA

**Título del Proyecto:** SmartPet Station: Sistema IoT Seguro para Dosificación e Hidratación Automatizada de Mascotas

* **Asignatura:** Aplicaciones Móviles para IoT (TI3042)
* **Sección:** [Completar]
* **Nombre del académico:** [Completar]
* **Nombre de los integrantes del grupo:** [Completar]
* **Fecha de entrega:** Noviembre de 2026
* **Sede:** [Completar], Chile

---

## Contenido

*(Insertar aquí la Tabla de Contenidos automática de Word en una página independiente antes de la Introducción, y actualizarla en su totalidad al finalizar).*

---

## I. Introducción

El Internet de las Cosas (IoT) ha transformado la interacción cotidiana con dispositivos físicos mediante la integración de microcontroladores, sensores, actuadores y aplicaciones móviles capaces de operar de forma remota y segura. En el ámbito del cuidado animal, la automatización de la alimentación e hidratación responde a la necesidad de garantizar continuidad operativa, dosificación controlada y supervisión a distancia sin depender exclusivamente de la presencia humana.

En el marco de la asignatura Aplicaciones Móviles para IoT (TI3042), se desarrolló el prototipo **SmartPet Station**, una solución multi-nodo basada en tres microcontroladores ESP32 interconectados mediante buses UART cifrados y gestionados desde una aplicación móvil Android desarrollada en Kotlin y Jetpack Compose. El sistema integró un nodo de sensores encargado de medir peso en plato, nivel de tolva, nivel de agua y caudal; un nodo de actuadores responsable del accionamiento de compuerta mediante servomotor y bomba hidráulica; y un nodo concentrador (*Hub*) que expuso un punto de acceso Wi-Fi con comunicación TCP cifrada.

Durante las unidades previas se implementó la arquitectura de software y firmware, incorporando un protocolo de sesión seguro (V3) con derivación de claves PBKDF2-HMAC-SHA256, cifrado autenticado AES-256-GCM, control de acceso basado en roles (operador y observador) y mecanismos de parada segura (*fail-safe*) ante pérdida de enlace. Asimismo, se ejecutaron pruebas unitarias en Android, validación criptográfica nativa en C++/Python, compilación reproducible del firmware y pruebas físicas de conectividad entre dispositivos móviles.

El presente informe consolidó la documentación técnica del prototipo desarrollado en hardware, comunicaciones inalámbricas y aplicación móvil, y evaluó su factibilidad técnica, económica y operativa en tres entornos posibles de implementación, considerando estándares de Tecnología Operacional (OT), restricciones específicas y recomendaciones para su escalamiento hacia escenarios reales.

---

## II. Objetivos

### Objetivo General

Evaluar la factibilidad técnica, económica y operativa de implementar la solución IoT **SmartPet Station** en distintos entornos de trabajo, integrando hardware basado en microcontroladores ESP32, comunicaciones inalámbricas seguras y una aplicación móvil Android bajo estándares de la industria OT.

### Objetivos Específicos

1. Documentar la selección, integración, esquema de conexión y validación del microcontrolador ESP32 junto con los sensores y actuadores que conforman el prototipo físico-lógico del sistema.
2. Analizar la implementación y programación de las interfaces inalámbricas empleadas en el sistema, detallando las medidas de seguridad criptográfica aplicadas en el enlace entre la aplicación móvil y el nodo concentrador.
3. Describir los requisitos, diseño de interfaces, integración con hardware, pruebas de funcionamiento y potencial de escalabilidad industrial de la aplicación móvil desarrollada en Android.
4. Evaluar al menos tres entornos posibles de implementación para la solución propuesta, analizando su factibilidad técnica y económica, su alineación con estándares OT, el impacto de sus restricciones y las recomendaciones de optimización correspondientes.

---

## III. Desarrollo

### 1. Uso de Microcontrolador, Integrando Sensores y Actuadores

#### 1.1 Selección del Microcontrolador

Para la arquitectura de **SmartPet Station** se seleccionó el microcontrolador **ESP32 DevKit clásico** (`esp32:esp32:esp32`), implementado en una topología distribuida de **tres nodos** (`ESP32_1` Sensores, `ESP32_2` Actuadores y `ESP32_3` Hub Maestro). Esta elección se fundamentó en los siguientes requisitos técnicos de la aplicación:

* **Disponibilidad de múltiples interfaces UART por hardware:** El ESP32 clásico dispone de dos puertos UART adicionales al puerto USB de depuración (`Serial1` y `Serial2`), lo que permite al nodo concentrador (`ESP32_3`) comunicarse simultáneamente por enlaces seriales dedicados e independientes con el nodo de sensores y el nodo de actuadores sin multiplexación ni colisiones de bus.
* **Conectividad inalámbrica integrada:** Incorpora radio Wi-Fi 802.11 b/g/n (2,4 GHz) y Bluetooth Clásico/BLE en el mismo encapsulado, eliminando la necesidad de módulos externos adicionales para el punto de acceso del concentrador.
* **Capacidades de E/S e interrupciones:** Ofrece pines GPIO configurables con resistencias *pull-up* internas, soporte para generación de señales PWM (necesario para el servomotor) e interrupciones externas rápidas (`IRAM_ATTR`) requeridas por el caudalímetro.
* **Capacidad de memoria y soporte criptográfico:** Cuenta con memoria Flash y RAM suficientes para alojar el stack Wi-Fi TCP, serialización JSON (`ArduinoJson`) y primitivas criptográficas `mbedTLS` (AES-256-GCM y PBKDF2). Según la compilación verificada con Arduino CLI (`esp32:esp32@3.3.2`), el uso de recursos resultó holgado:
  * **Nodo Sensores (`ESP32_1`):** 318.055 bytes de Flash y 21.424 bytes de RAM.
  * **Nodo Actuadores (`ESP32_2`):** 331.875 bytes de Flash y 21.352 bytes de RAM.
  * **Nodo Hub (`ESP32_3`, RTC desactivado):** 925.123 bytes de Flash y 45.224 bytes de RAM (960.887 bytes de Flash y 46.720 bytes de RAM con RTC habilitado).

#### 1.2 Integración de Sensores

El nodo `ESP32_1` (`esp32_1_sensors.ino`) centraliza la adquisición de cuatro variables físicas, publicando telemetría periódica cada 2.000 ms (o bajo demanda mediante el comando `READ`) hacia el Hub:

| Sensor | Pin(es) ESP32_1 | Tipo de Señal | Propósito e Integración |
| :--- | :--- | :--- | :--- |
| **Celda de carga + Módulo HX711** | DT: `GPIO 4`<br>SCK: `GPIO 2` | Digital serial síncrona (24 bits) | Mide el peso del alimento en el plato (`0` a `100 g`). Se integra mediante la biblioteca `HX711` con factor de calibración `SCALE_FACTOR = 420.09`. Al arrancar realiza tara automática con el plato vacío; si el sensor no responde, aplica lógica *fail-closed* reportando `status: "SENSOR_FAULT"` en lugar de simular un peso cero válido. |
| **Sensor Infrarrojo (IR) de tolva** | `GPIO 5` (`INPUT_PULLUP`) | Digital binaria | Detecta presencia de alimento en la tolva de almacenamiento (`LOW` = `FULL`, `HIGH` = `EMPTY`). Permite bloquear órdenes de dispensado cuando la tolva está vacía. |
| **Sensor flotador de nivel de agua** | `GPIO 19` (`INPUT_PULLUP`) | Digital binaria | Detecta disponibilidad de agua en el estanque (`LOW` = `FULL`, `HIGH` = `EMPTY`). Actúa como enclavamiento (*interlock*) de seguridad para impedir el funcionamiento en seco de la bomba. |
| **Caudalímetro de flujo** | `GPIO 23` (`INPUT_PULLUP`) | Pulsos por interrupción (`RISING`) | Cuantifica el flujo de agua en L/min mediante la rutina de interrupción `pulseCounter()` en RAM rápida (`IRAM_ATTR`) y factor `FLOW_FACTOR = 7.5`. |

Adicionalmente, el nodo concentrador (`ESP32_3`) contempla de forma opcional la integración de un reloj de tiempo real **RTC DS3231** por bus I2C (`SDA: GPIO 21`, `SCL: GPIO 22`), controlado mediante la bandera de compilación `SMARTPET_ENABLE_RTC` (desactivada por defecto hasta calibración física) y respaldado en memoria no volátil NVS (`Preferences`) para evitar doble dosificación ante reinicios.

#### 1.3 Integración de Actuadores

El nodo `ESP32_2` (`esp32_2_actuators.ino`) controla dos actuadores físicos sujetos a validación de rangos y temporización de seguridad:

* **Servomotor de compuerta (dispensador de alimento):** Conectado al pin `GPIO 13` mediante la biblioteca `ESP32Servo` (frecuencia de 50 Hz, ancho de pulso de 500 a 2400 µs). Opera entre ángulo cerrado (`0°`) y abierto (`85°`). La apertura se calcula proporcionalmente a la ración solicitada (`10` a `100 g`) mediante `SMARTPET_DISPENSE_MS_PER_GRAM`, acotada entre `800 ms` y `5.000 ms`.
* **Bomba de agua:** Controlada mediante salida digital en `GPIO 12` a través de una etapa de potencia externa (transistor/relé con diodo de protección y alimentación independiente, nunca alimentada directamente desde el pin GPIO). Cuenta con un límite máximo continuo de operación de `60.000 ms` (`MAX_PUMP_MS`) y enclavamiento estricto por estado de agua (`water_ok`).
  * *Nota de hardware:* Dado que `GPIO 12` corresponde a un pin de configuración de arranque (*strapping pin*) del ESP32 clásico, su circuito físico debe garantizar nivel bajo al encendido para no alterar el voltaje de flash interna.

#### 1.4 Esquema de Conexión

La interconexión entre los tres microcontroladores opera a niveles lógicos de **3,3 V** con **masa común (GND)** entre nodos y etapas de potencia. Las líneas UART se conectan de forma cruzada (TX hacia RX), evitando unir las salidas TX de los nodos subordinados.

| Origen | Pin | Destino | Pin | Función |
| :--- | :--- | :--- | :--- | :--- |
| `ESP32_3` (Hub UART1) | `GPIO 26` (RX1) | `ESP32_1` (Sensores UART2) | `GPIO 17` (TX2) | Recepción de telemetría cifrada |
| `ESP32_3` (Hub UART1) | `GPIO 27` (TX1) | `ESP32_1` (Sensores UART2) | `GPIO 16` (RX2) | Envío de comando `READ` cifrado |
| `ESP32_3` (Hub UART2) | `GPIO 16` (RX2) | `ESP32_2` (Actuadores UART2) | `GPIO 17` (TX2) | Recepción de `ACK` y estado |
| `ESP32_3` (Hub UART2) | `GPIO 17` (TX2) | `ESP32_2` (Actuadores UART2) | `GPIO 16` (RX2) | Envío de comandos y *heartbeat* |

```mermaid
flowchart LR
    APP["App Móvil Android<br/>(Panel de Control)"] <-- "Wi-Fi TCP :5050<br/>(AES-256-GCM + SALT V3)" --> HUB["ESP32 #3: HUB<br/>Wi-Fi AP: SmartPet_Station<br/>(Opcional RTC DS3231: SDA 21 / SCL 22)"]

    HUB <-- "UART1 (RX 26 / TX 27)<br/>AES-256-GCM" --> SEN["ESP32 #1: SENSORES<br/>UART2 (RX 16 / TX 17)"]
    HUB <-- "UART2 (RX 16 / TX 17)<br/>AES-256-GCM" --> ACT["ESP32 #2: ACTUADORES<br/>UART2 (RX 16 / TX 17)"]

    SEN --- HX["HX711 Celda Carga (DT 4 / SCK 2)"]
    SEN --- IR["Sensor IR Tolva (GPIO 5)"]
    SEN --- FL["Flotador Agua (GPIO 19)"]
    SEN --- CA["Caudalímetro (GPIO 23)"]

    ACT --- SV["Servomotor Compuerta (GPIO 13)"]
    ACT --- BM["Bomba Agua + Etapa Potencia (GPIO 12)"]
```

*(Nota: Para la versión final en Word/PDF, se recomienda complementar este diagrama con las capturas del esquemático de Wokwi ubicadas en `SmartPet esp32/wokwi/`).*

#### 1.5 Pruebas y Validación

La validación del subsistema de microcontroladores y protocolo se realizó en dos niveles complementarios:

1. **Compilación reproducible de firmware:** Los tres nodos (incluyendo las variantes del Hub con RTC activado y desactivado) fueron compilados sin errores (código de salida `0`) mediante `arduino-cli` sobre el core `esp32:esp32@3.3.2`. Esta etapa permitió detectar y corregir compatibilidades de la API PBKDF2 de `mbedTLS` y colisiones de nombres antes de la entrega.
2. **Validación nativa del protocolo en C++ (`SmartPetProtocol.h`):** Mediante el script `SmartPet esp32/verificacion_u3/native/verify_native.py`, se compiló el encabezado real de producción con adaptadores de Windows CNG, obteniendo resultado **PASS native** y **PASS cross-provider AES-GCM**. Se verificó el vector PBKDF2 de 120.000 iteraciones, cifrado/descifrado bidireccional Python/C++, rechazo por alteración de trama, rechazo de *replay*, expiración/rotación de desafíos y límites de longitud.
3. **Alcance y brecha física declarada:** Tal como se documentó en `VERIFICACION_U3.md` y `README_U3.md`, la compilación y las pruebas nativas validan la lógica de control, el protocolo criptográfico y el *watchdog*; la calibración gravimétrica (`SCALE_FACTOR`, `SMARTPET_DISPENSE_MS_PER_GRAM`), el flujo hidráulico (`FLOW_FACTOR`) y la estabilidad eléctrica prolongada sobre el montaje físico completo quedan definidos como pruebas de aceptación previas al despliegue en entorno real.

---

### 2. Empleo de Antenas Inalámbricas

#### 2.1 Selección de Antenas

El sistema emplea una estrategia de conectividad inalámbrica local sin dependencia de Internet:

* **Interfaz principal (Hardware ESP32 – App Móvil): Wi-Fi 2,4 GHz (IEEE 802.11 b/g/n)** integrada en el módulo `ESP32_3` (antena impresa en PCB). Se seleccionó Wi-Fi en modo **SoftAP (Punto de Acceso)** frente a Bluetooth debido a su mayor ancho de banda, estabilidad de socket TCP/IP (puerto `5050`), menor sensibilidad a variaciones de implementación entre versiones de Android y mayor alcance útil en interiores (15–30 m frente a ~10 m del Bluetooth clásico).
* **Interfaz secundaria (Modo Simulador / Respaldo): Bluetooth Clásico (RFCOMM / SPP)** con UUID estándar `00001101-0000-1000-8000-00805F9B34FB` soportado en la aplicación Android (`BluetoothEnlace.kt`) para enlaces punto a punto de corto alcance entre dispositivos móviles cuando no se dispone de red Wi-Fi.

#### 2.2 Integración con el Microcontrolador

En el nodo concentrador (`ESP32_3`), la antena Wi-Fi está integrada directamente en el SoC ESP32 mediante traza PCB de 2,4 GHz, lo que evita cableado externo susceptible a ruido eléctrico. A nivel de arquitectura de placa, el posicionamiento del `ESP32_3` debe mantenerse alejado de las bobinas del relé, la bomba hidráulica y el servomotor para reducir interferencia electromagnética (EMI) sobre la etapa de radiofrecuencia.

#### 2.3 Configuración y Programación

La configuración inalámbrica del Hub se inicializa en `setup()` de `esp32_3_hub.ino`:

* **Provisionamiento privado:** El script `provision.py` genera el archivo `config.h` con el SSID (`SmartPet_Station`), una contraseña WPA2 aleatoria de al menos 12 caracteres, los PIN de control y lectura, y dos claves UART independientes.
* **Modo SoftAP y Servidor TCP:** Se configura `WiFi.mode(WIFI_AP)` y `WiFi.softAP(SMARTPET_AP_SSID, SMARTPET_AP_PASSWORD)`. El servidor TCP escucha en el puerto `5050` (`WiFiServer server(5050)`) con `server.setNoDelay(true)` para deshabilitar el algoritmo de Nagle y minimizar la latencia de tramas pequeñas de telemetría y comandos.
* **Gestión de sesión única:** El servidor acepta un único cliente activo a la vez (`if (stage || ...)` rechaza conexiones concurrentes) y mantiene supervisión mediante `PING` cada `2.000 ms` y cierre automático tras `8.000 ms` de silencio o `10.000 ms` de handshake incompleto.

#### 2.4 Consideraciones de Seguridad

La seguridad de la comunicación inalámbrica no descansa únicamente en el cifrado WPA2 del punto de acceso, sino en un protocolo de capa de aplicación (**Protocolo V3**) implementado de extremo a extremo en `SmartPetProtocol.h` y `Cripto.kt`:

1. **Negociación de sal aleatoria por conexión (`SALT;V3`):** Al aceptar la conexión TCP, el Hub genera 16 bytes aleatorios (`esp_fill_random`) y envía `SALT;V3;<Base64>`. El cliente nunca transmite el PIN por la red.
2. **Derivación de clave robusta:** Ambos extremos derivan una clave simétrica de 256 bits mediante `PBKDF2-HMAC-SHA256` con **120.000 iteraciones** a partir del PIN de 6 dígitos y la sal de sesión.
3. **Handshake mutuo con Nonces:** El intercambio `HELLO;<rol>;<nonce_cliente>` → `CHALLENGE;<nonce_cliente>;<nonce_servidor>` → `AUTH;<nonce_servidor>` → `READY;<acceso>` autentica a ambos extremos y vincula la sesión a un identificador único.
4. **Cifrado autenticado AES-256-GCM y Anti-Replay:** Todas las tramas operativas (`V2;<sesión>;<C|S>;<contador>;<TIPO;CLAVE;VALOR>`) se cifran con AES-256-GCM (IV aleatorio de 12 bytes y etiqueta de autenticación de 16 bytes). El contador monotónico creciente por dirección impide ataques de repetición (*replay*) y reflexión.
5. **Control de privilegios:** El PIN de lectura solo habilita el rol `observador`, impidiendo la ejecución de comandos incluso si un cliente manipulado declara rol `operador`.
6. **Limitación conocida y recomendación de mejora:** Tal como se documenta en `PROTOCOLO_SESION.md`, una sal pública no impide ataques de fuerza bruta *offline* sobre un PIN de 6 dígitos si un atacante captura tráfico. Para un despliegue comercial o industrial se recomienda reemplazar el PIN corto por un secreto de alta entropía o un protocolo PAKE (como SPAKE2+), además de habilitar **Secure Boot** y **Flash Encryption** en el ESP32 para proteger las claves almacenadas en memoria flash.

---

### 3. Aplicación Móvil e IoT

#### 3.1 Requisitos de la Aplicación

**Requisitos Funcionales (RF):**
* **RF1 — Autenticación y Gestión de Usuarios:** Permitir el registro e inicio de sesión local con contraseñas de mínimo 8 caracteres, asignando rol `operador` al primer usuario y `observador` a los siguientes.
* **RF2 — Selección de Modo y Conectividad:** Permitir conectar el Panel de Control al Hub ESP32 vía Wi-Fi TCP (puerto 5050) o utilizar el modo Nodo Simulador por Wi-Fi/Bluetooth mediante PIN de 6 dígitos.
* **RF3 — Monitoreo de Telemetría en Tiempo Real:** Visualizar peso del alimento en gramos (`0–100 g`), estado de tolva (`FULL`/`EMPTY`), estado de agua (`BINARIA`: `FULL`/`EMPTY` en ESP32), caudal y origen de datos (`ESP32` o `SIMULACION`).
* **RF4 — Control de Actuadores (Solo Operador):** Permitir dispensar raciones (`10` a `100 g` sin superar la capacidad de `100 g` del plato), activar/desactivar la bomba de agua y ejecutar parada de emergencia (`emergency_stop`).
* **RF5 — Alertas e Historial:** Emitir notificaciones locales en Android 13+ ante niveles críticos y almacenar las lecturas en SQLite local para consulta histórica.

**Requisitos No Funcionales (RNF):**
* **RNF1 — Seguridad Local:** Almacenamiento de credenciales con sal + PBKDF2 (120.000 iteraciones), bloqueo de 30 s tras 5 intentos fallidos, consultas SQLite parametrizadas y `allowBackup="false"`.
* **RNF2 — Resiliencia y Fail-Safe:** Detección de pérdida de enlace en ≤ 8 s y deshabilitación reactiva de controles cuando exista una operación pendiente o falta de permisos.
* **RNF3 — Operación Offline:** Funcionamiento completo en red local sin requerir acceso a Internet ni servicios en la nube.

#### 3.2 Diseño de la Aplicación

La aplicación fue desarrollada en **Kotlin** utilizando **Jetpack Compose (Material 3)** bajo una arquitectura reactiva basada en `StateFlow` y corrutinas (`Smartpet/app/src/main/java/cl/inacap/smartpet/`). Se compone de cinco pantallas principales:

1. **Pantalla de Inicio de Sesión (`PantallaLogin.kt`):** Gestiona el ingreso y registro de usuarios contra SQLite (`BaseDatos.kt`), validando longitud mínima de contraseña, mostrando mensajes de bloqueo temporal ante 5 intentos fallidos y permitiendo el acceso al panel según el rol asignado.
2. **Pantalla de Conexión (`PantallaConexion.kt`):** Permite seleccionar el medio de transporte (Wi-Fi TCP o Bluetooth RFCOMM), ingresar la dirección IP del Hub (por defecto `192.168.4.1`, puerto `5050`), definir el rol de conexión e introducir el PIN de 6 dígitos (con soporte de lectura QR vía `QrUtil.kt`).
3. **Pantalla de Panel de Control (`PantallaPanel.kt`):** Interfaz principal del usuario. Muestra las tarjetas de telemetría en vivo (peso en gramos, nivel de agua, estado de tolva, origen del nodo), el selector de ración (`10–100 g`), botones de dispensado, control de bomba ON/OFF y botón de parada de emergencia. Los controles están gobernados reactivamente por `Sesion.puedeControlar && !pendiente`, bloqueándose automáticamente para usuarios `observador` o cuando la suma `peso + ración > 100 g`.
4. **Pantalla de Nodo Simulador (`PantallaNodo.kt`):** Utilizada para pruebas y demostraciones sin hardware físico conectado, permitiendo simular variaciones de peso y nivel mediante deslizadores y visualizar el estado de los actuadores y el envío periódico cada 2 segundos.
5. **Pantalla de Historial (`PantallaHistorial.kt`):** Presenta una lista desplazable (`LazyColumn`) con las últimas 50 lecturas persistidas en SQLite, conservando la distinción entre mediciones binarias del flotador ESP32 y porcentuales del simulador sin alterar registros históricos.

*(Nota: Insertar en esta sección las capturas reales de la aplicación ubicadas en `Smartpet/docs/evidencias/2026-10-22/01-panel-operador-conectado.png`, `02-dispensado-confirmado-panel.png`, `04-panel-controles-operador.png` y `08-panel-reconectado.png`).*

#### 3.3 Integración de Hardware

La comunicación entre la app Android y el `ESP32_3` (Hub) se implementa mediante la jerarquía `Enlace` → `EnlaceBase` → `WifiEnlace` / `BluetoothEnlace`:

* `WifiEnlace.kt` establece el socket TCP hacia `192.168.4.1:5050` en `Dispatchers.IO`.
* `EnlaceBase.kt` recibe `SALT;V3`, ejecuta `Cripto.deriveAESKey()` y completa el handshake `HELLO/CHALLENGE/AUTH/READY`.
* `ProtocoloSesion.kt` empaqueta cada orden (`CMD;dispense;34`, `CMD;pump;ON`, `CMD;emergency_stop;ON`) y cada latido (`PING;enlace;OK`) en tramas `V2` cifradas con AES-256-GCM.
* El Hub traduce la orden a JSON y la envía por UART cifrada al `ESP32_2`, devolviendo a la app las confirmaciones `ACK;dispense;IN_PROGRESS`, `ACK;dispense;COMPLETED` y los metadatos `META;origen;ESP32` y `META;agua;BINARIA`.

#### 3.4 Pruebas y Validación

La aplicación móvil fue sometida a pruebas automatizadas y pruebas físicas entre dispositivos:

* **Pruebas unitarias JVM (Gradle):** La ejecución de `:app:testDebugUnitTest :app:assembleDebug :app:lintDebug --offline` finalizó con **BUILD SUCCESSFUL**, aprobando **24 pruebas con 0 fallos y 0 errores** (`SeguridadTest`: 7, `SimuladorTest`: 7, `WifiIntegracionTest`: 7, `OrigenNodoTest`: 1, `ReporteBinarioTest`: 1, `ExampleUnitTest`: 1) y **0 errores de Lint**.
* **Pruebas de tráfico TCP local:** En ensayos de 2 minutos sobre sockets locales se registraron 60/60 telemetrías y 60/60 órdenes/ACK sin cortes, con un RTT sintético promedio de `0,870 ms` (p95: `1,244 ms`). Se comprobó el cierre automático a los `8,008 s` por silencio y a los `10,002 s` por handshake incompleto, además del bloqueo de replay y alteración AES-GCM.
* **Pruebas físicas entre teléfonos (22-10-2026):** Se verificó la conexión Wi-Fi TCP entre un **Samsung A52s** (Nodo Simulador) y un **Samsung S22+** (Panel Operador) durante una sesión de `121,2 s`. Se validó el dispensado de `34 g` (pasando el plato de `50,0 g` a `84,0 g`), tres ciclos de bomba ON/OFF, corte *fail-safe* al desactivar el Wi-Fi del panel y reconexión posterior exitosa, junto con una prueba instrumentada Compose que validó la reactividad de los botones.

#### 3.5 Escalabilidad

Para proyectar **SmartPet Station** hacia una implementación comercial o industrial, la aplicación móvil requeriría incorporar las siguientes funcionalidades:

1. **Soporte Multi-Dispositivo y Topología Cliente-Broker (MQTT sobre TLS):** Reemplazar la conexión TCP punto a punto (un cliente por Hub) por un cliente MQTT/TLS que permita supervisar simultáneamente decenas de estaciones desde un único panel.
2. **Sincronización en la Nube y Panel Web Administrativo:** Incorporar respaldo remoto de telemetría histórica (PostgreSQL/InfluxDB) para auditoría de consumo, trazabilidad sanitaria y analítica predictiva de reposición de insumos.
3. **Gestión Avanzada de Perfiles y Programación Remota:** Sincronización de calendarios de dosificación por jaula, mascota o lote, con sincronización horaria NTP y notificaciones push (FCM) fuera de la red local.
4. **Actualizaciones OTA (*Over-The-Air*) y Diagnóstico:** Módulo en la app o servidor para desplegar actualizaciones firmadas de firmware en los nodos ESP32 y monitorear salud de sensores (`SENSOR_FAULT`, voltaje de alimentación y calidad de señal RSSI).

---

### 4. Análisis de Entornos Posibles

#### 4.1 Identificación de Entornos

Se identificaron tres entornos representativos donde la solución **SmartPet Station** puede implementarse con distintos niveles de exigencia operativa:

1. **Entorno 1 — Hogar Doméstico Inteligente:** Vivienda particular con 1 a 2 mascotas, donde el usuario busca automatizar raciones diarias y monitorear agua/alimento desde su teléfono dentro de la red doméstica.
2. **Entorno 2 — Clínica Veterinaria u Hotel/Guardería de Mascotas:** Establecimiento comercial con múltiples caniles o áreas de hospitalización/hospedaje (5 a 20 estaciones), operado por personal técnico (veterinarios y cuidadores) que requiere control de acceso y trazabilidad de ingesta.
3. **Entorno 3 — Criadero o Centro de Rescate Animal a Mediana Escala:** Instalación semi-industrial o rural con alta densidad de animales, condiciones ambientales variables (polvo, humedad) y necesidad de operación continua con mínima intervención manual.

#### 4.2 Evaluación de Factibilidad (Técnica y Económica)

**Factibilidad Técnica:**
* **Entorno 1 (Hogar):** **Alta.** El prototipo actual cubre prácticamente el 100% de los requerimientos: red Wi-Fi local sin dependencia de nube, raciones de `10–100 g`, interfaz simple y seguridad suficiente para entorno doméstico.
* **Entorno 2 (Clínica / Hotel):** **Media-Alta.** Técnicamente viable en arquitectura, pero exige migrar el Hub de modo SoftAP aislado a modo estación Wi-Fi conectado a la VLAN corporativa (o broker MQTT local) para que el personal no deba cambiar de red Wi-Fi al revisar cada estación.
* **Entorno 3 (Criadero / Centro de Rescate):** **Media.** El sistema base requiere adecuación mecánica (tolvas de mayor capacidad, actuadores de mayor torque) y electrónica (gabinetes IP65, respaldo energético UPS y enlace de mayor alcance como Wi-Fi direccional o LoRa/RS-485).

**Factibilidad Económica (estimación referencial por estación en CLP):**

| Componente / Ítem | Entorno 1: Hogar | Entorno 2: Clínica / Hotel (por estación) | Entorno 3: Criadero / Centro (por estación) |
| :--- | :--- | :--- | :--- |
| 3x ESP32 DevKit (~$7.000 c/u) | $21.000 | $21.000 | $21.000 (o consolidación en 1 ESP32 industrial) |
| Sensores (HX711 + celda, IR, flotador, caudalímetro) | $18.000 | $18.000 | $35.000 (sensores grado IP65/metálicos) |
| Actuadores (Servo + Bomba + Etapa potencia + Fuente) | $16.000 | $22.000 (servo torque metálico) | $45.000 (actuadores industriales 12V/24V) |
| Gabinete, cableado y estructura mecánica | $15.000 (impresión 3D / acrílico) | $25.000 (gabinete lavable) | $50.000 (gabinete estanco IP65 + UPS básico) |
| **Costo unitario estimado de hardware** | **~$70.000 CLP** | **~$86.000 CLP** | **~$151.000 CLP** |
| **Evaluación económica** | **Altamente factible** (competitivo frente a dispensadores comerciales de $90.000–$160.000 CLP). | **Factible** (el ahorro en horas-hombre de supervisión y registro justifica la inversión en 3–6 meses). | **Factible a escala** (requiere inversión inicial mayor, compensada por reducción de merma de alimento y control sanitario). |

#### 4.3 Cumplimiento de Estándares OT (*Operational Technology*)

La implementación en entornos productivos exige alinear el sistema con principios y marcos de referencia de Tecnología Operacional (como **IEC 62443** para seguridad en automatización industrial e **ISO/IEC 27400:2022** para seguridad y privacidad IoT):

* **Disponibilidad y Estado Seguro (*Fail-Safe*):** En sistemas OT la integridad física prima sobre la disponibilidad de datos. El proyecto implementa *watchdog* local de 3 s en `ESP32_2`, límite de bomba de 60 s, enclavamiento por falta de agua y rechazo *fail-closed* ante fallo del HX711 (`SENSOR_FAULT`), evitando sobredosificación o daños eléctricos.
* **Control de Acceso y Mínimo Privilegio (RBAC):** La separación estricta entre PIN/rol `operador` y `observador` en el Hub y la app se alinea con la segmentación de privilegios exigida en entornos OT para evitar maniobras accidentales por personal no autorizado.
* **Integridad y Autenticidad de Comandos:** El uso de AES-256-GCM y contadores monotónicos en TCP y UART protege contra inyección o alteración de órdenes en tránsito.
* **Brechas para cumplimiento OT estricto:** Para certificación o uso crítico bajo IEC 62443 se requiere: (a) segmentación física/VLAN entre red corporativa IT y red de dispositivos OT, (b) habilitación de *Secure Boot* y *Flash Encryption* en los ESP32, (c) registro centralizado de auditoría (*Syslog*/SIEM) y (d) reemplazo del PIN de 6 dígitos por autenticación mutua basada en certificados o secretos de alta entropía.

#### 4.4 Impacto de Limitaciones y Restricciones

| Entorno | Limitación / Restricción Específica | Impacto Operativo |
| :--- | :--- | :--- |
| **1. Hogar Doméstico** | Cortes de energía eléctrica domésticos; conexión punto a punto (1 usuario a la vez en SoftAP); ausencia de acceso remoto fuera del hogar. | Si se corta la luz sin batería de respaldo, se pierde la dosificación programada (si se habilita RTC); el usuario no puede monitorear desde fuera de la casa sin VPN/broker externo. |
| **2. Clínica / Hotel** | Interferencia Wi-Fi en pasillos con múltiples estaciones; necesidad de desinfección frecuente (humedad/líquidos); cambio manual de red Wi-Fi por estación. | Latencia o desconexiones frecuentes si cada estación crea su propio SoftAP en canales superpuestos; riesgo de corrosión o falso contacto en pines expuestos si no hay sellado. |
| **3. Criadero / Centro** | Polvo de alimento balanceado y humedad ambiental; gran distancia entre galpones; capacidad limitada de tolva y plato (100 g max en prototipo actual). | Obstrucción mecánica del servomotor o suciedad en el sensor IR; pérdida de enlace Wi-Fi por atenuación de muros; necesidad de recarga manual demasiado frecuente si no se escala el volumen. |

#### 4.5 Pruebas y Validación por Entorno

Para asegurar la correcta integración y funcionamiento de sensores, actuadores y comunicaciones antes de operar en cada entorno, se definen los siguientes métodos de validación:

1. **Pruebas de calibración gravimétrica y volumétrica:** Pesaje real en balanza de referencia para ajustar `SCALE_FACTOR`, `SMARTPET_DISPENSE_MS_PER_GRAM` y `FLOW_FACTOR`, verificando desviación < ±5% en 10 ciclos consecutivos de dispensado (`10 g`, `50 g`, `100 g`).
2. **Pruebas de estrés y estabilidad prolongada (24–72 horas):** Ejecución continua del sistema midiendo tasa de paquetes perdidos, deriva del sensor HX711 por temperatura y estabilidad de memoria libre (*heap*) en los tres ESP32.
3. **Pruebas de contingencia (*Fail-Safe*) y recuperación eléctrica:** Simulación de corte de energía, desconexión física de un cable UART, desconexión de celda HX711 y vaciado repentino de estanque durante bombeo activo, verificando paso a estado seguro en ≤ 3 s.
4. **Pruebas de cobertura radioeléctrica:** Medición de RSSI y tasa de reconexión a distintas distancias y a través de muros propios de cada entorno.

#### 4.6 Recomendaciones

* **Para Hogar Doméstico:** Incorporar una fuente con respaldo de batería (UPS DC 5V/12V) junto con la activación y calibración del módulo **RTC DS3231** (`SMARTPET_ENABLE_RTC=1`) para mantener los horarios de alimentación ante cortes de luz o desconexión del celular.
* **Para Clínica Veterinaria / Hotel:** Migrar el `ESP32_3` de modo `WIFI_AP` a `WIFI_STA` integrado a un router dedicado en VLAN OT con un broker **MQTT local**, permitiendo que la app Android supervise todas las estaciones desde una sola pantalla sin cambiar de red. Utilizar conectores estancos y gabinetes lavables.
* **Para Criadero / Centro de Rescate:** Escalar la mecánica (compuerta con motor paso a paso o sinfín de mayor torque y tolva > 5 kg), proteger sensores con grado **IP65**, incorporar protecciones eléctricas contra sobrecorriente en la etapa de potencia de la bomba y reemplazar el enlace Wi-Fi directo por **Ethernet (ESP32-ETH)** o **RS-485 industrial** en galpones con alta atenuación.

---

## IV. Conclusiones

El desarrollo del proyecto **SmartPet Station** permitió consolidar una solución IoT funcional y modular que integra tres microcontroladores ESP32, sensores de variables físicas (peso, presencia de alimento, nivel de agua y caudal), actuadores controlados por enclavamientos de seguridad y una aplicación móvil Android desarrollada en Kotlin con Jetpack Compose. A diferencia de prototipos básicos que transmiten órdenes en texto plano, la arquitectura implementada incorporó ciberseguridad desde el diseño mediante el protocolo V3 (sal aleatoria por sesión, derivación PBKDF2-HMAC-SHA256 con 120.000 iteraciones, cifrado autenticado AES-256-GCM y control de acceso basado en roles).

La separación de responsabilidades en tres nodos físicos (`ESP32_1` para adquisición de sensores, `ESP32_2` para actuación segura con *watchdog* de 3 segundos y `ESP32_3` como concentrador Wi-Fi/UART) demostró ser un aporte clave para la confiabilidad del sistema. Asimismo, las pruebas unitarias en Android (24 pruebas aprobadas), la validación criptográfica nativa C++/Python (`PASS native`) y los ensayos físicos entre dispositivos móviles confirmaron la robustez lógica del protocolo y de los mecanismos de parada segura ante pérdida de enlace.

Al analizar la factibilidad implementativa en tres entornos diferenciados —hogar doméstico, clínica/hotel veterinario y criadero a mediana escala—, se concluye que el prototipo es técnica y económicamente viable de forma inmediata para el entorno doméstico (~$70.000 CLP por unidad), mientras que su adopción en entornos comerciales o semi-industriales requiere adaptaciones específicas de infraestructura de red (transición a MQTT sobre VLAN OT), encapsulado físico (protección IP65 y respaldo energético) y endurecimiento criptográfico del hardware (*Secure Boot* y *Flash Encryption*).

Como líneas futuras de profundización que no fueron abordadas en esta etapa académica, se propone: (1) ejecutar la calibración física completa de los factores `SCALE_FACTOR`, `FLOW_FACTOR` y `SMARTPET_DISPENSE_MS_PER_GRAM` sobre una maqueta electromecánica definitiva; (2) sustituir el PIN de 6 dígitos por un protocolo de intercambio autenticado por contraseña resistente a ataques *offline* (PAKE) o certificados mutuos; y (3) implementar un backend MQTT con persistencia en base de datos de series temporales para habilitar el monitoreo multi-estación en instalaciones veterinarias.

---

## V. Referencias Bibliográficas

Espressif Systems. (2024). *ESP32 Series Datasheet*. Recuperado de https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf

Google Developers. (2024). *Jetpack Compose documentation*. Android Developers. Recuperado de https://developer.android.com/jetpack/compose

International Electrotechnical Commission. (2018). *Industrial communication networks - Network and system security (IEC 62443)*. Ginebra: IEC.

International Organization for Standardization. (2022). *Cybersecurity — Guidelines for IoT security and privacy (ISO/IEC 27400:2022)*. Ginebra: ISO.

OWASP Foundation. (2024). *Password Storage Cheat Sheet*. Recuperado de https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html

National Institute of Standards and Technology. (2007). *Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM) and GMAC (NIST Special Publication 800-38D)*. Gaithersburg, MD: NIST.
