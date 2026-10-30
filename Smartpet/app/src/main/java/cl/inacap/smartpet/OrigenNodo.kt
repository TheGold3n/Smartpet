package cl.inacap.smartpet

import cl.inacap.smartpet.enlace.Mensaje

/** Declaración del par autenticado; no certifica que los sensores estén calibrados. */
enum class OrigenNodo(val etiqueta: String) {
    DESCONOCIDO("Origen sin identificar"), REAL("Nodo ESP32 (origen declarado)"), SIMULACION("Simulación Android");
    val permiteRellenoSimulado get() = this == SIMULACION
    companion object {
        fun desde(mensaje: Mensaje): OrigenNodo = when {
            mensaje.tipo != "META" || mensaje.clave != "origen" -> DESCONOCIDO
            mensaje.valor == "ESP32" -> REAL
            mensaje.valor == "SIMULACION" -> SIMULACION
            else -> DESCONOCIDO
        }
    }
}
