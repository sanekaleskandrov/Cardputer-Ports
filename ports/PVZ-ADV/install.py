"""Install on the paired Cardputer; only upgrade verified v1 files."""
import os
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile
from ctypes import wintypes as t
import ctypes as w
import shutil

root=Path(__file__).resolve().parent
card=Path('E:/')
save='Games/PVZ/LAWN.SAV'
game='Firmware/PVZ.bin'
order=['Games/PVZ/'+name for name in ('LAWNS.BIN','SPRITES.BIN','MOTION.BIN','AUDIO.PCM')]+[save,game]
legacy={
    'Games/PVZ/SPRITES.BIN':'6bfddc807bfd1cc2716e15594d26a85a1d7f1198f935bdf513a7a6703c29f297',
    'Games/PVZ/LAWNS.BIN':'be727a7a69d590987381193a6f1e43537194357a46445af9eeda7830a277294b',
    'Games/PVZ/MOTION.BIN':'b35ce3346a132229f25f9543b0381bcdf5e83bd754e6e67c735f240fd7a2d6cb',
    game:'e35bcfb2d80e35d7d4949e3702c3136f8131bdb7857a91a2ffe0f2e00813adb2',
}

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
    return sha256(path.read_bytes()).hexdigest()

def install(z,hashes):
    hashes=hashes.copy()
    check(set(z.namelist())==set(hashes)==set(order),'Unexpected archive layout')
    for path in order:
        check(sha256(z.read(path)).hexdigest()==hashes[path],f'Bad file: {path}')
    identify()
    create=[];replace=set()
    for path in order:
        target=card/path
        if target.exists():
            if path==save:
                data=target.read_bytes()
                check(len(data)==66560 and all(data[off:off+8]==b'PVZADV01' for off in (0,33280)),'Unknown save')
                hashes[path]=sha256(data).hexdigest()
            actual=digest(target)
            if actual==hashes[path]:continue
            check(actual==legacy.get(path),f'Existing different file: {target}')
            replace.add(path)
        check(not target.with_suffix('.NEW').exists(),f'Existing temporary file: {target}')
        create.append(path)
    check(shutil.disk_usage(card).free>sum(z.getinfo(p).file_size for p in create)+524288,'Not enough space')
    if replace:
        # Backups stay off the card so BinDeck never lists the previous binary.
        backups=root/'backup-v1'
        for path in [*sorted(replace),save]:
            if not (card/path).exists():continue
            identify()
            dst=backups/path
            if not dst.exists():
                dst.parent.mkdir(parents=True,exist_ok=True)
                with dst.open('xb') as f:f.write((card/path).read_bytes())
            check(digest(dst)==(hashes[path] if path==save else legacy[path]),f'Backup mismatch: {path}')
    for path in create:
        identify()
        target=card/path
        target.parent.mkdir(parents=True,exist_ok=True)
        tmp=target.with_suffix('.NEW')
        with tmp.open('xb') as f:
            data=z.read(path)
            check(f.write(data)==len(data),'Short write')
            f.flush();os.fsync(f.fileno())
        check(digest(tmp)==hashes[path],f'Bad copy: {tmp}')
    for path in create:
        identify()
        target=card/path;tmp=target.with_suffix('.NEW')
        if path in replace:
            check(digest(target)==legacy[path],f'File changed during update: {path}')
            tmp.replace(target)
        else:tmp.rename(target)
        check(digest(target)==hashes[path],f'Verification failed: {path}')
        print('Verified',path,flush=True)
    check(all(digest(card/p)==hashes[p] for p in order),'Readback failed')
    print('PVZ ready. Eject E: in Windows before restarting Cardputer.')

if __name__=='__main__':
    with ZipFile(root/'PVZ-Cardputer-ADV.zip') as archive:
        install(archive,{p:h for h,p in (s.split() for s in (root/'SHA256.txt').read_text().splitlines())})
