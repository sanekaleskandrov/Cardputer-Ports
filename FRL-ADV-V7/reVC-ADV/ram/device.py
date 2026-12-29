"""Use the S3 ROM loader; never issue a flash write or select an OTA partition."""
from pathlib import Path
import os,sys,hashlib,struct,subprocess,serial,io,zipfile,time
from serial.tools.list_ports import comports
project=Path(__file__).resolve().parents[1]
temp=Path(os.environ['TEMP'])/'opencode'
work=temp/'vc-deck'
esp=temp/'cardputer-esptool-570/esptool-windows-amd64/esptool.exe'
def board():
    if not any(d.device=='COM7' and d.vid==0x303a and d.pid==0x1001 and
               d.serial_number==os.environ['FRL_BOARD_ID'].upper() for d in comports()):
        raise RuntimeError('Expected Cardputer ADV on COM7')
def check(path):
    b=path.read_bytes()
    assert __debug__ and b[0]==233 and b[12:14]==b'\t\0' and b[23]==1 and hashlib.sha256(b[:-32]).digest()==b[-32:]
    n=24;xor=239;segments=[];start=struct.unpack_from('<I',b,4)[0]
    if path.name=='VC-RAM.bin':
        assert len(b)<=0x5c000 and len(b)%16==0 and b[1]==2 and start%4==0
        assert 0x40374000<=start<0x403cb700
    for _ in range(b[1]):
        a,size=struct.unpack_from('<II',b,n);n+=8
        assert not (a|size)&3 and size and any(lo<=a<a+size<=hi for lo,hi in
             [(0x40374000,0x403cb700),(0x3fc88000,0x3fcdb700),(0x50000000,0x50002000),(0x600fe000,0x600fffe8)])
        segments.append((a,a+size))
        for v in b[n:n+size]:xor^=v
        n+=size
    assert 33<=len(b)-n<=48 and b[-33]==xor and any(lo<=start<hi for lo,hi in segments)
    if path.name=='VC-RAM.bin':
        physical=sorted((lo-0x6f0000,hi-0x6f0000) if 0x40374000<=lo<0x403cb700 else (lo,hi) for lo,hi in segments)
        assert physical[0][1]<=physical[1][0]
    print(path.name,len(b),hex(start),hashlib.sha256(b).hexdigest(),flush=True)
    return b
def load(path):
    check(path);board()
    r=subprocess.run([esp,'--chip','esp32s3','--port','COM7','--no-stub','--after','no-reset','load-ram',path],capture_output=True,timeout=55)
    if r.returncode or os.environ['FRL_BOARD_ID'].lower().encode('ascii') not in r.stdout:raise RuntimeError((r.stdout[-700:],r.stderr[-500:]))
    print('RAM loaded',flush=True)
def port():
    board();p=serial.Serial(None,115200,write_timeout=4,timeout=1)
    p.dtr=p.rts=False;p.port='COM7';return p
