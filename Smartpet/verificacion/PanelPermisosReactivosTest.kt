package cl.inacap.smartpet

import androidx.compose.material3.MaterialTheme
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performScrollTo
import androidx.test.platform.app.InstrumentationRegistry
import cl.inacap.smartpet.datos.BaseDatos
import cl.inacap.smartpet.enlace.Enlace
import cl.inacap.smartpet.enlace.Mensaje
import cl.inacap.smartpet.ui.PantallaPanel
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import org.junit.Assert.*
import org.junit.Rule
import org.junit.Test

class PanelPermisosReactivosTest {
    @get:Rule val compose = createComposeRule()

    private class EnlacePrueba : Enlace {
        override val estado = MutableStateFlow("Conectando...")
        override val detalle = MutableStateFlow("")
        override val acceso = MutableStateFlow("")
        override val entrantes = MutableSharedFlow<Mensaje>(extraBufferCapacity=32)
        override suspend fun enviar(mensaje: Mensaje) { }
        override fun cerrar() { estado.value = "Desconectado" }
    }

    @Test fun controlsFollowConnectionAndNodePermission() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        check(context.packageName.endsWith(".verificacion")) { "Usar APK aislada .verificacion para conservar datos del usuario" }
        val enlace = EnlacePrueba()
        compose.runOnUiThread {
            Sesion.inicializar(context)
            BaseDatos(context).use { it.registrar("prueba_operador","SoloPruebas2026!") }
            assertTrue(Sesion.autenticar("prueba_operador","SoloPruebas2026!"))
            assertEquals("operador",Sesion.rol.value)
            Sesion.setEnlace(enlace)
        }
        try {
            compose.setContent { MaterialTheme { PantallaPanel({}, {}) } }
            val control = compose.onNodeWithText("Simular relleno de agua al 95 %")
            control.performScrollTo().assertIsNotEnabled()
            compose.runOnIdle {
                enlace.acceso.value = "operador"
                enlace.estado.value = "Conectado"
            }
            compose.waitForIdle()
            control.performScrollTo().assertIsEnabled()
            compose.runOnIdle { enlace.acceso.value = "observador" }
            compose.waitForIdle()
            control.assertIsNotEnabled()
            compose.runOnIdle { enlace.acceso.value = "operador" }
            compose.waitForIdle()
            control.assertIsEnabled()
            compose.runOnIdle { enlace.estado.value = "Desconectado" }
            compose.waitForIdle()
            control.assertIsNotEnabled()
        } finally { compose.runOnUiThread { Sesion.cerrarSesion() } }
    }
}
