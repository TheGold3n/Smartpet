# SmartPet TI3042 — integración U3

## Entrega U3 en preparación

La versión U3 adapta el panel Android y el firmware activo en `SmartPet esp32/firmware/` al protocolo seguro V3. Revisar el [plan](docs/PLAN_U3.md), la [lista de aceptación de los 12 criterios](Smartpet/docs/ACEPTACION_U3.md) y las [medidas de seguridad y privacidad](Smartpet/docs/SEGURIDAD_PRIVACIDAD_U3.md).

**Estado:** cambios de software y comprobaciones locales; las pruebas con ESP32, sensores y actuadores físicos siguen pendientes. No se declara 100/100 ni certificación ISO. Los resultados nuevos se registran en la [verificación U3](Smartpet/docs/VERIFICACION_U3.md).

Las carpetas `actualizacion_android*`, `restauracion_diseno*`, el servidor Python antiguo y los sketches de `wokwi/` conservan versiones históricas. No combinarlos con el Android actual para demostrar interoperabilidad V3. Usar los sketches de `firmware/` y su configuración privada al preparar la demostración integrada.

El contenido U2 que sigue documenta la versión anterior y sus resultados.

Repositorio combinado para reconstruir el proyecto SmartPet en Android Studio y revisar sus componentes IoT.

## Contenido

- `Smartpet/`: proyecto Android Studio (versión declarada en `app/build.gradle.kts`), Kotlin, Jetpack Compose y pruebas automatizadas. Ábrelo directamente en Android Studio para sincronizar Gradle y volver a generar la APK.
- `SmartPet esp32/`: firmware ESP32, proyectos Wokwi, documentación técnica, guía Android y materiales de evaluación de la Unidad 2. También conserva fuentes de actualizaciones anteriores para referencia.

Las dos carpetas se copiaron desde sus ubicaciones originales; esta estructura combinada es una copia para GitHub. No se incluyen APKs, ZIPs de respaldo, salidas de compilación, cachés Gradle ni configuración local como `local.properties`.

## Reconstruir Android

1. Descarga o clona este repositorio.
2. Abre la carpeta `Smartpet/` en Android Studio.
3. Deja que Android Studio sincronice Gradle y configura un dispositivo o emulador.
4. Compila la configuración `app` para generar una APK nueva.

## Alcance

La app Android activa conserva el nodo simulador y el panel entre celulares. U3 adapta el firmware ESP32 activo al panel por Wi-Fi; la ejecución en hardware sigue pendiente. El transporte Bluetooth conserva su alcance entre teléfonos y requiere prueba física separada. Wokwi y el servidor Python históricos mantienen contratos anteriores. Es un prototipo académico, no una certificación ISO ni una validación de actuadores físicos.


## Correcciones Formativa U2

- Sal aleatoria de 16 bytes por conexión, negociada con `SALT;V3` antes del handshake cifrado. Actualizar ambos teléfonos; sin compatibilidad con la sal fija anterior. El PIN de seis dígitos conserva riesgo de fuerza bruta offline.
- Botones de órdenes gobernados por `Sesion.puedeControlar` y estado pendiente.
- [Trazabilidad temática ISO y matriz con estados honestos](Smartpet/README.md#8-trazabilidad-temática-con-isoiec-274002022).
- [Explicación del protocolo y clave desde el PIN](Smartpet/docs/PROTOCOLO_SESION.md).
- [Plan y registro pendiente de mediciones físicas](Smartpet/docs/EVIDENCIA_FISICA_U2.md).
- Se retiraron `.codex-remote-attachments/` y `generate_files.py`, y se añadieron exclusiones para que no vuelvan a incorporarse. Esto no borra un historial remoto anterior.

La copia local entregada no contiene `.git`; estos cambios requieren publicación posterior en el repositorio si se desea actualizar GitHub. La evidencia física ya es parcial: ver el informe posterior; siguen pendientes alcance, Bluetooth y estabilidad prolongada. No se declara certificación ISO.

## Verificación posterior entre teléfonos

[Informe, capturas y videos reales del A52s nodo y S22+ operador](Smartpet/docs/VERIFICACION_CONEXION_2026-10-22.md). Se detectó y corrigió un fallo de reactividad de los botones, con regresión instrumentada y repetición de las acciones físicas.
