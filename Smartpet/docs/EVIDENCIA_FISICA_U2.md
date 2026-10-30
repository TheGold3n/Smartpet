# Evidencia física y estabilidad — Formativa U2

Estado: **VERIFICACIÓN FÍSICA PARCIAL REALIZADA**. Ya hay capturas y videos del S22+ y el A52s, órdenes y telemetría por Wi-Fi, un corte y una reconexión. Ver [informe con límites y resultados](VERIFICACION_CONEXION_2026-10-22.md). Los ensayos de la tabla siguientes siguen siendo el plan completo pendiente; no se completaron todas sus muestras. Ningún número de este plan es un resultado. Los umbrales son propuestas académicas que deben acordarse antes de ejecutar; no son exigencias de ISO.

## Preparación y trazabilidad

- Instalar la misma APK nueva en dos teléfonos. Registrar versión, SHA-256 del APK, fecha, evaluador, modelos, versión Android, red/router o hotspot, banda y obstáculos. Wi-Fi y Bluetooth se evalúan por separado.
- Crear una cuenta operadora en cada teléfono para el ensayo; A será Nodo y B Panel. Conectar ambos a la misma LAN y vincular B con IP y PIN de control de A. No usar el servidor Python para esta demostración.
- Grabar ambos equipos juntos mostrando sus nombres/roles y estado Conectado, un cambio de nivel A→B y una orden B→A con confirmación. Tapar PIN, QR y credenciales en la evidencia compartida.
- Guardar evidencia local en `docs/evidencias/` y enlazarla aquí; no hay capturas ficticias ni videos de ejemplo. Para cada prueba registrar resultado observado y enlaces con marcas de tiempo. Si no se ejecuta, conservar PENDIENTE.

## Protocolo de medición reproducible

| Prueba | Método | Muestra propuesta | Criterio propuesto previo al ensayo | Estado |
| --- | --- | --- | --- | --- |
| Interconexión | Video de ambos teléfonos: conexión, telemetría y orden con ACK | Una sesión completa identificada | Ambos conectados; cambio recibido y ACK visible | PENDIENTE |
| Latencia de orden/ACK | Video continuo con reloj común: desde pulsación en B hasta confirmación visible en B. Es latencia de UI ida/vuelta, no latencia de red pura | 20 órdenes no superpuestas a 1, 5 y 10 m; registrar también timeouts | 20/20 confirmadas por distancia; máximo <= 3000 ms | PENDIENTE |
| Telemetría | Filmar ambos equipos en el mismo encuadre; diferencia entre cambio visible de slider en A y actualización en B | 10 cambios por distancia | Todos recibidos; máximo <= 3000 ms | PENDIENTE |
| Estabilidad | Sesión de 15 min, verificar lecturas cada 2 s y registrar cortes, congelamientos y órdenes sin respuesta | Una sesión por medio/distancia elegido | Cero cortes inesperados y cero órdenes sin respuesta | PENDIENTE |
| Distancia y obstáculos | Repetir las mediciones a 1, 5, 10 m o máximo alcanzable, registrar paredes y posición de router | Registrar cada condición, también fallos | Informar alcance observado solo en esas condiciones | PENDIENTE |
| Reconexión | Cortar Wi-Fi 10 s y restaurar; pulsar Reconectar con IP/PIN correctos. Cronometrar desde la pulsación hasta Conectado | 5 ciclos | 5/5 reconexiones manuales <= 10000 ms; botones bloqueados antes de autenticar | PENDIENTE |
| Fail-safe | Activar bomba simulada, provocar pérdida y filmar Nodo. Medir desde el corte hasta OFF | 5 ciclos | Actuadores OFF en los 5; máximo propuesto <= 10000 ms | PENDIENTE |
| Roles y PIN | PIN incorrecto, PIN de lectura con cuenta operadora y cuenta observadora; verificar botones y órdenes | Cada combinación | Ningún comando autorizado sin todas las condiciones | PENDIENTE |

No se promete reconexión automática: el panel tiene acción manual Reconectar. La pérdida silenciosa puede requerir el timeout del heartbeat. Los tiempos propuestos deben contrastarse con los videos, no deducirse del código.

## Registro de muestras

Crear una fila por intento. Registrar milisegundos a partir de los cuadros del video (diferencia de cuadros / FPS × 1000), con FPS y margen de resolución. No mezclar reloj de un teléfono con otro sin sincronización; preferir cámara externa que filme ambos. Para percentil 95 ordenar las muestras exitosas y tomar posición `ceil(0.95*n)`; informar fallos aparte y publicar también mínimo, promedio y máximo.

| Fecha / ID | Medio / distancia / obstáculos | Intento / acción | Inicio / fin en video | Tiempo ms | Resultado observado / timeout | Evidencia |
| --- | --- | --- | --- | --- | --- | --- |
| PENDIENTE | — | — | — | Sin medir | Sin ejecutar | Sin adjuntar |

## Cierre de la matriz

Solo cambiar P1–P14 del README a APROBADO al adjuntar evidencia individual y contrastar el resultado con su expectativa. Si falla, marcar FALLÓ y describir lo ocurrido; si no se ejecutó, PENDIENTE. Las pruebas JVM pueden referenciarse como evidencia automatizada parcial y nunca acreditan por sí solas dos teléfonos físicos, distancia, permisos de Android ni estabilidad inalámbrica.
