"""Install on the paired Cardputer. Back up recognized v1 banks before updating."""
import ctypes as w
from ctypes import wintypes as t
from hashlib import file_digest
from pathlib import Path
from zipfile import ZipFile
import os,shutil

root=Path(__file__).resolve().parent
card=Path('E:/')
save='Games/SDV/state.sav'
game='Firmware/STARDEW.bin'
chapter='Games/SDV/chapter.sav'
order=['Games/SDV/'+name+'.bin' for name in ('world','art','talk','audio','story')]+[save,chapter,game]
v1={'Games/SDV/world.bin':'9f57bc043f425fac947e19b0b01647999ae88bda5cc9c0f630ace4003cf1e0b1',
    'Games/SDV/art.bin':'e6902b8ba3eb055342e99c50e5fdd1eebd29dbfb8e8b4fde98826af5bf5a2c35',
    'Games/SDV/talk.bin':'023fd9b0e58686eec97676977de5f2593610333c47c484175e9598156ffa2ba4',
    game:'df1620e5b4631dbda812c365bb5ab56ee6dcc76ce493ebbccf48f889b4b62fc8'}
archive='Stardew-Cardputer-ADV.zip'

def check(ok,why):
    if not ok:raise SystemExit(why)

def identify():
    usb_serial = os.environ.get('CARDPUTER_USB_SERIAL', '').replace(':', '').upper()
    volume_serial = os.environ.get('CARDPUTER_VOLUME_SERIAL', '').replace('-', '').upper()
    check(len(usb_serial) == 12 and len(volume_serial) == 8 and
          all(c in '0123456789ABCDEF' for c in usb_serial + volume_serial),
          'Set CARDPUTER_USB_SERIAL and CARDPUTER_VOLUME_SERIAL for your card')
    k=w.windll.kernel32
    k.CreateFileW.restype=t.HANDLE
    h=k.CreateFileW(r'\\.\E:',0,3,None,3,0,None)
    check(h!=t.HANDLE(-1).value,'Cardputer not connected as E:')
    try:
        d=w.create_string_buffer(1024);n=t.DWORD();q=w.create_string_buffer(12)
        check(k.DeviceIoControl(t.HANDLE(h),0x2d1400,q,12,d,1024,w.byref(n),None),'Device identity unavailable')
        check(all(a in d.raw[:n.value] for a in (b'ESP32',b'BRUCE',usb_serial.encode('ascii'))),'Different device')
        check(31000000000<=shutil.disk_usage(card).total<=31266439168,'Unexpected volume size')
    finally:k.CloseHandle(t.HANDLE(h))
    v=w.create_unicode_buffer(256);fs=w.create_unicode_buffer(256);s=t.DWORD()
    check(k.GetVolumeInformationW('E:\\',v,256,w.byref(s),None,None,fs,256),'Volume unavailable')
    check((v.value,fs.value,s.value)==('CARDPUTER','FAT32',int(volume_serial, 16)) and
          (card/'Firmware/BinDeck.bin').is_file(),'Wrong card or missing BinDeck')

def digest(path):
    with path.open('rb') as f:return file_digest(f,'sha256').hexdigest()

def install():
    hashes={p:h for h,p in (s.split() for s in (root/'SHA256.txt').read_text().splitlines())}
    with ZipFile(root/archive) as z:
        check(z.namelist()==order and set(hashes)==set(order),'Unexpected archive layout')
        for path in order:
            with z.open(path) as f:check(file_digest(f,'sha256').hexdigest()==hashes[path],f'Bad file: {path}')
        identify()
        create=[];upgrade=[]
        for path in order:
            target=card/path
            if target.exists():
                if path in (save,chapter):
                    data=target.read_bytes()
                    tag=b'GOLD-SDV-SAVE01' if path==save else b'GOLD-SDV-BOOK01'
                    check(len(data)==1024 and all(data[i*512+496:i*512+512]==tag+bytes([i]) for i in range(2)),'Unknown save')
                    hashes[path]=digest(target)
                current=digest(target)
                if current==hashes[path]:continue
                check(current==v1.get(path),f'Existing different file: {target}')
                check(not target.with_suffix('.V1').exists(),f'Existing backup: {target}')
                upgrade.append(path)
            check(not target.with_suffix('.NEW').exists(),f'Existing temporary file: {target}')
            create.append(path)
        check(shutil.disk_usage(card).free>sum(z.getinfo(p).file_size for p in create)+524288,'Not enough space')
        for path in create:
            identify()
            target=card/path
            target.parent.mkdir(parents=True,exist_ok=True)
            tmp=target.with_suffix('.NEW')
            with tmp.open('xb') as f,z.open(path) as src:
                shutil.copyfileobj(src,f)
                f.flush();os.fsync(f.fileno())
            check(digest(tmp)==hashes[path],f'Bad copy: {tmp}')
        moved=[];installed=[]
        try:
            for path in create:
                identify()
                target=card/path
                if path in upgrade:
                    check(digest(target)==v1[path],f'File changed: {target}')
                    target.rename(target.with_suffix('.V1'));moved.append(path)
                check(not target.exists(),f'New file appeared: {target}')
                target.with_suffix('.NEW').rename(target);installed.append(path)
            check(all(digest(card/p)==hashes[p] for p in order),'Readback failed')
        except (OSError,SystemExit):
            identify()
            for path in reversed(installed):
                target=card/path
                if digest(target)==hashes[path]:target.rename(target.with_suffix('.NEW'))
            for path in moved:
                target=card/path
                if not target.exists():target.with_suffix('.V1').rename(target)
            raise

if __name__=='__main__':
    install()
    print('STARDEW ready. Eject E: in Windows before restarting Cardputer.')
