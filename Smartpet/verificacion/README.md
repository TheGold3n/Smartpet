# Regresión de botones del panel

Esta prueba instrumentada utiliza la pantalla real de Compose y un enlace de prueba cuyos flujos cambian de desconectado a conectado/operador y luego a observador/desconectado. Verifica que los controles cambien de habilitación sin conceder permisos adicionales. Falló antes de la corrección y pasó después en el Samsung S22+ (Android 16).

Se usa un paquete separado `.verificacion` para no modificar cuentas ni historial de la app habitual. No añadir estas fuentes al source set normal: el script temporal lo configura junto con el sufijo aislado. Desde la carpeta `Smartpet/`, con Android SDK/JDK configurados:

```powershell
.\gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest --init-script verificacion/ui-check.init.gradle --no-configuration-cache
adb -s SERIAL install -r app/build/outputs/apk/debug/app-debug-0.3.2.apk
adb -s SERIAL install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb -s SERIAL shell am instrument -w -r -e class cl.inacap.smartpet.PanelPermisosReactivosTest cl.inacap.smartpet.verificacion.test/androidx.test.runner.AndroidJUnitRunner
```

El resultado exitoso es `OK (1 test)`; el código de salida de ADB no basta para afirmar que pasó. Al terminar se pueden retirar únicamente los paquetes temporales `cl.inacap.smartpet.verificacion.test` y `cl.inacap.smartpet.verificacion`. Volver a ejecutar `./gradlew.bat :app:assembleDebug` sin el init script para generar la APK habitual antes de distribuirla.
