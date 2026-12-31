from events import *
import textwrap

def constant(b):
    assert b[2:8]==b'\xff\xff\0\0\n\0'
    return u32(b,8)

goods=[]
for line,c,a in groups(4):
    args={o:t[0][1] for o,op,t in a if t}
    if 682 not in args:continue
    category=constant(c[0][2][1][1])//100-1
    anim=u16(args[679])
    icon=objects[[679,763,772,773][category]][2][anim,0][0]
    assert icon!=914 and category==len(goods)//15
    row=[text(args[673][8:]).upper(),icon,constant(args[682])]
    for k in (712,707,716,719,717,727):
        row.append(constant(args[k]) if k in args and args[k][2:8]==b'\xff\xff\0\0\n\0' else 0)
    goods.append(row)
assert len(goods)==60
data='struct Item{const char* name;int icon,price,atmo,safe,fun,bonus,risk,happy;};\nconstexpr Item goods[]={\n'
data+=''.join('  {'+json.dumps(row)[1:-1]+'},\n' for row in goods)+'};\n'
def array(name,nums):
    global data
    data+='constexpr int '+name+'[]={'+','.join(map(str,nums))+'};\n'
def actions(scene,obj,lo,hi):
    return [constant(t[-1][1])for l,c,a in groups(scene)if lo<=l<=hi for o,op,t in a if o in obj and op==80]
array('reward',actions(15,[332],78,81))
array('interval',[u32(t[0][1])for l,c,a in groups(20) if 172<=l<=179 for o,op,t in c if o==-4])
array('waitTime',[u32(objects[j][3],118)for j in (448,450,449)])
array('quickTime',[actions(20,[j],167,169)[0]for j in (448,450,449)])
routes=[[]for i in range(15)]
def room(b,p):return int(objects[u16(b,p)^516][0].split()[-1])-1
for l,c,a in groups(20):
    if 185<=l<=212 or 219<=l<=222:
        routes[room(c[1][2][0][1],2)].append(room(a[0][2][0][1],0))
data+='constexpr int routes[15][4]={'+','.join('{'+','.join(map(str,[len(v),*v]))+'}' for v in routes)+'};\n'
array('turnR',objects[392][2][12,0])
array('turnL',objects[392][2][15,0])
array('poses',sum([ids(j)for j in (349,348,339,350)],[]))
stage=[5,6,7,0,1,2,3,12,13,14,15,8,9,10,20,11,21,22]
array('actors',[9,10,11,12,13,25,26,27,28,41,42,43,44,52,55,56,57,58])
array('dance',[ids(i)[j%len(ids(i))]for i in stage for j in range(10)])
array('baby',ids(65))
slides=[]
for scene,objectsInScene in [(12,[282,283,292,293,294]),(22,[1587]),(23,[1596]),(24,[1597]),(25,[1598]),(26,[1599])]:
    for l,c,a in groups(scene):
        if not any(o==-2 and op==11 and u16(t[0][1])>=55 for o,op,t in a):continue
        anim=next((u16(t[0][1])for o,op,t in a if o>0 and op==17),0)
        slides.append(next(k for obj in objectsInScene for k in objects[obj][2][anim,0] if k!=914))
assert len(slides)==53
array('slides',slides)
from scenes import mazeImage
alpha=np.asarray(mazeImage())[:,:,3]
# Detect the four walls at each tile's edge on the unscaled original artwork.
walls=[]
for y in range(20):
    for x in range(20):
        walls.append(sum(1<<j for j,(dx,dy) in enumerate([(-1,0),(1,0),(0,-1),(0,1)])
            if alpha[round(7+(y+.5+dy*.5)*66.75),round(8+(x+.5+dx*.5)*71.15)]>128))
assert all((x!=0 or v&1) and (x!=19 or v&2) and (y!=0 or v&4) and (y!=19 or v&8)
           for n,v in enumerate(walls) for y,x in [divmod(n,20)])
data+='constexpr u8 mazeWalls[]={'+','.join(map(str,walls))+'};\n'
(root/'data.inc').write_text(data,'utf8')
(root/'catalog.json').write_text(json.dumps(dict(goods=goods,scenes=[(n,sum(1 for _ in groups(j)))for j,(n,*_) in enumerate(frames)],sounds=sounds),indent=1),'utf8')
blank=b''.join(bytes(496)+b'GOLD-PIZ-SAVE01'+bytes([i])for i in range(2))
if not (dest/'state.sav').exists():(dest/'state.sav').write_bytes(blank)

def encode(s):
    s=s.upper().replace('Ё','Е').replace('’',"'").replace('…','...').replace('—','-').replace('–','-')
    return bytes(128+ord(x)-1040 if 'А'<=x<='Я' else ord(x) if ord(x)<128 else 32 for x in s)
mapping={name.lower():i for i,(name,_) in sounds.items()}
sections={'babyintro':[27,29],'retrointro':[55,56,57,58,59,60,None]+list(range(61,84)),
          'ending':[235,236]+list(range(238,252)),'bankruptcy':range(134,141),'blacklist':range(141,146),
          'completion':range(146,150),'insanity':range(150,154),'mediocrity':range(154,158)}
with (dest/'subs.bin').open('wb') as f:
    f.write(bytes(8192))
    for lang,locale in enumerate(['ru-RU','en-US']):
        byId={}
        for section in [*sections,'misc','interrogation']:
            raw=subs[f'subtitles_{locale}_{section}.txt'].decode('utf-8-sig').replace('\r','')
            for block in re.split(r'(?m)^\[',raw)[1:]:
                if block.startswith('/'):continue
                label=block.split(']')[0].rsplit('_',1)[0]
                clip=sections[section][int(label)-1] if section in sections else mapping.get(label.lower())
                parts=dict(re.findall(r'(?m)^(sta|end|dat\d)=(.*)$',block))
                if clip==None or 'sta' not in parts:continue
                msg=' '.join(v.strip() for k,v in parts.items() if k.startswith('dat'))
                rows=textwrap.wrap(msg,38)
                assert len(rows)<=4
                byId.setdefault(clip,[]).append((int(parts['sta']),int(parts.get('end') or 0),rows))
        for clip,entries in byId.items():
            pos=f.tell();entries.sort()
            for k,(start,end,rows) in enumerate(entries):
                limit=entries[k+1][0] if k+1<len(entries) else sounds[clip][1]
                f.write(struct.pack('<II',start,min(end or limit,limit)))
                for row in rows+['']*(4-len(rows)):f.write(encode(row).ljust(39,b'\0'))
            f.seek(8*(lang*512+clip));f.write(struct.pack('<II',pos,len(entries)));f.seek(0,2)
        print(locale,len(byId),sum(map(len,byId.values())))
