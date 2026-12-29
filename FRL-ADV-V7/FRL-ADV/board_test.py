"""Use the verified device and RAM loader from reVC-ADV. No flash commands."""
from pathlib import Path
import sys,struct,io,time,zipfile,zlib,subprocess
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parent/'reVC-ADV/ram'))
sys.path.insert(0,str(root.parent/'reVC-ADV/sd-transfer'))
from device import port,load,check,temp
from send import request,send

def available():
    # Don't reset a Cardputer while another project is accessing the board.
    cmd="""Get-CimInstance Win32_Process | Where-Object {
        $_.Name -match 'python|esptool' -and $_.CommandLine -match 'COM7|gd-card-copy|device.py|checkflash.py'
    } | Select-Object Name,ProcessId"""
    if subprocess.check_output(['powershell','-NoProfile','-Command',cmd]).strip():
        raise RuntimeError('Another device utility is running')
    with port():pass

def copy(pack_only=False):
    path=(temp/'frl-test' if pack_only else root/'Firmware')/'FRL-RAM.bin'
    data=check(path)
    helper=temp/'frl-copy-ram/build/vc_copy.bin'
    raw=helper.read_bytes()
    assert b'/sd/Firmware/FRL-RAM.bin' in raw and b'/sd/Firmware/FRL217.PAK' in raw and b'/sd/Games/' not in raw
    available()
    load(helper)
    with port() as p,zipfile.ZipFile(io.BytesIO(),'w') as archive:
        assert request(p,b'?',12)=='HELLO 16384'
        try:
            for idx,file in [(1,path.with_name('FRL217.PAK'))]+([] if pack_only else [(0,path)]):
                blob=file.read_bytes() if idx else data
                archive.writestr(file.name,blob)
                send(p,archive,idx,file.name)
                assert request(p,b'B'+struct.pack('<III',idx,len(blob),zlib.crc32(blob)),90)==f'EXISTS {idx}'
            print('SD readback OK')
        finally:
            assert request(p,b'Q',12)=='BYE 0'

def line(p,prefix,timeout=10):
    if p.timeout!=1:p.timeout=1
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        msg=p.readline().strip()
        if msg==b'FRL RGB565' and prefix!=msg:
            p.timeout=4
            p.read(64800)
            p.timeout=1
            continue
        if msg and len(msg)<100:print(msg,flush=True)
        if msg.startswith(prefix):return msg
    raise IOError(prefix)

def capture(p,name,prefix=b''):
    p.timeout=1
    for _ in range(3):
        p.write(prefix+b'!\n')
        try:line(p,b'FRL RGB565',2);break
        except IOError:pass
    else:raise IOError('No RGB565 header')
    p.timeout=6
    data=p.read(64800)
    assert len(data)==64800
    if name=='link':
        cyan=(104>>3)*2048+(236>>2)*32+(230>>3)
        assert sum(struct.unpack_from('<H',data,2*(240*y+x))[0]==cyan
                   for y in range(4,11) for x in range(4,15))>=15,'P2 indicator missing'
    # Drain the first OUT packet after a full-frame transfer before injecting input.
    p.write(b'\n')
    time.sleep(.19)
    sys.path.insert(0,str(temp/'frl-tools'))
    from PIL import Image
    im=Image.frombytes('RGB',(240,135),data,'raw','BGR;16')
    out=root/'device'
    out.mkdir(exist_ok=True)
    im.resize((480,270),Image.Resampling.NEAREST).save(out/(name+'.png'))
    print(name,hex(zlib.crc32(data)),flush=True)
    if name in ('start','home','settings','garage'):
        ref=(temp/('frl-build/'+name+'.rgb')).read_bytes()
        assert len(ref)==len(data)
        diff=[i for i in range(0,len(data),2) if data[i:i+2]!=ref[i:i+2]]
        print('Host vs device: different pixels',len(diff),'of 32400')

def run():
    available()
    load(temp/'frl-launch/BinDeck.bin')
    with port() as p:
        for i in range(100):
            try:entry=line(p,b'BD LIST ',4)
            except IOError:
                p.write(b'?')
                entry=line(p,b'BD LIST ')
            if entry.upper().endswith(b' RAM FRL-RAM.BIN'):break
            assert b' RAM ' in entry
            p.write(b'S')
        else:raise ValueError('FRL-RAM.bin missing')
        # A first USB OUT packet immediately after the ROM handoff may be
        # dropped. Re-read state before ever sending another Enter.
        for _ in range(3):
            p.timeout=2
            p.write(b'E')
            msg=p.readline().strip()
            if not msg:
                p.write(b'?')
                msg=p.readline().strip()
            print(msg,flush=True)
            assert msg.upper().endswith(b' RAM FRL-RAM.BIN')
            if msg.startswith(b'BD INFO '):break
            assert msg.startswith(b'BD LIST ')
        else:raise IOError('BinDeck input unavailable')
        p.timeout=1
        p.write(b'E')
        line(p,b'BD VERIFIED SHA256 / RUN',30)
        line(p,b'FRL 3D READY')
        p.write(b'?\n')
        line(p,b'FRL 3D ')
        if 'return' in sys.argv:
            p.write(b'\x1b\n')
            line(p,b'BD LIST ',12)
            print('Returned to BinDeck')
            return
        capture(p,'home')
        p.timeout=1
        p.read(1)
        p.write(b'?\n')
        line(p,b'FRL 3D ')

