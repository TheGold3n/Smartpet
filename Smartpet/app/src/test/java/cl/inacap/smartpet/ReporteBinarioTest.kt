package cl.inacap.smartpet

import cl.inacap.smartpet.datos.ReporteConsumo
import org.junit.Assert.*
import org.junit.Test

class ReporteBinarioTest {
    @Test fun binaryHistoryUsesExplicitStoredModeAndNeverInfersFromZeroOrHundred() {
        val binary = ReporteConsumo(1, 0, "agua", 100.0, 0.0, "Flotador binario: cambio de estado · ESP32")
        assertTrue(binary.aguaBinaria)
        assertEquals("Pasó de nivel suficiente a nivel bajo", binary.transicionBinaria)
        assertFalse(binary.copy(detalle = "Nivel disminuido · Origen sin verificar").aguaBinaria)
        assertFalse(binary.copy(tipo = "comida").aguaBinaria)
        assertEquals("Pasó de nivel bajo a nivel suficiente", binary.copy(valorAnterior = 0.0, valorNuevo = 100.0).transicionBinaria)
    }
}
