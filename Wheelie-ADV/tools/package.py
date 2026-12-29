"""Verify the paired release files and build two local, explicitly scoped archives."""
from pathlib import Path
import hashlib,re,struct,zipfile,zlib
from host import temp,rgb,Image,root

def digest(b):return hashlib.sha256(b).hexdigest()

def verify():
    data=(root/'Firmware/WC169.PAK').read_bytes()
    header=(root/'main/assets.h').read_text('utf8')
    assert data[:8]==b'WC169ADV' and f'packCRC=0x{zlib.crc32(data):08x}u' in header and f'packSize={len(data)};' in header
    records=re.findall(r'\{(\d+),(\d+),0x([a-f0-9]{8})u\}',header)
    assert len(records)>300
    for pos,n,crc in records:
        p=int(pos)
        assert p+int(n)<=len(data) and zlib.crc32(data[p:p+int(n)])==int(crc,16)
    blob=(root/'Firmware/WC-RAM.bin').read_bytes()
    assert blob[0]==233 and blob[12:14]==b'\t\0' and blob[23]==1 and b'WC RGB565' not in blob
    assert b'/sd/Firmware/WC169.PAK' in blob and hashlib.sha256(blob[:-32]).digest()==blob[-32:]
    entry=struct.unpack_from('<I',blob,4)[0]
    mem=[];i=24;xor=239;code=False
    for _ in range(blob[1]):
        a,size=struct.unpack_from('<II',blob,i);i+=8
        assert size and not (size|a)&3 and any(lo<=a<a+size<=hi for lo,hi in (
            (0x40374000,0x403cb700),(0x3fc88000,0x3fcdb700),(0x50000000,0x50002000),(0x600fe000,0x600fffe8)))
        print('segment',hex(a),hex(a+size))
        if 0x40374000<=a<0x403cb700:
            code|=a<=entry<a+size
            a-=0x6f0000
        assert not any(a<end and start<a+size for start,end in mem)
        mem.append((a,a+size))
        for b in blob[i:i+size]:xor^=b
        i+=size
    assert code and 33<=len(blob)-i<=48 and blob[-33]==xor
    print(len(records),'resource regions OK')
    for src in (root/'Firmware/WC-RAM.bin',root/'Firmware/WC169.PAK'):
        print(src.name,src.stat().st_size,digest(src.read_bytes()))

def preview():
    files='tracks garage paint tuned race free squat jump land braking lift trick scrape impact fall'.split()
    view=Image.new('RGB',(3*240+2*3,5*135+4*3),'#12151c')
    for i,name in enumerate(files):
        view.paste(rgb(temp/'wheelie-card'/(name+'.rgb')),(i%3*243,i//3*138))
    view.resize((view.width*2,view.height*2),Image.Resampling.NEAREST).save(root/'Preview.png')

def archive(label,files):
    dest=root.parent/f'Wheelie-ADV-{label}.zip'
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for p in sorted(files):z.write(p,p.relative_to(root))
    with zipfile.ZipFile(dest) as z:
        assert not z.testzip()
        for key in z.namelist():assert z.read(key)==(root/key).read_bytes()
    h=digest(dest.read_bytes())
    dest.with_suffix('.zip.sha256').write_text(f'{h}  {dest.name}\n','ascii')
    print(dest.name,dest.stat().st_size,h)

if __name__=='__main__':
    verify()
    preview()
    doc=[root/'README.md',root/'Preview.png']
    archive('BinDeck',doc+[root/'Firmware/WC169.PAK',root/'Firmware/WC-RAM.bin'])
    sources=[root/n for n in ('CMakeLists.txt','sdkconfig.defaults','build.ps1','catalog.json','dynamics.json')]
    sources.extend(p for p in (root/'main').glob('*') if p.suffix in ('.h','.cpp','.txt'))
    sources.extend(root/'tools'/n for n in ('unity.py','terrain.py','tracks.py','vehicles.py','dynamics.py','scene.py','pack.py','host.py','raster.c','package.py'))
    archive('source',doc+sources)