def diagnostic():
    available()
    load(temp/'frl-test/FRL-RAM.bin')
    with port() as p:
        try:line(p,b'FRL 3D READY',4)
        except IOError:pass
    if 'link' in sys.argv:
        with port() as p:
            tap=testKeys(p)
            tap('E',3);tap('U',3);tap('U',3);tap('E',4);tap('E',7)
            checkLink(p)
    elif 'benchmark' in sys.argv:
        benchmark()
    elif 'steering' in sys.argv:
        steering()
    elif 'hills' in sys.argv:
        hills()
    elif 'power' in sys.argv:
        power()
    else:session()

def ready(p):
    for _ in range(5):
        p.write(b'Z\n')
        try:ack=line(p,b'ACK Z',2)
        except IOError:continue
        assert ack==b'ACK Z 0 00 0 0 0 0',ack
        return
    raise IOError('FRL not responding')

def testKeys(p):
    ready(p)
    seq=0
    def tap(ch,page):
        nonlocal seq
        for _ in range(4):
            p.write(ch.encode()+b'\n')
            try:ack=line(p,b'ACK '+ch.encode(),3)
            except IOError:
                p.write(b'Z\n')
                ack=line(p,b'ACK Z',4)
                if int(ack.split()[-2])==seq:continue
            seq=(seq+1)%10
            assert int(ack.split()[-2])==seq and int(ack.split()[2])==page,ack
            time.sleep(.32)
            return
        raise IOError(ch)
    return tap

def benchmark():
    # '?' returns the average frame time since the last query (up to 60
    # frames). Keep SD loads and screenshot transfers out of each sample.
    with port() as p:
        tap=testKeys(p)
        tap('E',3);tap('E',4)
        for name,steps in [('Drift Park B',0),('Ebisu Minami',4),('GunSai Full',10)]:
            for _ in range(steps):tap('D',4)
            tap('E',7)
            samples=[]
            for run in range(3):
                tap('R',7)
                tap('A',7)
                for delay in (0,2.4):
                    if delay:time.sleep(delay)
                    p.write(b'?\n')
                    ms=int(line(p,b'FRL 3D ',4).split()[2])
                samples.append(ms)
                tap('X',7)
            print(name,samples,'median',sorted(samples)[1],'ms/frame',flush=True)
            tap('B',4)

def hills():
    with port() as p:
        tap=testKeys(p)
        tap('N',0);tap('E',1);tap('E',1);tap('T',1);tap('T',1)
        tap('H',1)
        tap('E',1)
        time.sleep(.65)
        capture(p,'wheel')
        tap('P',3);tap('E',4)
        for i in range(4):tap('D',4)
        capture(p,'tracks')
        tap('E',7);capture(p,'minami')
        tap('A',7)
        time.sleep(2.6)
        p.write(b'?\n');line(p,b'FRL 3D ',5)
        capture(p,'descent');tap('X',7)
        tap('B',4)
        for i in range(10):tap('D',4)
        tap('E',7);capture(p,'gunsai')
        tap('A',7)
        time.sleep(2.1)
        capture(p,'gunsai_drive');tap('X',7)
        p.write(b'?\n');line(p,b'FRL 3D ',5)

def steering():
    with port() as p:
        tap=testKeys(p)
        tap('N',0)
        for ch in 'EETTHE':tap(ch,1)
        time.sleep(.65)
        for i in range(1,33):
            if i>1:tap('D',1)
            if i in (1,7,11,16,17,26,27,28,29,30,31,32):
                capture(p,'steering%02d'%i)

def power():
    with port() as p:
        tap=testKeys(p)
        capture(p,'home')
        tap('N',0);tap('N',0);tap('E',2);tap('D',2);tap('B',0)
        tap('E',3)
        tap('E',4)
        tap('E',7)
        capture(p,'start')
        tap('A',7)
        time.sleep(3.12)
        tap('G',7)
        time.sleep(.84)
        capture(p,'power')
        tap('X',7)
        tap('P',7)
        capture(p,'power_score')

