"""Create private firmware/config.h once; never prints secrets or overwrites provisioned devices."""
from pathlib import Path
import secrets

path=Path(__file__).resolve().parent/'config.h'
if path.exists():
    raise SystemExit('config.h exists; preserve it. Remove explicitly only when reprovisioning all nodes.')
control=str(secrets.randbelow(900000)+100000)
read=control
while read==control:
    read=str(secrets.randbelow(900000)+100000)
values={
'SMARTPET_AP_SSID':'SmartPet_Station',
'SMARTPET_AP_PASSWORD':secrets.token_urlsafe(18),
'SMARTPET_CONTROL_PIN':control,
'SMARTPET_READ_PIN':read,
'SMARTPET_SENSOR_KEY_HEX':secrets.token_hex(32),
'SMARTPET_ACTUATOR_KEY_HEX':secrets.token_hex(32),
}
with path.open('x',encoding='utf-8') as out:
    out.write('#pragma once\n// PRIVATE: generated for this installation, do not publish.\n')
    for key,value in values.items(): out.write(f'#define {key} "{value}"\n')
    out.write('#define SMARTPET_DISPENSE_MS_PER_GRAM 40UL\n#ifndef SMARTPET_ENABLE_RTC\n#define SMARTPET_ENABLE_RTC 0\n#endif\n#define SMARTPET_RTC_HOUR 8\n#define SMARTPET_RTC_MINUTE 30\n#define SMARTPET_RTC_GRAMS 60\n')
print('Created private firmware/config.h. Read it locally to configure Android; never include in delivery.')
