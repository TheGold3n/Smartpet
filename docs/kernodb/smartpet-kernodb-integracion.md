# SmartPet + KernoDB — Documentación de Integración

> [!NOTE]
> Esta documentación describe **cómo SmartPet puede conectarse a KernoDB** (también llamado **Kerno**) en reemplazo o complemento de su base de datos SQLite actual. KernoDB simula una máquina de almacenamiento físico con garantías de durabilidad, versionado y trazabilidad que SQLite no ofrece.

---

## 1. Qué es cada proyecto

### SmartPet (Android + ESP32)
Dispensador inteligente de alimento y agua para mascotas con:
- **App Android** (Kotlin / Jetpack Compose, `cl.inacap.smartpet`)
- **Firmware ESP32** (3 nodos: sensores, actuadores, hub Wi-Fi)
- **Protocolo V3** cifrado con AES-256-GCM + PBKDF2 sobre sal aleatoria por sesión
- **Base de datos local** SQLite (`smartpet.db`) con 3 tablas:
  - `usuarios` — login y roles
  - `lecturas` — historial de sensores (peso, agua)
  - `reportes` — eventos de consumo con origen (REAL / SIMULACION)

### KernoDB / Kerno (`kernodb-main`)
Motor de base de datos embebida en Rust con:
- **Almacenamiento** tipo LSM tree (decisión ADR-0001), formato v1 congelado
- **Unidades** (units): registros tipados con ID, versión y ciclo de vida
- **Revisiones**: cada cambio queda guardado — nunca se sobrescribe
- **Relaciones**: grafos dirigidos entre unidades
- **Bindings** para Python (`pip install --pre kernodb`) y Node.js
- **Servidor HTTP/gRPC** (`kerno-server`) y servidor **MCP** (`kerno-mcp`)

---

## 2. Por qué KernoDB es "más realista" que el SQLite actual

| Aspecto | SQLite (actual SmartPet) | KernoDB |
|---|---|---|
| Historial | Se borra con `borrarHistorial()` | Cada revisión se guarda permanentemente |
| Consistencia ante fallo | Dependiente del OS | WAL propio + crash recovery verificado en Linux |
| Trazabilidad | Columna `origen` manual (`REAL`/`SIMULACION`) | Ciclo de vida (`active`/`archived`/`deleted`) + metadatos de revisión |
| Búsqueda | SQL plano | Full-text BM25 + búsqueda vectorial + grafo |
| Acceso concurrente | Un writer por proceso | Un proceso propietario del directorio (igual límite, pero explícito) |
| Simulación de fallo físico | No tiene | Testkit con simulación de crash, I/O failures y corrupción |

---

## 3. Arquitectura actual de SmartPet (sin KernoDB)

```mermaid
flowchart TD
    A["App Android\n(Panel / Operador)"] -- "Wi-Fi TCP :5050\nV3 AES-256-GCM" --> B["ESP32 Hub\n(esp32_3_hub)"]
    B -- "UART SecureUart" --> C["ESP32 Sensores\n(ESP32_1)"]
    B -- "UART SecureUart" --> D["ESP32 Actuadores\n(ESP32_2)"]
    A -- "Bluetooth RFCOMM\nV3 AES-256-GCM" --> E["App Android\n(Nodo simulado)"]
    A --> F["SQLite\nsmartpet.db"]
    E --> G["Simulador.kt\nEstado en memoria"]
```

**Flujo de datos:**
1. ESP32 Hub lee sensores → envía `LECTURA;peso;NN.N` y `LECTURA;agua;NN.N`
2. Panel Android recibe → llama `BaseDatos.guardarLectura()` y `registrarReporte()`
3. Operador envía `CMD;dispense;30` → Hub valida → Actuador responde `ACK`
4. Panel registra el reporte en SQLite con `origen = "REAL"` o `"SIMULACION"`

---

## 4. Arquitectura propuesta con KernoDB

