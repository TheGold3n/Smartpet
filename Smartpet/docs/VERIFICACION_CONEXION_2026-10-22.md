# Verificación de conexión SmartPet — 22 de octubre de 2026

Se verificó el código local en `C:\Users\Tokyotech\Desktop\smartpet completo`. Se detectó y corrigió un fallo real de actualización de los botones del panel. La conexión física entre teléfonos y las acciones de la app se comprobaron después de instalar la APK corregida en ambos. No se publicó en GitHub.

## Pruebas físicas realizadas

Nodo: Samsung A52s SM-A528B, Android 14. Panel: Samsung S22+ SM-S906E, Android 16. Misma WLAN, comunicación TCP Wi-Fi directa entre sus IP locales. USB se usó para automatizar y observar; no se configuró un túnel USB para el enlace de SmartPet. El nodo simula sensores y actuadores; no había un dispensador físico conectado.

| Comprobación | Resultado observado | Estado |
| --- | --- | --- |
| Vinculación y permisos | Ambos conectados; S22+ con rol local y permiso del nodo de operador | VERIFICADO |
| Dispensado | Orden de 34 g desde S22+; alimento de 50.0 a 84.0 g en ambos | VERIFICADO |
| Telemetría de agua | Cambio en A52s y lectura idéntica de 66.1 % en S22+ | VERIFICADO |
| Bomba | Tres ciclos ON/OFF confirmados en ambos; una activación adicional para probar el corte | VERIFICADO |
| Pérdida real de Wi-Fi | Se desactivó Wi-Fi del S22+ con bomba simulada ON; A52s pasó a OFF y panel mostró Desconectado | VERIFICADO |
| Recuperación | Se restauró Wi-Fi y se pulsó Reconectar; volvió Conectado con permiso operador | VERIFICADO (1 ciclo) |
| Estado final | Wi-Fi restaurado, panel conectado, bomba apagada y dispensado terminado | VERIFICADO |

La sesión de acciones registrada duró aproximadamente 121.2 s. Esto no reemplaza un ensayo prolongado de estabilidad ni varias distancias.

## Evidencia y mediciones

- [Panel conectado y operador](evidencias/2026-10-22/01-panel-operador-conectado.png).
- [Dispensado confirmado en panel](evidencias/2026-10-22/02-dispensado-confirmado-panel.png) y [nodo](evidencias/2026-10-22/03-nodo-dispensado-confirmado.png).
- [Controles de agua](evidencias/2026-10-22/04-panel-controles-operador.png).
- [Nodo en estado seguro](evidencias/2026-10-22/06-nodo-fail-safe.png), [panel desconectado](evidencias/2026-10-22/07-panel-desconectado.png) y [panel reconectado](evidencias/2026-10-22/08-panel-reconectado.png).
- [Video del nodo, 121.2 s](evidencias/2026-10-22/smartpet-u2-nodo.mp4) y [video del panel, 122.1 s](evidencias/2026-10-22/smartpet-u2-panel.mp4). Son grabaciones reales separadas, no un video externo con ambos equipos en un solo encuadre. No se sincronizaron sus relojes para calcular latencia entre pantallas.
- [Registro de acciones y sondeos](evidencias/2026-10-22/mediciones.json).

El apagado de la bomba se observó dentro de 10.61 s del comando de corte. La reconexión se observó dentro de 3.93 s de pulsar Reconectar. Son **cotas observadas con automatización USB y lectura de jerarquía**, que incluyen el coste del sondeo, no tiempos exactos de red o actuación. Las 7 observaciones de respuesta de bomba tienen el mismo límite; no deben presentarse como RTT de Wi-Fi. Falta un ensayo específico de latencia con mayor resolución y muestra suficiente.

## Pruebas automatizadas y locales

- Suite del proyecto: **21 pruebas JVM, cero fallos, errores u omisiones**. `:app:testDebugUnitTest :app:assembleDebug :app:lintDebug --offline --console=plain` terminó BUILD SUCCESSFUL después de la corrección. Lint sin errores, con 23 advertencias.
- Seis pruebas adicionales de sockets TCP reales en esta misma PC: todas pasaron. Dos minutos de tráfico, 60/60 telemetrías y 60/60 órdenes/ACK, cero cortes. RTT sintético promedio **0.870 ms**, percentil 95 **1.244 ms**, máximo **2.622 ms**. Estos números son locales al PC y excluyen la UI Android. [Muestras](evidencias/2026-10-22/trafico.csv).
- Diez conexiones sucesivas, alternando control y lectura: 10/10; cinco intentos de comando de observador bloqueados. [Muestras](evidencias/2026-10-22/reconexiones.csv).
- Replay y alteración de AES-GCM: comandos repetidos/alterados no entregados y conexión cerrada.
- Par autenticado silencioso: cierre a los 8.008 s. Handshake incompleto: cierre a los 10.002 s y aceptación del siguiente panel.
- Una prueba instrumentada real de Compose en S22+: **falló antes y pasó después**. Comprueba habilitación al conectar/autorizar y bloqueo al retirar permiso o desconectar. Usa un transporte de prueba para aislar la reactividad de la UI; la prueba física anterior usa el enlace real.

## Fallo encontrado y corrección

El panel leía `Sesion.puedeControlar` para calcular un booleano que podía conservar el estado inicial deshabilitado: el getter no constituye por sí mismo una observación de estado de Compose. Se vinculó el cálculo a `remember(estado, acceso, rol, pendiente)` conservando la condición `Sesion.puedeControlar && !pendiente`. Se mantuvieron las comprobaciones de permisos del envío y del nodo.

Archivo cambiado: `Smartpet/app/src/main/java/cl/inacap/smartpet/ui/PantallaPanel.kt`. Se dejó una regresión reproducible en `Smartpet/verificacion/`, ejecutada en un paquete temporal distinto para no usar cuentas del usuario. Durante la primera prueba física el panel seguía en 50 g y los botones estaban deshabilitados pese a permisos correctos; tras corregirlo se observó el dispensado y los ciclos de bomba descritos arriba.

Por petición del usuario también se cambió exclusivamente el rol de la cuenta `Admin` del S22+ de observador a operador, con copia privada previa y verificación de integridad. Se comprobó que credenciales, lecturas y reportes existentes conservaron sus valores. No se añadió una función de promoción de cuentas al producto.

APK final: `SmartPet-U2-corregido-debug-0.3.2.apk`, SHA-256 `d1a82e9dd6d73b1dd609bc2f264adf2f42b810ef7d4f425fc2e278706dd3ed13`. El número de versión se conserva; este hash identifica la compilación con la corrección reactiva.

Se dejó el S22+ con una ración seleccionada de **10 g**, botón habilitado y sin enviar una nueva orden. Tras el ensayo quedaban 84 g en el plato: otra ración de 34 g excedería su capacidad de 100 g y por eso ese botón se deshabilita correctamente. [Panel listo para usar](evidencias/2026-10-22/09-panel-listo-para-usar.png).

## Pendientes

Bluetooth físico, distancia medida, obstáculos, estabilidad de 15 minutos o más, varias reconexiones físicas, latencia inalámbrica con resolución suficiente y hardware ESP32/actuadores reales. No se marca toda la matriz como aprobada. La sal aleatoria de sesión tampoco elimina la fuerza bruta offline del PIN corto. Esta verificación no declara certificación ISO.
