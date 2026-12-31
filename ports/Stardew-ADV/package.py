from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
from struct import unpack_from,iter_unpack
from hashlib import file_digest
import tempfile,os,re
import install
from routes import areas

root=install.root
sd=root/'BinDeck'
dest=sd/'Games/SDV'
blank=b''.join(bytes(496)+b'GOLD-SDV-SAVE01'+bytes([i])for i in range(2))
if not (sd/install.save).exists():(sd/install.save).write_bytes(blank)
assert (sd/install.save).read_bytes()==blank
chapter=blank.replace(b'SAVE01',b'BOOK01')
if not (sd/install.chapter).exists():(sd/install.chapter).write_bytes(chapter)
assert (sd/install.chapter).read_bytes()==chapter
assert (dest/'talk.bin').stat().st_size==41*28*160
story=(dest/'story.bin').read_bytes()
magic,events,quests,letters=unpack_from('<4sHHH',story)
base=(512+40*(events+quests+letters)+511)//512*512
pages,tail=divmod(len(story)-base,192)
constants=(root/'events.inc').read_text('ascii')
assert magic==b'SDV2' and tail==0 and 0<events<=256 and 0<letters<=64
assert [int(re.search(key+r'=(\d+)',constants)[1]) for key in
        ('eventTotal','questTotal','letterTotal','pageBase','pageTotal')]==[events,quests,letters,base,pages]
for i in range(events+quests+letters):
    offset=512+i*40
    assert 0<unpack_from('<H',story,offset+(4 if i<events else 2))[0]<pages
    if i<events:assert story[offset+12]<82
for i in range(1,pages):
    nxt,alt,op,who,arg=unpack_from('<HHBBI',story,base+192*i)
    assert nxt<pages and alt<pages and op<=8 and (who<45 or who==255)
    if op==1:assert 1<arg<=10 and nxt+arg<=pages
print('Story',events,'entries',pages-1,'pages',quests,'quests',letters,'letters')
world=dest/'world.bin'
with world.open('rb') as f:
    spans=set()
    for pos,w,h,*_ in areas:
        f.seek(pos*512);grid=f.read(w*h*2)
        assert len(grid)==2*w*h<=28800
        n=max(v&8191 for v, in iter_unpack('<H',grid))+1
        spans.add((pos,pos+(len(grid)+511)//512+n))
    end=0
    for start,stop in sorted(spans):assert start==end;end=stop
    assert 512*end==world.stat().st_size
    print('World',len(spans),'banks')
for bank,entries in [('art',1024),('audio',64)]:
    path=dest/(bank+'.bin')
    with path.open('rb') as f:header=f.read(8*entries)
    blocks=[]
    for j in range(entries):
        pos,n=unpack_from('<II',header,8*j)
        if not pos:continue
        if bank=='art':
            w,h=unpack_from('<HH',header,8*j+4)
            assert 0<w<=240 and 0<h<=160 and w*h<=35072 and j<962
            n=w*h*2
        assert n>0
        blocks.append((pos,n))
    end=len(header)
    for pos,n in sorted(blocks):
        assert end<=pos<end+512
        end=pos+n
    assert end==path.stat().st_size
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
pack(install.archive,sd,install.order)
pack('Stardew-ADV-setup.zip',root,['README.md','SHA256.txt','install.py',install.archive])
kit=root.parent/'GoldDeck'
src=[p for p in root.iterdir()if p.suffix in ('.md','.py','.inc','.cpp')]
src+=[kit/'build.py',root.parent/'SideEffects/lcd.inc',*(kit/'board').glob('*')]
pack('Stardew-ADV-source.zip',root.parent,[p.relative_to(root.parent)for p in sorted(src)if p.is_file()])
with tempfile.TemporaryDirectory(dir=Path(os.environ['TEMP'])/'opencode') as tmp:
    install.card=Path(tmp);install.identify=lambda:None
    sentinels={'Games/SDV/mod.ini':b'mod','Games/PIZ/state.sav':b'progress','Firmware/BinDeck.bin':b'loader'}
    for p,v in sentinels.items():
        file=Path(tmp)/p;file.parent.mkdir(exist_ok=True,parents=True);file.write_bytes(v)
    install.install()
    save=Path(tmp)/install.save;save.write_bytes(b'farm'+blank[4:])
    storySave=Path(tmp)/install.chapter;storySave.write_bytes(b'leon'+chapter[4:])
    install.install()
    assert save.read_bytes()==b'farm'+blank[4:]
    assert storySave.read_bytes()==b'leon'+chapter[4:]
    previous=Path(os.environ['TEMP'])/'opencode/stardew/v1-setup.zip'
    if previous.exists():
        from io import BytesIO
        with ZipFile(previous) as outer,ZipFile(BytesIO(outer.read(install.archive))) as older:
            for path in install.v1:(install.card/path).write_bytes(older.read(path))
        install.install()
        for path,h in install.v1.items():assert install.digest((install.card/path).with_suffix('.V1'))==h
        assert save.read_bytes()==b'farm'+blank[4:] and storySave.read_bytes()==b'leon'+chapter[4:]
        print('Upgrade from v1 verified')
    fw=Path(tmp)/install.game;fw.write_bytes(b'custom')
    try:install.install()
    except SystemExit as error:assert 'Existing different file' in str(error)
    else:raise AssertionError('Modified firmware accepted')
    assert fw.read_bytes()==b'custom'
    for p,v in sentinels.items():assert (Path(tmp)/p).read_bytes()==v
print('Simulated install, saves, mod and existing firmware verified')