```mermaid
flowchart TD
    A["App Android\n(Panel)"] -- "V3 sobre Wi-Fi/BT" --> B["ESP32 Hub o\nSimulador Android"]
    A --> C["KernoDB\n(directorio local)"]
    C --> D["Unidades: lectura\nUnidades: reporte\nUnidades: usuario\nUnidades: sesion"]
    B2["kerno-server\n:8080 HTTP"] --> C
    A2["Script Python\no Node.js"] --> B2
```

> [!IMPORTANT]
> KernoDB es **embebido**: el directorio de base de datos lo abre **un solo proceso a la vez**. En Android esto implica usar los bindings de Python o el servidor HTTP (`kerno-server`) como capa de acceso separada, ya que no hay binding JVM/Kotlin nativo en esta versión alpha.

---

## 5. Mapeo: tablas SQLite → unidades Kerno

### 5.1 Tabla `lecturas`

**SQLite actual:**
```sql
lecturas (id, momento, clave, valor)
```

**En Kerno — Python:**
```python
import kerno, time

with kerno.open("./smartpet-db") as db:
    # Guardar una lectura de peso
    unit_id = db.store("lectura", {
        "clave": "peso",
        "valor": 42.5,
        "momento": int(time.time() * 1000),
        "origen": "REAL"   # o "SIMULACION"
    })
    # Recuperar las últimas 50 lecturas de peso
    lecturas = db.query("lectura")  # todas activas, orden por id (= orden de creación)
```

Cada `store()` **es inmutable**: si el peso cambia, se guarda una unidad nueva. No se borra la anterior. Esto es más fiel a un sensor físico real.

---

### 5.2 Tabla `reportes`

**SQLite actual:**
```sql
reportes (id, momento, tipo, valorAnterior, valorNuevo, detalle, origen)
```

**En Kerno:**
```python
# Reporte de consumo con relación a la lectura que lo disparó
reporte_id = db.store("reporte", {
    "tipo": "comida",
    "valorAnterior": 50.0,
    "valorNuevo": 20.0,
    "detalle": "Nivel disminuido",
    "origen": "REAL",
    "momento": int(time.time() * 1000)
})

# Relacionar el reporte con la lectura que lo generó
db.relate(reporte_id, unit_id, "generado_por")
```

Ahora es posible rastrear **qué lectura generó qué reporte**, algo imposible con la SQLite actual.

---

### 5.3 Tabla `usuarios`

**SQLite actual:**
```sql
usuarios (usuario, sal, hash, rol)
```

> [!CAUTION]
> **No migrar las contraseñas a KernoDB sin revisión.** SmartPet usa PBKDF2-SHA256 con sal de 16 bytes para los usuarios locales — eso es correcto. Sin embargo, Kerno **no tiene cifrado de payload en 1.0-alpha.5**. Si se almacenan hashes de contraseñas en Kerno, el archivo del directorio queda accesible en texto claro. Para el proyecto académico esto puede aceptarse; en producción no.

```python
# Solo guardar metadatos no sensibles; mantener hashes en SQLite
user_id = db.store("usuario", {
    "nombre": "operador1",
    "rol": "operador",
    "registrado_en": int(time.time() * 1000)
})
```

---

## 6. Integración con kerno-server (HTTP)

Si la app Android no puede usar el SDK de Python directamente, se puede levantar `kerno-server` en una PC de la red local y que la app le hable por HTTP.

### 6.1 Levantar el servidor

```bash
# Desde el directorio kernodb-main/kernodb-main/
cargo build --release -p kerno-server
./target/release/kerno-server --db ./smartpet-db --listen 0.0.0.0:8080
```

> [!WARNING]
> En Windows la durabilidad no está verificada. El servidor levanta con advertencia `durability is not verified on this platform`. Para pruebas académicas es aceptable; para producción usar Linux.

### 6.2 Guardar una lectura desde cualquier cliente

```bash
# POST desde curl (o desde la app Android con OkHttp)
curl -X POST http://192.168.x.x:8080/v1/units \
  -H "Content-Type: application/json" \
  -d '{"type": "lectura", "payload": {"text": "{\"clave\":\"peso\",\"valor\":42.5,\"origen\":\"REAL\"}"}}'
```

