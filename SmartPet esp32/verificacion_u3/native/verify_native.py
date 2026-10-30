"""Runs real C++ protocol header with Windows CNG adapters, then decrypts its frame with Python cryptography."""
from pathlib import Path
import subprocess,hashlib,base64
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
p=Path(__file__).resolve().parent
r=subprocess.run([str(p/'run.cmd')],capture_output=True,text=True,check=True)
wire=next(s[5:] for s in r.stdout.splitlines() if s.startswith('WIRE '))
raw=base64.b64decode(wire,validate=True)
key=hashlib.pbkdf2_hmac('sha256',b'234567',bytes(range(16)),120000,32)
assert AESGCM(key).decrypt(raw[:12],raw[12:],None)==b'V2;session;S;1;LECTURA;agua;100'
print('\n'.join(s for s in r.stdout.splitlines() if s.startswith('PASS ')))
print('PASS cross-provider AES-GCM Python -> native header and native header -> Python')
