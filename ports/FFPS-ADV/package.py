import install
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from
from hashlib import file_digest
import tempfile,os

root=install.root
sd=root/'BinDeck'
dest=sd/'Games/PIZ'
blank=b''.join(bytes(496)+b'GOLD-PIZ-SAVE01'+bytes([i])for i in range(2))
assert (sd/install.save).read_bytes()==blank
for bank,entries,expected in [('art',3200,2385+268),('audio',512,261),('subs',1024,228)]:
    path=dest/(bank+'.bin')
    with path.open('rb') as f:header=f.read(8*entries)
    blocks=[]
    for j in range(entries):
        pos,n=unpack_from('<II',header,8*j)
        if not pos:continue
        if bank=='art':
            w,h=unpack_from('<HH',header,8*j+4)
            assert 0<w<=240 and 0<h<=135
            n=w*h*2
        if bank=='subs':n*=164
        assert n>0
        blocks.append((pos,n))
    end=len(header)
    for pos,n in sorted(blocks):
        assert end<=pos<end+(1 if bank=='subs' else 512)
        end=pos+n
    assert end==path.stat().st_size and len(blocks)==expected
    print(bank,len(blocks),end)
def pack(name,base,paths):
    with ZipFile(root/name,'w',ZIP_DEFLATED,compresslevel=5) as z:
        for path in paths:z.write(base/path,path)
    with ZipFile(root/name) as z:
        for path in paths:
            with z.open(str(path).replace('\\','/')) as f:
                assert file_digest(f,'sha256').hexdigest()==install.digest(base/path)
    print(name,(root/name).stat().st_size,install.digest(root/name))
hashes={p:install.digest(sd/p)for p in install.order}
(root/'SHA256.txt').write_text(''.join(f'{v}  {k}\n' for k,v in hashes.items()),'ascii')
game='FFPS-Cardputer-ADV.zip'
pack(game,sd,install.order)
pack('FFPS-ADV-update.zip',sd,['Games/PIZ/art.bin',install.game])
pack('FFPS-ADV-setup.zip',root,['README.md','SHA256.txt','install.py',game])
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir()if p.suffix in ('.md','.py','.inc','.cpp','.json')]
src+=[kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')]
pack('FFPS-ADV-source.zip',root.parent,[p.relative_to(root.parent)for p in sorted(src)if p.is_file()])
with tempfile.TemporaryDirectory(dir=Path(os.environ['TEMP'])/'opencode') as tmp:
    install.card=Path(tmp);install.identify=lambda:None
    sentinels={'Games/PIZ/mod.ini':b'mod','Games/FNAF/NIGHT.SAV':b'progress','Firmware/BinDeck.bin':b'loader'}
    for p,v in sentinels.items():
        file=Path(tmp)/p;file.parent.mkdir(exist_ok=True,parents=True);file.write_bytes(v)
    with ZipFile(root/game) as z:
        install.install(z,hashes)
        save=Path(tmp)/install.save;save.write_bytes(b'week'+blank[4:])
        install.install(z,hashes)
        assert save.read_bytes()==b'week'+blank[4:]
        fw=Path(tmp)/install.game;fw.write_bytes(b'custom')
        try:install.install(z,hashes)
        except SystemExit as error:assert 'Existing different file' in str(error)
        else:raise AssertionError('Modified firmware accepted')
        assert fw.read_bytes()==b'custom'
        for p,v in sentinels.items():assert (Path(tmp)/p).read_bytes()==v
print('Simulated install, saves, mod and existing firmware verified')