**Respuesta:**
```json
{
  "id": "01a1ed64ea61729aaacff59d616cd231",
  "type": "lectura",
  "lifecycle": "active",
  "revision": 1,
  "created_at_us": 1794984176225494,
  "payload": {"text": "{\"clave\":\"peso\",\"valor\":42.5,\"origen\":\"REAL\"}"}
}
```

### 6.3 Leer el historial de una unidad (ventaja clave sobre SQLite)

```bash
# Ver todas las revisiones de una unidad — SQLite no puede hacer esto
GET http://localhost:8080/v1/units/01a1ed64ea61729aaacff59d616cd231
```

---

## 7. Integración con kerno-mcp (para agentes IA)

KernoDB incluye un servidor MCP (`kerno-mcp`) que permite a un agente de IA (como este) usar la base de datos como **memoria a largo plazo**. Para SmartPet esto significaría que un agente podría:

- Recordar patrones de consumo del animal
- Relacionar lecturas con eventos (vacaciones, cambio de alimento)
- Buscar por texto libre: `"semanas con bajo nivel de agua"`

```bash
# Compilar el servidor MCP
cargo build --release -p kerno-mcp

# Registrarlo en Claude Code (u otro agente compatible MCP)
claude mcp add smartpet-memory -- ./target/release/kerno-mcp --db ./smartpet-db
```

**Herramientas disponibles al agente:**

| Herramienta | Uso en SmartPet |
|---|---|
| `remember` | Guardar una lectura o evento |
| `relate` | Vincular un reporte a su lectura de origen |
| `recall` | Recuperar historial de un sensor o sesión |
| `history` | Ver todas las revisiones de una lectura |
| `forget` | Borrar lógicamente un registro (queda en disco hasta compactación) |

---

## 8. Flujo de sesión SmartPet con KernoDB activo

```mermaid
sequenceDiagram
    participant A as App Android (Panel)
    participant H as ESP32 Hub
    participant K as KernoDB / kerno-server

    H->>A: SALT;V3;<sal 16B>
    A->>H: HELLO;operador;<nonce>  [AES-GCM]
    H->>A: CHALLENGE;<nonce_panel>;<nonce_hub>
    A->>H: AUTH;<nonce_hub>  [AES-GCM]
    H->>A: READY;operador

    loop Telemetría cada 2 s
        H->>A: LECTURA;peso;42.5  [V2;sesion;S;N]
        A->>K: POST /v1/units  {type:"lectura", payload:...}
        K-->>A: {id: "k1_...", revision: 1}
    end

    A->>H: CMD;dispense;30  [V2;sesion;C;M]
    H->>A: ACK;dispense;IN_PROGRESS
    H->>A: ACK;dispense;COMPLETED
    A->>K: POST /v1/units  {type:"reporte", ...}
    A->>K: POST /v1/relations  {from: reporte_id, to: lectura_id, type: "generado_por"}
```

---

## 9. Qué cambia en el código Kotlin existente

La capa de datos (`BaseDatos.kt`) es el único archivo que necesita cambios para adoptar KernoDB. El resto de SmartPet (protocolo, UI, `Sesion.kt`, `Simulador.kt`) no se toca.

### Cambio mínimo viable

En lugar de llamar a `BaseDatos.guardarLectura()` y `registrarReporte()`, `Sesion.kt` haría una llamada HTTP al `kerno-server`:

```kotlin
// En procesarPanel(), donde hoy se llama a BaseDatos:
// ANTES:
withContext(Dispatchers.IO) {
    BaseDatos(context).use { db -> db.guardarLectura(msg.clave, valor) }
}

// DESPUÉS (con kerno-server en la red):
withContext(Dispatchers.IO) {
    val client = OkHttpClient()
    val body = """{"type":"lectura","payload":{"text":"{\"clave\":\"${msg.clave}\",\"valor\":$valor,\"origen\":\"${_origen.value.name}\"}"}}"""
        .toRequestBody("application/json".toMediaType())
    client.newCall(Request.Builder()
        .url("http://192.168.x.x:8080/v1/units")
        .post(body).build()).execute()
}
```

