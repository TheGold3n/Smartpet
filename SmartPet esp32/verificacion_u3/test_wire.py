"""Optional ESP32 TCP smoke test. --self-test checks public wire vectors only.
Never actuates: exchanges PING and receives real telemetry. Requires cryptography.
"""
import argparse,base64,getpass,hashlib,secrets,socket
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

def seal(text,key,iv=None):
    iv=iv or secrets.token_bytes(12)
    return base64.b64encode(iv+AESGCM(key).encrypt(iv,text.encode(),None)).decode()
def open_frame(text,key):
    data=base64.b64decode(text,validate=True)
    return AESGCM(key).decrypt(data[:12],data[12:],None).decode()
def self_test():
    salt=bytes(range(16));key=hashlib.pbkdf2_hmac('sha256',b'234567',salt,120000,32)
    assert key.hex()=='41dc365667d54ea9bea55ea6f42f148b3b2a33e41ed9464e8bc96de1f17792f9'
    frame=seal('CMD;pump;OFF',key,bytes(range(12)))
    assert open_frame(frame,key)=='CMD;pump;OFF'
    damaged=bytearray(base64.b64decode(frame));damaged[-1]^=1
    try: open_frame(base64.b64encode(damaged).decode(),key)
    except Exception: pass
    else: raise AssertionError('Modified tag accepted')
    print('PASS public PBKDF2/AES-GCM reference vectors (not a hardware result)')
def connect(host,pin):
    with socket.create_connection((host,5050),timeout=12) as sock:
        io=sock.makefile('rwb',buffering=0)
        def receive():
            line=io.readline(1406)
            if not line.endswith(b'\n') or len(line)>1405: raise ValueError('Oversized/truncated line')
            return line.rstrip(b'\r\n').decode()
        def send(text): io.write((seal(text,key)+'\n').encode())
        fields=receive().split(';')
        assert fields[:2]==['SALT','V3'] and len(fields)==3
        salt=base64.b64decode(fields[2],validate=True); assert len(salt)==16
        key=hashlib.pbkdf2_hmac('sha256',pin.encode(),salt,120000,32)
        own=secrets.token_hex(16);send(f'HELLO;observador;{own}')
        challenge=open_frame(receive(),key).split(';')
        assert challenge[:2]==['CHALLENGE',own] and len(challenge)==3
        send('AUTH;'+challenge[2]);assert open_frame(receive(),key)=='READY;observador'
        session=own+challenge[2];last=0
        for counter in range(1,9):
            send(f'V2;{session};C;{counter};PING;enlace;OK')
            text=open_frame(receive(),key)
            prefix,got,direction,sequence,body=text.split(';',4)
            assert (prefix,got,direction)==('V2',session,'S') and int(sequence)>last
            last=int(sequence); print(body)
        print('PASS read-only authenticated session; no actuator commands sent')
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--self-test',action='store_true');parser.add_argument('--host')
    args=parser.parse_args()
    if args.self_test:self_test()
    elif args.host:connect(args.host,getpass.getpass('Private read-only PIN: '))
    else:parser.error('Choose --self-test or --host IP')
