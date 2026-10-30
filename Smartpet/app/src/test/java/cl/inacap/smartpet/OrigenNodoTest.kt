package cl.inacap.smartpet

import cl.inacap.smartpet.enlace.Mensaje
import org.junit.Assert.*
import org.junit.Test

class OrigenNodoTest {
    @Test fun originRequiresExplicitKnownMetadata() {
        assertEquals(OrigenNodo.DESCONOCIDO, OrigenNodo.desde(Mensaje("LECTURA", "peso", "40")))
        assertEquals(OrigenNodo.DESCONOCIDO, OrigenNodo.desde(Mensaje("META", "origen", "otro")))
        assertEquals(OrigenNodo.REAL, OrigenNodo.desde(Mensaje("META", "origen", "ESP32")))
        assertEquals(OrigenNodo.SIMULACION, OrigenNodo.desde(Mensaje("META", "origen", "SIMULACION")))
        assertFalse(OrigenNodo.DESCONOCIDO.permiteRellenoSimulado)
        assertFalse(OrigenNodo.REAL.permiteRellenoSimulado)
        assertTrue(OrigenNodo.SIMULACION.permiteRellenoSimulado)
    }
}
