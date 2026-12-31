"""Package only generated runtime files and a separate, rebuildable source snapshot."""
import hashlib,zipfile,struct,sys
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parent
release=Path(sys.argv[1]) if len(sys.argv)>1 else root
release.mkdir(parents=True,exist_ok=True)
deck=root/'BinDeck'
game=deck/'Games/SA2'
def preview(output,names,columns,crop,size):
    sheet=Image.new('RGB',(size[0]*columns,size[1]*(len(names)//columns)))
    for i,name in enumerate(names):
        with Image.open(root/(name+'.png')) as im:
            frame=im.crop(crop) if crop else im
            sheet.paste(frame.resize(size,Image.Resampling.NEAREST),((i%columns)*size[0],(i//columns)*size[1]))
    sheet.save(root/(output+'.png'))
preview('timecycle',['dawn','noon','sunset','midnight'],2,None,(480,270))
preview('bodywork',['car-intact','car-damage','respray'],3,(171,145,549,355),(378,210))
preview('roadtests',['sprint','leap','bunny','bank','wheelie','lanes'],2,None,(480,270))
preview('panels',['car-intact','car-damage','car-flying','car-missing'],2,(120,90,600,360),(480,270))
preview('transport',['hunter','hydra','boat','truck','train','tram'],3,None,(360,203))
preview('campaign',['opening','ride','takeout-en','emmet','binco','driveby'],3,None,(360,203))
preview('rescue',['sweetgirl','seville','pickup','pursuit'],2,None,(480,270))
preview('los-santos',['kitchen','bounce','cesar','jail','freddy','running'],3,None,(360,203))
preview('frontend',['menu','pause','system-ru','russian','english','system-en','briefs','stats'],2,None,(480,270))
preview('locations',['map','district','food','barber-arrow','opening-door','shop'],3,None,(360,203))
files=[game/n for n in ('actors.bin','cars.bin','doors.bin','inside.bin','logic.bin','main.scm',
                        'objects.bin','hud.bin','map.bin','menus.bin','speech.bin','routes.bin','state.bin','state.sav',
                        'light.bin','damage.bin','effects.bin')]
frames=0
for name in ['prolog1','prolog3','ride','intro1a','intro1b','intro2a','sweet1a','sweet1b','sweet1c',
             'sweet2a','sweet2b','sweet3a','sweet3b','sweet4a','sweet5a','logo','titles',
             'sweet6a','sweet6b','smoke1a','smoke1b','smoke2a','smoke2b']:
    p=game/(name+'.bin')
    with p.open('rb') as f:magic,count=struct.unpack('<4sI',f.read(8))
    title=name in ('logo','titles')
    assert magic==(b'SAM1' if title else b'SAV3') and count and p.stat().st_size==512+(67584 if title else 48128)*count
    frames+=count
    files.append(p)
files.append(deck/'Firmware/SA-STATE.bin')
assert frames==16116 and len(files)==41 and all(len(p.stem)<=8 and len(p.suffix)<=4 for p in files)
assert (game/'cars.bin').stat().st_size==212*12288 and (game/'menus.bin').stat().st_size==51*65024
assert (game/'routes.bin').stat().st_size==58368+192*192*512+5120+8*2048
assert (game/'actors.bin').stat().st_size==182*8192+1024+6*8*4096+27*8192+2048+414*12288+72*4096
with (game/'state.bin').open('rb') as f:
    f.seek(508)
    offsets=struct.unpack('<16385I',f.read(16385*4))
    end=(game/'state.bin').stat().st_size
    assert end>offsets[-1] and offsets==tuple(sorted(offsets))
    for pos,nxt in zip(offsets,offsets[1:]):
        if pos==nxt:continue
        f.seek(pos+20)
        assert all(not page or (offsets[-1]<=page<=end-512 and page%512==0) for page in struct.unpack('<9I',f.read(36)))
with (game/'cars.bin').open('rb') as f:
    for i in range(212):
        body=f.read(12288)[80:]
        assert body[10624:10628]==b'CAR5'
        nv,nf=struct.unpack_from('<HH',body)
        textured=sum(a>>14!=0 for a,b,c,color in struct.iter_unpack('<4H',body[4+6*nv:4+6*nv+8*nf]))
        assert textured and 4+6*nv+8*nf+3*textured<=10624
assert (game/'hud.bin').stat().st_size==36352+8*200
doors=(game/'doors.bin').read_bytes()
assert struct.unpack_from('<4sI',doors)==(b'DOR2',212) and len(doors)==8+212*24
assert sum(0<d[-1]<18 for d in struct.iter_unpack('<3f4h2bBx',doors[8:]))==91
fx=(game/'effects.bin').read_bytes()
assert fx[:4]==b'SFX1' and all(37<=m<=83 and 27<=h<=36 for m,h in struct.iter_unpack('BB',fx[4:428]))
song=struct.unpack_from('<I',fx,512)[0]
for offset,n,loop in struct.iter_unpack('<III',fx[524:524+83*12]):
    assert 2560<=offset<offset+n*2<=song and loop<n<=160000
beats=list(struct.iter_unpack('<HH',fx[2048:2176]))
assert beats==sorted(beats) and all(1<=k<=4 for _,k in beats)
assert len(fx)>=song+32*(beats[-1][0]+900)
with (game/'speech.bin').open('rb') as f:
    lines=list(struct.iter_unpack('<4I',f.read(8192)))
    assert len([r for r in lines if r[0]])==432
    for event,offset,count,left in lines[:432]:
        assert event and count and left and offset+10240+2*count<=(game/'speech.bin').stat().st_size
        f.seek(offset)
        ru,en=f.read(5120),f.read(5120)
        assert any(ru) and any(en) and ru!=en
assert (game/'state.sav').read_bytes()==b''.join(bytes(496)+b'SA-STATE-SAVE01'+bytes([s]) for s in (0,1))
def pack(name,items,base):
    dest=release/('SA-STATE-'+name+'.zip')
    temp=dest.with_suffix('.tmp')
    with zipfile.ZipFile(temp,'w',zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for path in items:z.write(path,path.relative_to(base))
    with zipfile.ZipFile(temp) as z:
        assert z.testzip() is None
        if name=='BinDeck':assert {s.split('/')[0] for s in z.namelist()}=={'Firmware','Games'}
        print(dest.name,len(z.infolist()),'files',sum(f.file_size for f in z.infolist()),'bytes, packed',temp.stat().st_size)
    temp.replace(dest)
    with dest.open('rb') as fp:print(hashlib.file_digest(fp,'sha256').hexdigest())
pack('BinDeck',files,deck)
pack('Deck-Update',[game/s for s in ('actors.bin','doors.bin','hud.bin','menus.bin','state.bin','cars.bin','damage.bin')]+[files[-1]],deck)
pack('Source',sorted([p for p in root.iterdir() if p.suffix in ('.md','.py','.inc','.cpp','.tsv','.png','.gif')
                      and p.name!='height.png']+list((root/'board').glob('*'))),root.parent)
