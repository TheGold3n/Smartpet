package cl.inacap.smartpet.seguridad

import android.content.Context
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import java.security.KeyStore
import java.util.Base64
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

/** La clave no sale de Android Keystore. Un error nunca regenera ni degrada el secreto. */
object SecretosNodo {
    private const val ALIAS = "smartpet.pin.v1"
    @Synchronized
    fun obtener(context: Context, nombre: String, crear: () -> String): String {
        val prefs = context.getSharedPreferences("smartpet_prefs", Context.MODE_PRIVATE)
        val almacen = KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        val cifrado = prefs.getString("${nombre}_gcm", null)
        check(cifrado == null || almacen.containsAlias(ALIAS)) { "Clave del nodo no disponible; no se ha cambiado el PIN" }
        val clave = (almacen.getKey(ALIAS, null) as? SecretKey) ?: KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore").run {
            init(KeyGenParameterSpec.Builder(ALIAS, KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256).build())
            generateKey()
        }
        if (cifrado != null) {
            val datos = Base64.getDecoder().decode(cifrado)
            require(datos.size >= 28)
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(Cipher.DECRYPT_MODE, clave, GCMParameterSpec(128, datos.copyOfRange(0, 12)))
            val valor = String(cipher.doFinal(datos.copyOfRange(12, datos.size)), Charsets.UTF_8)
            require(valor.matches(Regex("[0-9]{6}")))
            if (prefs.contains(nombre)) check(prefs.edit().remove(nombre).commit()) { "No se pudo eliminar el PIN anterior" }
            return valor
        }
        val valor = prefs.getString(nombre, null) ?: crear()
        require(valor.matches(Regex("[0-9]{6}")))
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.ENCRYPT_MODE, clave)
        val datos = cipher.iv + cipher.doFinal(valor.toByteArray(Charsets.UTF_8))
        check(prefs.edit().putString("${nombre}_gcm", Base64.getEncoder().encodeToString(datos)).commit()) { "No se pudo guardar el PIN protegido" }
        check(prefs.edit().remove(nombre).commit()) { "No se pudo completar la migración del PIN" }
        return valor
    }
}
