# Firmware U3 — integración segura Android/ESP32

Código activo: estos tres sketches y `common/SmartPetProtocol.h`. Wokwi conserva material histórico de consola y no sustituye esta integración Wi-Fi. ESP32 DevKit clásico (dos UART además de USB). No se ha conectado hardware en esta entrega; compilación y simulación no prueban cableado ni calibración.

## Preparación y secretos

1. Ejecutar `python provision.py` desde cualquier ubicación. Crea `firmware/config.h` privado con contraseña Wi-Fi aleatoria, PIN de control y lectura distintos y dos claves UART independientes. Nunca imprime secretos ni sobrescribe el archivo existente.
2. Revisar config.h localmente para conectar Android a `SmartPet_Station` con su contraseña. Usar IP mostrada por el hub (normalmente 192.168.4.1), puerto5050 y PIN correspondiente. No incluir config.h, binarios provisionados ni capturas de sus valores en entregas públicas. Regenerar exige recompilar y actualizar los tres nodos; preservar el mismo archivo en todos.
3. Calibrar `SMARTPET_DISPENSE_MS_PER_GRAM`, `SCALE_FACTOR` y `FLOW_FACTOR` con el dispositivo real. La dosificación por tiempo estima gramos; requiere pesaje real. Encender con plato vacío para tara. Un HX711 ausente genera SENSOR_FAULT: no se inventa un peso cero válido.

## Cableado UART (3,3 V, masa común)

| Nodo | RX | TX | Conectar |
|---|---|---|---|
| Hub UART1 |26|27|Sensor TX17→Hub RX26; Hub TX27→Sensor RX16|
| Hub UART2 |16|17|Actuador TX17→Hub RX16; Hub TX17→Actuador RX16|
| Sensor UART2 |16|17|Solo hub UART1|
| Actuador UART2 |16|17|Solo hub UART2|

No unir las salidas TX de los dos nodos. No alimentar servo/bomba desde GPIO: conservar fuente y etapa de potencia dimensionadas, masa común y estado seguro al arrancar. Sensores: IR GPIO5, flotador19, caudal23, HX711 DT4/SCK2. Actuadores: servo13, bomba12. El GPIO12 es pin de arranque del ESP32 clásico: verificar nivel y circuito físico antes del montaje.

## Contrato y límites

- Android V3: SALT pública16 bytes aleatorios por conexión; PBKDF2-HMAC-SHA256120000/256 bits; AES-GCM IV12/tag16; Base64(IV+cifrado+tag). Handshake HELLO/CHALLENGE/AUTH/READY y tramas V2 con sesión, dirección y contador creciente. No hay modo antiguo ni downgrade. Observador nunca ejecuta comandos.
- META;origen;ESP32 y META;agua;BINARIA identifican el origen. El flotador solo indica FULL/EMPTY, representado100/0 por compatibilidad de la app: no es un sensor porcentual. Peso numérico válido0..100g. Cada lote vuelve a enviar metadatos y estados reales del actuador.
- UART también usa AES-256-GCM con clave distinta por enlace. Cada receptor publica su desafío aleatorio de128 bits; solo acepta tramas autenticadas que incluyen su propio desafío y contador creciente. Cambia desafío localmente al caducar el enlace, no al recibir desafíos del par. Desafíos repetidos no permiten reejecutar órdenes aceptadas. La captura de tráfico UART queda cifrada. Un atacante activo aún puede bloquear el enlace; watchdog limita actuación.
- Comandos: dispense10..100g y capacidad100g, tolva con comida y lecturas vigentes; pumpON/OFF con interlock de agua; emergency_stop. refill_water es simulación Android y se rechaza en ESP32. Al vincular Android el hub solicita READ al nodo sensor; también recibe lecturas periódicas.
- El hub confirma únicamente ACK recibido del actuador, correlacionado mediante identificador aleatorio de solicitud. IN_PROGRESS no equivale a COMPLETED. La última confirmación significa maniobra ejecutada por software, no un sensor que certifique gramos o funcionamiento mecánico.
- Handshake10s, PING2s, conexión silenciosa8s; sensores/UART caducan5s. Actuador detiene ambos ante pérdida de heartbeat3s o control_ok=false; bomba máximo60s. Sobrelecturas/cifrados alterados/replay cierran o descartan sin actuar.
- El PIN de seis dígitos sigue siendo susceptible de búsqueda exhaustiva offline si alguien captura el enlace. No se declara seguridad de producción ni certificación ISO. Claves en flash requieren protección física; secure boot/flash encryption deben configurarse según el hardware antes de producción.

## RTC autónomo conservado (opcional)

`SMARTPET_ENABLE_RTC` vale0 por defecto hasta calibrar y ajustar explícitamente el DS3231 (SDA21/SCL22). Activar1 conserva dosificación autónoma desconectada en horario `SMARTPET_RTC_HOUR/MINUTE`, ración `SMARTPET_RTC_GRAMS`. No se ajusta automáticamente a fecha de compilación ni se ejecuta con RTC que perdió energía. Exige sensor vigente, tolva con comida, capacidad y actuador vigente. Registra día en NVS ANTES de enviar para impedir doble ración tras reinicio/ACK perdido; si falla registro no actúa. STOP manual inhibe el día; un fallo al persistir esa inhibición deshabilita RTC hasta reinicio. Una conexión nueva cancela actuación autónoma antes del handshake. Confirmación terminal o timeout cancela su autoridad de heartbeat. Probar físicamente el horario y la persistencia antes de habilitarlo.

## Compilación reproducible

Verificado con Arduino CLI, core `esp32:esp32@3.3.2`, FQBN `esp32:esp32:esp32`; bibliotecas ArduinoJson6.21.5, ESP32Servo3.2.1, HX711 Arduino Library0.7.5, RTClib2.1.4 y Adafruit BusIO1.17.4. Todas se descargaron al proyecto, sin cambiar instalaciones globales.

En Windows las rutas internas GCC excedían el límite usando el nombre completo del proyecto. Se usó una unidad temporal Q: apuntando al proyecto (sin mover archivos), configuración `verificacion_u3/toolchain/arduino-short.yaml`. Crear el mapeo solo si Q: no existe: `subst Q: "C:\Users\Tokyotech\Desktop\smartpet completo"`. Al terminar eliminar únicamente ese mapeo: `subst Q: /D` (no borra archivos). Comando de cada sketch:

```powershell
& 'Q:/SmartPet esp32/verificacion_u3/toolchain/cli/arduino-cli.exe' --config-file 'Q:/SmartPet esp32/verificacion_u3/toolchain/arduino-short.yaml' compile --fqbn esp32:esp32:esp32 --jobs 2 --build-path 'Q:/SmartPet esp32/verificacion_u3/build-hub' 'Q:/SmartPet esp32/firmware/esp32_3_hub'
```

Cambiar sketch y build-path para sensores/actuadores. Para comprobar rama RTC añadir `--build-property compiler.cpp.extra_flags=-DSMARTPET_ENABLE_RTC=1`. Conservar la estructura completa: .ino por sí solo no incluye common/config. Resultados exactos de la entrega en el informe U3; nunca inferir ejecución desde compilación.

Pruebas locales: `python ../verificacion_u3/test_wire.py --self-test` comprueba vector de referencia y detección de alteración; harness nativo en `../verificacion_u3/native/` ejecuta el encabezado real con adaptadores Windows. Opcional futuro `python ../verificacion_u3/test_wire.py --host IP` realiza handshake y recibe telemetría como observador; solicita PIN por entrada oculta y nunca actúa.
