"""Sector aligned bilingual catalogue and game recipe bank."""
from source import *
from definitions import itemNames,npcNames
from content import items
import re,json,textwrap
stats=json.loads((work/'stats.json').read_text())
recipes=json.loads((work/'recipes.json').read_text())
def strings(i):return json.loads(re.sub(r',\s*}', '}',assets[i].read().m_Script))
ru,en=strings(2531),strings(2544)
nru,nen=strings(2483),strings(2525)
def resolve(lang,v):
    for _ in range(4):
        if '{$' not in v:break
        v=re.sub(r'\{\$(\w+)\.(\w+)\}',lambda m:lang.get(m[1],{}).get(m[2],m[2]),v)
    return ' '.join(v.split())
def description(lang,key):
    msg=resolve(lang,lang['ItemTooltip'].get(key,''))
    return b''.join(lcd(line,32)for line in textwrap.wrap(msg,31)[:8]).ljust(256,b'\0')
def lcd(v,n):
    v=v.upper().replace('Ё','Е').replace('’',"'").replace('–','-').replace('«','').replace('»','')
    return bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) if 32<=ord(c)<127 else 32 for c in v[:n-1]).ljust(n,b'\0')
def pixels(im,size):
    im=im.convert('RGBA')
    if im.height>im.width*4:im=im.crop((0,0,im.width,min(im.height,im.width+4)))
    im.thumbnail((size,size),Image.Resampling.LANCZOS)
    canvas=Image.new('RGBA',(size,size));canvas.paste(im,((size-im.width)//2,(size-im.height)//2))
    a=np.asarray(canvas,dtype='u2')
    c=(a[:,:,0]>>3)<<11|(a[:,:,1]>>2)<<5|(a[:,:,2]>>3)
    return np.where(a[:,:,3]<83,0,np.maximum(c,1)).astype('>u2').tobytes()
byName={v:k for k,v in itemNames.items()}
stations={}
for i,at in stats.items():
    if 'tile' in at:stations.setdefault(at['tile'],int(i))
stations.update({26:43,77:221,13:31,412:3549,16:35,18:36})
missing=[]
gear=bytearray()
def gearIndex(a,part):
    if not part:return 0
    tag=['head','body','legs'][part-1]
    if not a[tag]:return 0
    prefix=['armor_head_','armor/armor_','armor_legs_'][part-1]
    source=sprite('player',prefix+str(a[tag]))
    first=len(gear)//936+1
    frames=[0] if part==1 else [2,3,4] if part==2 else [0,5,7,9,11,13,15,17,19,3,2,1]
    for frame in frames:
        if part==2:
            piece=source.crop((0,0,40,56))
            piece.alpha_composite(source.crop((40*frame,0,40*frame+40,56)))
            piece=piece.crop((2,4,38,56))
        else:
            y=4+frame*56
            piece=source.crop((2,y,38,y+52))
        v=np.asarray(piece.resize((18,26),Image.Resampling.NEAREST),dtype='u2')
        c=(v[:,:,0]>>3)<<11|(v[:,:,1]>>2)<<5|(v[:,:,2]>>3)
        gear.extend(np.where(v[:,:,3]<93,0,np.maximum(c,1)).astype('>u2').tobytes())
    return first
quick=[]
preferred=[36,8,94,24,39,40,41,196,93,25,34,32,966,33,35,48,363,332,225,224,170,31,28,188,109,189,126,289,292,299,2289]
preferred+=[i for k,i,*_ in items if i not in preferred and i not in (0,9,71,150)]
preferred+=[85,67,264,381,776,382,525,777,524,391,778,556,557,533,368,990,1006,674,757,1844,1958,2767,3467,3473,3543,3475,3531,3601,4956]
for key in preferred:
    options=[(ix,p) for ix,(st,p) in enumerate(recipes[:3280]) if p[0][0]==key and all(i not in (2549,634,2333,4424) for i,n in p[1:])]
    if options:quick.append(options[0][0])
(root/'quick.inc').write_text('constexpr u16 fastIndex[]={'+','.join(map(str,quick))+'};\n','ascii')
with (dest/'items.bin').open('wb') as bank:
    bank.write(struct.pack('<4sHHH',b'LIB3',6195,len(recipes),696).ljust(512,b'\0'))
    for i in range(1,6196):
        key=itemNames[i];a=stats[str(i)]
        try:im=sprite('item',f'item_{i}')
        except KeyError:
            missing.append(i)
            assert key.startswith('Fake_')
            im=sprite('item','item_'+str(byName.get(key[5:],48)))
        def name(lang):
            v=lang['ItemName'].get(key,lang['ItemName'].get(key[5:],key))
            return lcd(resolve(lang,v) or key,64)
        flags=sum(int(bool(a.get(k)))<<j for j,k in enumerate(['melee','ranged','spell','summon','acc','consumable','ammo','uses']))
        armor=next((k+1 for k,v in enumerate(['head','body','legs']) if v in a),0)
        price=a.get('price',0)
        header=struct.pack('<HHHhHHIHH',i,a.get('attack',0),a.get('defense',0),a.get('tile',-1),a.get('wall',0),
            a.get('shot',0),price if 0<price<=10000000 else 0,a.get('buff',0),a.get('magic',0))
        header+=bytes([flags,armor]+[max(0,min(255,a.get(k,0))) for k in ['mana','speed','health','pick','axe','hammer','crit','fish','bait','rarity']])
        entry=header+name(ru)+name(en)+pixels(im,12)
        assert len(entry)==448
        tooltip=en['ItemTooltip'].get(key,'')
        # Flags are sourced from the supplied item text where the item class
        # shares a generic accessory or projectile implementation.
        traits=int('{$CommonItemTooltip.FlightAndSlowfall}' in tooltip)
        if ('Bow' in key or 'Repeater' in key) and a.get('ranged'):traits|=2
        bank.write((entry+struct.pack('<BxH',traits,gearIndex(a,armor))).ljust(512,b'\0'))
    for station,pairs in recipes:
        assert -1<=station<754 and len(pairs)<=13
        condition={126:1,1134:2}.get(pairs[0][0],0)
        row=struct.pack('<hHHH',station,stations.get(station,0),len(pairs)-1,condition)
        for i,n in pairs:row+=struct.pack('<HH',i,n)
        bank.write(row.ljust(64,b'\0'))
    bank.write(bytes(-bank.tell()%512))
    for i in range(1,6196):
        bank.write(description(ru,itemNames[i])+description(en,itemNames[i]))
    shown=0
    for i in range(1,697):
        key=npcNames[i]
        try:
            try:im=sprite('npc',f'npc_{i}')
            except KeyError:
                im=sprite('npc','townnpcs/'+key+'_default')
                im=im.crop((0,0,im.width,56))
            # Empty scanlines separate animation frames in most NPC sheets.
            if i in (396,657,668):im=im.crop((0,0,im.width//{396:3,657:2,668:5}[i],im.height))
            y=np.flatnonzero(np.asarray(im)[:,:,3].any(axis=1))
            if y.size:
                gaps=np.flatnonzero(np.diff(y)>1)
                end=next((y[j]+1 for j in gaps if y[j]-y[0]>im.width*.48),min(im.height,y[0]+2*im.width))
                im=im.crop((0,int(y[0]),im.width,int(end)))
                im=im.crop(im.getbbox())
            icon=pixels(im,20);shown+=int(any(icon))
        except KeyError:icon=bytes(800)
        names=b''.join(lcd(resolve(lang,lang['NPCName'].get(key,key)) or key,64) for lang in (nru,nen))
        bank.write((names+icon).ljust(1024,b'\0'))
    bank.write(gear)
    print('items',6195,'fake chest aliases',len(missing),'recipes',len(recipes),'NPC portraits',shown,'armor frames',len(gear)//936,'bytes',bank.tell())
