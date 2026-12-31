from pathlib import Path
from hashlib import sha256
import zipfile
from PIL import Image
from world import maps,mapfile
from arsenal import sequences,cs_skins
from servers import STOCK
assert set(maps['CS1'])==STOCK
root=Path(__file__).resolve().parent
sd=root/'BinDeck'
docs=[root/n for n in ('README.md','HLSDK-LICENSE.txt','ReGameDLL-LICENSE.txt')]
results=[]
def package(name,entries):
    final=root/(name+'.zip')
    dest=final.with_suffix('.zip.tmp')
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for src,target in entries:z.write(src,target)
    with zipfile.ZipFile(dest) as z:
        assert len(set(z.namelist()))==len(entries)
        for src,target in entries:assert z.read(target)==src.read_bytes()
    digest=sha256()
    with dest.open('rb') as f:
        for block in iter(lambda:f.read(1048576),b''):digest.update(block)
    dest.replace(final)
    results.append(f'{digest.hexdigest()}  {final.name}')
    print(final.name,len(entries),final.stat().st_size,digest.hexdigest())
sheet=Image.new('RGB',(5*320,((sum(map(len,maps.values()))+4)//5)*180))
update=[];j=0
for row,(game,app,name) in enumerate([('CS1','CS16','CS16-ADV'),('HL1','HALFLIFE','Half-Life-ADV')]):
    data=sd/'Games'/game
    files=[data/mapfile(i) for i in range(len(maps[game]))]+[data/f for f in ('actors.bin','props.bin','audio.bin','guns.bin','hud.bin','title.bin','state.sav')]
    assert len(files)<=80
    assert (data/'hud.bin').stat().st_size==(6800 if game=='CS1' else 4290)
    assert (data/'title.bin').stat().st_size==(732384 if game=='CS1' else 583200)
    assert (data/'actors.bin').stat().st_size==(10 if game=='CS1' else 16)*5632
    assert (data/'guns.bin').stat().st_size==len(list(sequences(game)))*153600
    assert (data/'state.sav').read_bytes()==b''.join(bytes(496)+f'GOLD-{game}-SAVE01'.encode()+bytes([i]) for i in range(2))
    files.append(sd/'Firmware'/(app+'.bin'))
    entries=[(f,f.relative_to(sd).as_posix()) for f in files]
    update.extend((f,path) for f,path in entries if f.name!='state.sav')
    package(name,entries+[(f,'GoldDeck/'+f.name) for f in docs])
    if game=='CS1':
        package('CS16-Skins-Update',[(f,path) for f,path in entries if f.name in ('actors.bin','title.bin','CS16.bin')])
    for i in range(len(maps[game])):
        image=Image.open(root/'Preview'/f'{game}-level{i:02}.png')
        sheet.paste(image.resize((320,180)),(j%5*320,j//5*180));j+=1
sheet.save(root/'Preview/levels.png')
package('GoldDeck-Update',sorted(update,key=lambda pair:pair[1].startswith('Firmware/'))+[(f,'GoldDeck/'+f.name) for f in docs])
showcase=Image.new('RGB',(1440,1620))
for i,label in enumerate(['HL1-train29','CS1-encounter','HL1-scientist','CS1-buy','HL1-cascade','CS1-hostage','HL1-level59','CS1-silencer']):
    showcase.paste(Image.open(root/'Preview'/(label+'.png')),(i%2*720,i//2*405))
showcase.save(root/'Preview/GoldDeck.png')
ui=Image.new('RGB',(1440,2025))
for i,label in enumerate(['CS1-menu','HL1-menu','CS1-setup-ct','CS1-training','CS1-start','HL1-encounter',
                          'CS1-scoreboard','CS1-buy','CS1-loading','HL1-loading']):
    ui.paste(Image.open(root/'Preview'/(label+'.png')),(i%2*720,i//2*405))
ui.save(root/'Preview/GameUI.png')
skins=Image.new('RGB',(1440,1215))
for i,label in enumerate(['choose','small']):
    skins.paste(Image.open(root/'Preview'/f'CS1-{label}.png'),(i*720,0))
for i,skin in enumerate(cs_skins):
    preview=Image.open(root/'Preview'/f'CS1-{skin.upper()}.png')
    skins.paste(preview.crop((360,0,720,405)),(i%4*360,405+i//4*405))
skins.save(root/'Preview/CS1-skins.png')
sources=docs+sorted((root/'board').glob('*'))+[p for p in sorted(root.iterdir()) if p.suffix in ('.inc','.py','.c','.cpp')]
package('GoldDeck-Source',[(f,'GoldDeck/'+f.relative_to(root).as_posix()) for f in sources])
manager=root/'GoldDeck-Servers.exe'
if manager.exists():results.append(f'{sha256(manager.read_bytes()).hexdigest()}  {manager.name}')
(root/'SHA256SUMS.txt').write_text('\n'.join(results)+'\n','ascii')
