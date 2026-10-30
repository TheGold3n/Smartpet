# Seguridad y privacidad de SmartPet U3

Documento del prototipo académico, actualizado el 30-10-2026. No declara certificación ISO ni conformidad legal integral. Antes de distribuirlo a usuarios, los responsables deben identificar su entidad, contacto, finalidades y condiciones reales de operación.

## Datos y finalidades

| Dato | Finalidad | Ubicación / exposición |
|---|---|---|
| Alias de cuenta, rol, sal y hash de contraseña | Autenticación local y permisos | Base SQLite privada del Android; la contraseña no se almacena como texto |
| PIN de control/lectura y clave derivada | Vincular panel con nodo | Secreto local; clave de sesión en memoria. Nunca publicar QR/PIN en evidencia |
| IP local y estado del enlace | Conectividad LAN | Extremos de la conexión; una IP puede ser identificable según su contexto |
| Peso, nivel de agua y marcas temporales | Monitoreo e historial | Android y nodo. Pueden revelar rutinas si se vinculan a una persona |
| Capturas, videos y registros de evaluación | Demostrar criterios académicos | Solo copia seleccionada para el docente; revisar nombres, notificaciones y secretos antes de compartir |

No se necesita RUT, dirección, nombre real ni datos sensibles para esta demostración. Usar alias y datos de prueba. El diseño usa LAN directa; no se incorpora un servicio de nube ni analítica con este cambio. El sistema operativo y el router tienen su propia operación fuera del alcance de esta afirmación.

## Conservación, acceso y eliminación

- Las cuentas son locales por dispositivo. Operador controla y observador consulta; conocer una IP no concede control.
- La pantalla de conexión ofrece aviso de almacenamiento local y borrado del historial compartido por un operador, con confirmación y sin enlace activo. El borrado no se ejecuta automáticamente al actualizar ni elimina cuentas.
- Conservar la evidencia solo durante la evaluación y el plazo institucional de revisión aplicable; definir ese plazo antes de captar datos de otras personas. No inventar un plazo legal universal.
- No compartir la base SQLite, preferencias ni `config.h`. Los binarios ESP32 `.bin`/`.elf` compilados con configuración privada también pueden contener secretos: no adjuntarlos a entregas públicas. El historial del prototipo puede ser compartido entre cuentas del mismo teléfono: usar un equipo de laboratorio y no mezclar usuarios de hogares distintos.
- Para eliminar completamente datos locales: cerrar sesión y usar **Ajustes de Android → Aplicaciones → SmartPet → Almacenamiento → Borrar datos**. Es una acción irreversible del titular; hacerla únicamente cuando corresponda. Eliminar por separado copias de videos/informes y configuraciones privadas del PC.
- Borrar datos de Android no elimina firmware, secretos del ESP32 ni copias de evidencia. Reprovisionar o borrar la memoria de los ESP32 antes de cederlos.

## Riesgos y controles (orientación ISO)

| Amenaza | Control previsto | Evidencia necesaria / límite |
|---|---|---|
| Interceptar o alterar órdenes | AES-256-GCM autenticado | Comprobar ambos extremos; TCP por sí solo no cifra |
| Repetir órdenes capturadas | ID de sesión, dirección y contador creciente | Prueba negativa de replay en la sesión y entre conexiones |
| Interceptar/injectar UART entre placas | AES-GCM con clave independiente por enlace, desafío generado por receptor y contador | Probar reinicio/replay; custodiar claves y cableado. Desafíos UART públicos pueden usarse para denegación de servicio, no garantizan disponibilidad frente a acceso físico |
| Acceso sin permiso | Desafío/respuesta y PIN de lectura/control; validación en nodo | No confiar solo en botones deshabilitados |
| Robo del PIN por extracción local | Protección local de secretos y respaldos restringidos | Keystore no protege un teléfono desbloqueado bajo control del atacante; proteger pantalla y dispositivo |
| Fuerza bruta del PIN capturado | PBKDF2, sal aleatoria y red restringida | **Un PIN de seis dígitos sigue siendo atacable offline.** Rotar tras exposición; no prometer eliminación de este riesgo |
| Credenciales ESP32 publicadas | Configuración privada por instalación | El ejemplo no contiene secretos reales; flash/NVS sin endurecimiento sigue expuesta ante acceso físico |
| Pérdida Wi-Fi/UART o sensor obsoleto | Watchdog y parada segura | Medir tiempo real de actuación, no deducirlo solo del timeout del código |
| Datos de prueba confundidos con físicos | Origen explícito en app e historial | Metadatos describen el nodo; no acreditan que un sensor esté calibrado |
| Fuga en informe o ZIP | Minimización y revisión previa | No subir claves, PIN, bases ni notificaciones personales |

ISO/IEC 27400:2022 ofrece orientación de riesgos, principios y controles de seguridad y privacidad IoT. Esta matriz es trazabilidad temática; no sustituye revisión completa de la norma ni auditoría. Fuente: [ISO](https://www.iso.org/standard/44373.html).

## Marco chileno y alcance internacional

Al **30 de octubre de 2026**, corresponde considerar la Ley 19.628 vigente y la transición de la Ley 21.719, cuya entrada en vigor general está prevista para el **1 de diciembre de 2026**. Una demostración técnica no acredita por sí sola deberes de información, licitud del tratamiento ni atención de derechos de titulares. Fuentes oficiales: [Ley 19.628](https://www.bcn.cl/leychile/Navegar?dt=open&idLey=19628) y [Ley 21.719, disposiciones transitorias](https://www.bcn.cl/leychile/Navegar/imprimir?idNorma=1209272).

Para el ensayo usar datos propios o ficticios. Si se incorporan personas reales, documentar finalidad, habilitación legal, destinatarios, conservación y cómo ejercer derechos, según el contexto aplicable. La referencia ISO es técnica y no equivale a una ley. No se declara cumplimiento del RGPD u otra legislación extranjera sin evaluar su ámbito territorial y las operaciones efectivas.
