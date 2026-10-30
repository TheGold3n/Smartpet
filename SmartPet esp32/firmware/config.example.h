#pragma once
// Copy to config.h locally. Never commit config.h or publish its contents.
// All values must be provisioned; placeholders intentionally prevent boot.
#define SMARTPET_AP_SSID "SmartPet_Station"
#define SMARTPET_AP_PASSWORD "CHANGE_ME"
#define SMARTPET_CONTROL_PIN "CHANGE_ME"
#define SMARTPET_READ_PIN "CHANGE_ME"
// Generate each independently: python -c "import secrets; print(secrets.token_hex(32))"
#define SMARTPET_SENSOR_KEY_HEX "CHANGE_ME"
#define SMARTPET_ACTUATOR_KEY_HEX "CHANGE_ME"

#define SMARTPET_DISPENSE_MS_PER_GRAM 40UL // Calibrate by weighing actual output.

#ifndef SMARTPET_ENABLE_RTC
#define SMARTPET_ENABLE_RTC 0 // Enable only after setting DS3231 time and calibrating dosage.
#endif
#define SMARTPET_RTC_HOUR 8
#define SMARTPET_RTC_MINUTE 30
#define SMARTPET_RTC_GRAMS 60