> [!TIP]
> Para el proyecto académico lo más simple es: mantener SQLite para usuarios y auth, y agregar KernoDB vía `kerno-server` solo para lecturas y reportes. Así se demuestra la integración sin reescribir todo.

---

## 10. Limitaciones conocidas

| Limitación | Detalle |
|---|---|
| Sin binding JVM/Kotlin | No existe SDK nativo para Android; se debe usar el servidor HTTP o Python |
| Durabilidad no verificada en Windows | El servidor levanta con advertencia; datos no garantizados ante corte de luz |
| Alpha 1.0.0-alpha.5 | La API puede cambiar entre alphas; formato de disco v1 está congelado pero API no |
| Un proceso por directorio | No pueden coexistir `kerno-server` y un script Python sobre el mismo `--db` |
| Sin cifrado de payload | Los datos en disco no están cifrados; hashes de contraseñas no deben migrarse |
| Búsqueda de texto desactivada por defecto | Hay que activarla por tipo con `set_fulltext("lectura", True)` antes de usar `search_text` |

---

## 11. Pasos para probar la integración (guía rápida)

```bash
# 1. Compilar kerno-server (requiere Rust 1.89+ y Linux/macOS para durabilidad verificada)
cd C:\Users\Tokyotech\Downloads\kernodb-main\kernodb-main
cargo build --release -p kerno-server

# 2. Levantar el servidor apuntando a un directorio nuevo
./target/release/kerno-server --db ./smartpet-db-prueba

# 3. Verificar que está vivo
curl http://127.0.0.1:8080/v1/health
# → {"status":"ok","version":"1.0.0-alpha.5"}

# 4. Enviar una lectura de prueba
curl -X POST http://127.0.0.1:8080/v1/units \
  -H "Content-Type: application/json" \
  -d '{"type":"lectura","payload":{"text":"{\"clave\":\"peso\",\"valor\":42.5,\"origen\":\"SIMULACION\"}"}}'

# 5. Listar las lecturas
curl "http://127.0.0.1:8080/v1/units?type=lectura&limit=10"
```

---

## 12. Referencias

| Documento | Ruta |
|---|---|
| README KernoDB | [kernodb-main/README.md](file:///C:/Users/Tokyotech/Downloads/kernodb-main/kernodb-main/README.md) |
| kerno-server API | [crates/kerno-server/README.md](file:///C:/Users/Tokyotech/Downloads/kernodb-main/kernodb-main/crates/kerno-server/README.md) |
| kerno-mcp (memoria IA) | [crates/kerno-mcp/README.md](file:///C:/Users/Tokyotech/Downloads/kernodb-main/kernodb-main/crates/kerno-mcp/README.md) |
| Python bindings | [bindings/python/README.md](file:///C:/Users/Tokyotech/Downloads/kernodb-main/kernodb-main/bindings/python/README.md) |
| Getting started Kerno | [docs/getting-started.md](file:///C:/Users/Tokyotech/Downloads/kernodb-main/kernodb-main/docs/getting-started.md) |
| BaseDatos.kt (SmartPet) | [datos/BaseDatos.kt](file:///D:/trabajos%20instituto/Smartpet-main/Smartpet/app/src/main/java/cl/inacap/smartpet/datos/BaseDatos.kt) |
| Sesion.kt (SmartPet) | [Sesion.kt](file:///D:/trabajos%20instituto/Smartpet-main/Smartpet/app/src/main/java/cl/inacap/smartpet/Sesion.kt) |
| Protocolo V3 | [docs/PROTOCOLO_SESION.md](file:///D:/trabajos%20instituto/Smartpet-main/Smartpet/docs/PROTOCOLO_SESION.md) |
| Firmware Hub ESP32 | [esp32_3_hub.ino](file:///D:/trabajos%20instituto/Smartpet-main/SmartPet%20esp32/firmware/esp32_3_hub/esp32_3_hub.ino) |