def session():
    available()
    for attempt in range(6):
        with port() as p:
            p.timeout=1
            p.write(b'Z\n')
            try:state=line(p,b'ACK Z',4)
            except IOError:continue
            assert state==b'ACK Z 0 00 0 0 0 0',state
            break
    else:raise IOError('FRL not responding')
    with port() as p:
        serial=0
        def tap(ch,expected,tuning=0):
            nonlocal serial
            if p.timeout!=1:p.timeout=1
            page,row,trigger,view=expected.split()
            serial=(serial+1)%10
            expected=f'{page} {int(row):02} {trigger} {view} {serial} {tuning}'
            for _ in range(3):
                p.write(ch.encode()+b'\n')
                try:r=line(p,b'ACK '+ch.encode(),4);break
                except IOError:
                    for _ in range(3):
                        p.write(b'Z\n')
                        try:r=line(p,b'ACK Z',3);break
                        except IOError:continue
                    else:raise IOError('state unknown')
                    if int(r.split()[-2])==serial:break
                    assert int(r.split()[-2])==(serial-1)%10,r
            else:raise IOError(ch)
            assert r[6:]==expected.encode(),r
            time.sleep(.28)
        capture(p,'home')
        tap('O','0 0 0 0')
        tap('X','0 0 0 0')
        capture(p,'orbit')
        tap('N','0 1 0 0')
        tap('E','1 0 0 0')
        capture(p,'garage')
        tap('E','1 4 0 0',1)
        time.sleep(.65)
        capture(p,'points')
        tap('H','1 5 0 0',1)
        capture(p,'focus')
        tap('E','1 5 0 0',2)
        tap('D','1 5 0 0',2)
        capture(p,'edit')
        tap('B','1 5 0 0',1)
        tap('T','1 27 0 0',1)
        tap('T','1 39 0 0',1)
        capture(p,'interior')
        tap('T','1 48 0 0',1)
        capture(p,'motor')
        tap('B','1 0 0 0')
        tap('L','1 59 0 0',3)
        tap('P','1 59 0 0',3)
        capture(p,'preset')
        for ch in 'HHHHNLNDD':
            tap(ch,'1 59 0 0',3)
        capture(p,'layers')
        tap('E','1 59 0 0',1)
        tap('B','1 0 0 0')
        tap('O','1 0 0 0')
        tap('X','1 0 0 0')
        capture(p,'room')
        tap('B','0 0 0 0')
        tap('N','0 1 0 0')
        tap('N','0 2 0 0')
        tap('E','2 0 0 0')
        tap('D','2 0 1 0')
        capture(p,'settings')
        tap('U','2 5 1 0')
        tap('E','2 5 1 0')
        capture(p,'english')
        tap('E','2 5 1 0')
        tap('U','2 4 1 0')
        tap('E','2 4 1 0')
        tap('I','2 4 1 0')
        tap('I','2 4 1 0')
        tap('R','2 4 1 0')
        capture(p,'gyro')
        tap('B','0 0 1 0')
        tap('E','3 0 1 0')
        tap('E','4 0 1 0')
        tap('E','7 0 1 0')
        capture(p,'start')
        tap('O','7 0 1 0')
        time.sleep(.5)
        capture(p,'vinylrace')
        tap('X','7 0 1 0')
        tap('R','7 0 1 0')
        tap('A','7 0 1 0')
        time.sleep(3.12)
        p.write(b'?\n')
        line(p,b'FRL 3D ',3)
        tap('G','7 0 1 0')
        # G holds G0 and left, no Space. Let the rear axle break traction.
        time.sleep(.83)
        capture(p,'steer')
        tap('X','7 0 1 0')
        tap('V','7 0 1 1')
        tap('P','7 0 1 1')
        capture(p,'pause')
        tap('B','4 0 1 1')
        tap('B','3 0 1 1')
        tap('B','0 0 1 1')
        tap('E','3 0 1 1')
        tap('U','3 0 1 1')
        tap('U','3 0 1 1')
        tap('E','4 0 1 1')
        tap('E','7 0 1 1')
        checkLink(p)

def checkLink(p):
    packet=line(p,b'~',4)
    assert len(packet)==17
    raw=bytearray.fromhex(''.join(f'{i-97:x}' for i in packet[1:]))
    x,z,angle,course,crc=struct.unpack('<hhhBB',raw)
    assert course==1 and not __import__('functools').reduce(int.__xor__,raw)
    print('Cardputer sent',x/200,z/200,angle/10000,course)
    struct.pack_into('<h',raw,0,x-1250)
    raw[7]=__import__('functools').reduce(int.__xor__,raw[:7])
    msg=b'~'+bytes(int(c,16)+97 for c in raw.hex())
    # Capture the same frame that receives the pose, before the 0.9 s timeout.
    capture(p,'link',msg)

if __name__=='__main__':
    assert __debug__
    {'copy':copy,'pack':lambda:copy(True),'run':run,'test':diagnostic,'session':session}[sys.argv[1]]()
