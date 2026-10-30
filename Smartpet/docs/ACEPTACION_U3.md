# SmartPet — aceptación de la Unidad 3

Fecha de preparación: 30-10-2026. Alcance autorizado: código y simulación, sin hardware conectado. Esta matriz **no es una aprobación de los 100 puntos**. El docente evalúa la demostración y la evidencia.

Se conserva Android como simulador para ensayos de software, pero la entrega U3 usa Android como panel y ESP32 como dispositivo IoT. Wi-Fi es el medio seleccionado de las alternativas de la guía. No es necesario afirmar que Bluetooth también fue probado.

## Lista de cotejo (100 puntos)

| ID | Puntos | Implementación/evidencia a revisar | Ensayo de aceptación | Estado físico |
|---|---:|---|---|---|
| 3.1.1.1 | 10 | AES-GCM, PBKDF2, handshake V3 y permisos en ambos extremos | Conectar panel y hub; capturar tráfico y comprobar ausencia de órdenes/PIN en claro; PIN incorrecto no autentica | PENDIENTE |
| 3.1.1.2 | 10 | Etiqueta GCM, sesión, dirección y contador | Alterar una trama y repetir otra válida; ninguna ejecuta de nuevo un actuador | PENDIENTE |
| 3.1.1.3 | 5 | Enlace inalámbrico y UART protegidos con AES-GCM; desafío del receptor y contador en UART | Alterar/repetir trama UART, reiniciar receptor y probar que una trama antigua no activa; revisar límites de entrada y custodia de claves | PENDIENTE |
| 3.1.2.4 | 10 | Orden CMD desde Android al hub y UART al actuador | Pulsar dispensar y registrar la orden en el receptor, ocultando secretos | PENDIENTE |
| 3.1.2.5 | 10 | Telemetría y ACK del ESP32 en Android | Cambiar sensor, observar lectura y recibir confirmación del actuador | PENDIENTE |
| 3.1.2.6 | 10 | Sensores físicos, servo, bomba e interbloqueos | Variar sensores; ordenar dosis; pesar resultado; activar/apagar bomba y probar agua baja | PENDIENTE |
| 3.1.3.7 | 10 | Hub envía lectura/ACK autenticados | Mostrar registro ESP32 y recepción Android con valores coincidentes | PENDIENTE |
| 3.1.3.8 | 10 | Hub recibe, valida y despacha orden | Mostrar recepción del comando, actuación y ACK correlacionados; observador no controla | PENDIENTE |
| 3.1.3.9 | 5 | Heartbeat, cierre por silencio y reconexión manual | Sesión de 15 minutos, 20 órdenes y 5 cortes/reconexiones; registrar fallos y tiempos | PENDIENTE |
| 3.1.4.10 | 10 | Matriz de riesgos y controles de seguridad IoT | Explicar control, amenaza, implementación, prueba y limitación; ejecutar pruebas negativas | PENDIENTE |
| 3.1.4.11 | 5 | Inventario y aviso de privacidad; almacenamiento local | Mostrar datos tratados, responsables de la demostración y mecanismo de eliminación; ocultar nombres/PIN en evidencias | PENDIENTE |
| 3.1.4.12 | 5 | Hashes con sal, protección de secretos locales y configuración privada ESP32 | Verificar que no existen contraseñas en claro ni secretos en el ZIP público; probar acceso inválido y solo lectura | PENDIENTE |

Los tamaños de muestra y 15 minutos son propuestas de ensayo del proyecto, no exigencias textuales de ISO ni un reemplazo de lo que indique el docente.

## Evidencia que debe producir la demostración

1. Identificar APK y firmware por hash SHA-256, modelos de ESP32/Android, conexiones, fecha, medio, distancia y obstáculos.
2. Video continuo que muestre Android y hardware: conexión, cambio de lectura, orden, actuación y confirmación. Un ACK de software no prueba movimiento, caudal ni masa dispensada.
3. Hoja de resultados: orden, valor solicitado, resultado medido, tiempo, fallo si existe y marca temporal del video. No mezclar relojes sin sincronización.
4. Pruebas negativas: PIN incorrecto, observador, manipulación, replay, sensor desconectado, desconexión UART y pérdida Wi-Fi. Comprobar que la bomba/servo quedan seguros.
5. Adjuntar sketches activos y configuración de ejemplo sin secretos a la tarea AAI. La guía exige cargar sketches; revisar plazo e indicaciones del docente.

## Registro final

| Fecha / versión / evaluador | Criterio | Resultado real | Evidencia y marca temporal | Aprobado por |
|---|---|---|---|---|
| Sin ejecutar | Todos | Pendiente de hardware | Sin adjuntar | — |

La evidencia del 22-10-2026 en `VERIFICACION_CONEXION_2026-10-22.md` corresponde a dos teléfonos y simulación de sensores/actuadores. Se conserva como evidencia de software U2; no debe renombrarse como ensayo ESP32 U3.
