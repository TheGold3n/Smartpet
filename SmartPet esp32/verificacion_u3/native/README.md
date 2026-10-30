# Native verification of the production protocol header

Run from project root:

```powershell
python 'SmartPet esp32/verificacion_u3/native/verify_native.py'
```

Prerequisites: Python with the already installed `cryptography` package; MSVC Build Tools at the path in `run.cmd`; Windows SDK. No external installation is performed by the test. Adapt only the compiler setup path if using another MSVC installation.

The executable includes the actual `firmware/common/SmartPetProtocol.h`. The Arduino `String`/`Stream`/clock layer is simulated. The mbedtls call surface is adapted to Windows CNG for native execution; this **does not execute Espressif mbedtls**, ESP32 random-number hardware or UART electronics. Actual firmware compilation is a separate check.

Checks: PBKDF2-SHA256/120000 known vector; independent AES-GCM interoperability with Python cryptography both ways; authentication rejects alteration and undersized frames; counter bounds; actual SecureUart exchange, reflection/replay rejection, expiration/challenge rotation and bounded input.

This is software verification, not physical integration evidence, radio stability, sensor calibration, electrical validation or ISO certification.
