from source import *
import textwrap

cells=sorted([(x,y,b)for _,b,x,y,*_ in frames[1][1] if objects[b][0].startswith('cschar ')],key=lambda q:(q[1],q[0]))
order=[b for x,y,b in cells]
portraits=[ids(163)[int(objects[b][0][7:])-1] for b in order]
names=[text(objects[b][3][140:]).split(':')[0] for b in order]
def groups(i):
    f=bytes(frames[i][2][0x333d]);p=f.index(b'ERev')+12
    while p+16<=len(f):
        size,c,a,flags,line=unpack('hBBHH',f,p)
        if size>=0:break
        q=p+16;items=[]
        for j in range(c+a):
            n,t,op,o=unpack('HhhH',f,q)
            items.append((t,op,o^7,f[q:q+n]));q+=n
        assert q==p-size
        yield line,items[:c],items[c:]
        p=q
def challenges():
    rows=[]
    for line,conditions,actions in groups(1):
        if 277<=line<=292:
            row=[0]*50
            for t,op,obj,b in actions:
                assert t==2 and op==31 and obj in order
                row[order.index(obj)]=u16(b,36)
            rows.append(row)
    assert len(rows)==16
    return rows
def array(name,values,typ='u16'):
    return 'constexpr '+typ+' '+name+'[]={'+','.join(map(str,values))+'};\n'
def data():
    challenge=challenges()
    out=array('portraits',portraits)+array('preset',[v for row in challenge for v in row],'u8')
    out+=array('scareFrames',[v for seq in objects[181][2].values() for v in seq])
    # Fusion's killer counter is one-based; animation numbers skip 1..11.
    anim={}
    for line,cond,act in groups(2):
        for t,op,obj,q in act:
            if t==2 and obj==181 and op==17:
                anim[u16(cond[0][3],len(cond[0][3])-8)]=list(objects[181][2]).index((u16(q,len(q)-2),0))
    assert sorted(anim.values())==list(range(41))
    kills=[21,0,23,37,26,17,18,13,0,0,15,25,3,0,14,0,0,0,22,31,1,2,19,33,4,6,0,32,28,27,12,0,0,7,8,9,10,11,36,29,20,30,5,0,0,16,35,34,24,0,40,38,0,0,0,39,41]
    out+=array('scareID',[anim.get(k,0)for k in kills],'u8')
    out+=array('names',[json.dumps(s.upper())for s in names],'const char*')
    for obj,var in [(543,'praise'),(609,'golden'),(317,'toyB'),(316,'toyC'),(318,'masks'),(441,'bonnet'),(428,'dee'),(429,'challenger'),(435,'plush'),(414,'trash'),(165,'boosts'),(574,'bag'),(575,'date'),(336,'little'),(190,'cadet'),(402,'rock'),(356,'ftchica'),(368,'parrot'),(620,'reward')]:
        out+=array(var,ids(obj))
    out+=array('desks',[p for o in (475,474,473,472) for p in ids(o)[:4]])
    out+=array('doorPics',[q[min(len(q)-1,j*len(q)//11)] for o in (189,188,187,186) for q in [objects[o][2][13,0]] for j in range(11)])
    out+=array('monitor',ids(214))+array('deskLeft',[ids(o)[4]for o in (475,474,473,472)])
    out+=array('rockFoxy',ids(381))+array('bear',ids(616))
    out+=array('shadow',ids(488))+array('rabbit',ids(489))+array('tangle',ids(490))+array('pot',ids(491))
    out+=array('showArt',sorted(images))
    out+=array('challengeArt',[ids(o)[0]for o in [151,150,149,148,147,146,145,144,159,158,157,156,155,154,153,152]])
    out+=array('musicIDs',sorted(sounds))
    (root/'data.inc').write_text(out,'utf8')
    manifest={'scenes':[{'name':name,'instances':len(inst),'eventBytes':len(f.get(0x333d,[])),
              'groups':sum(1 for _ in groups(i))if i<19 else 0}for i,(name,inst,f) in enumerate(frames)],
              'roster':names,'presets':challenge,'sounds':sounds,'images':{i:v[:5]for i,v in images.items()},
              'sequences':{o:[name,{f'{a}:{k}':v for (a,k),v in seq.items()}]for o,(name,t,seq,_)in objects.items() if seq}}
    (root/'catalog.json').write_text(json.dumps(manifest,ensure_ascii=False),'utf8')
    print('Challenge scores',[sum(q)*10 for q in challenge])
def audio():
    import soundfile as sf
    from scipy.signal import resample_poly
    with open(dest/'audio.bin','wb') as out:
        out.write(bytes(4096))
        for i in sorted(sounds):
            path,=work.glob(f's{i:04d}.*')
            a,hz=sf.read(path,dtype='float32',always_2d=True)
            a=resample_poly(a.mean(1),8000,hz)
            out.write(bytes(-out.tell()%512));pos=out.tell()
            out.write(np.clip(a*126,-127,127).astype('i1').tobytes())
            out.seek(i*8);out.write(struct.pack('<II',pos,len(a)));out.seek(0,2)
        print('Audio',len(sounds),out.tell())
def encoded(s):
    s=s.upper().replace('Ё','Е').replace('—','-').replace('…','...').replace('’',"'").replace('–','-').replace('#','').replace('«','').replace('»','')
    return bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) if 32<=ord(c)<127 else 32 for c in s)
def subtitles():
    byName={s[0].lower():i for i,s in sounds.items()}
    with open(dest/'subs.bin','wb') as out:
        out.write(bytes(1024*8))
        for lang,key in enumerate(['ru-RU','en-US']):
            bank={}
            for name,b in subs.items():
                if key not in name:continue
                txt=b.decode('utf8','replace')
                for tag,chunk in re.findall(r'^\[([^\]/]+)\](.*?)(?=^\[[^/]|^----|\Z)',txt,re.M|re.S):
                    clean=' '.join(s.strip()for s in re.findall(r'^dat\d+=(.*)',chunk,re.M))
                    if not clean:continue
                    if 'amurai' in tag:
                        n,sep,ep=tag.split('_')[-1].partition('-')
                        for k in ([0] if 'Final'in tag else range(5) if not ep else [int(ep)-1]):
                            id=335+k if 'Final'in tag else 320+k*3+(0 if int(n)<=9 else 1 if int(n)<=14 else 2)
                            bank.setdefault(id,[]).append((0,0,clean))
                        continue
                    v=tag.rsplit('_',1)[0].lower()
                    if v not in byName:continue
                    def time(k):return int(m[1])if (m:=re.search(r'^'+k+r'=(\d+)',chunk,re.M))else 0
                    bank.setdefault(byName[v],[]).append((time('sta'),time('end'),clean))
            for i,ls in bank.items():
                pos=out.tell();n=len(ls)
                for j,(sta,end,s)in enumerate(ls):
                    if i>=320:
                        ep,segment=divmod(i-320,3)
                        length=sounds[[247,252,257][segment]+ep][1] if i<335 else sounds[264][1]
                        sta=j*length//n;end=(j+1)*length//n
                    elif not end:end=ls[j+1][0]if j+1<n else sounds[i][1]
                    lines=textwrap.wrap(s,38)[:4]
                    out.write(struct.pack('<II',sta,max(sta+500,end))+b''.join(encoded(q)[:38].ljust(39,b'\0')for q in lines).ljust(156,b'\0'))
                out.seek((lang*512+i)*8);out.write(struct.pack('<II',pos,n));out.seek(0,2)
            print(key,len(bank),sum(map(len,bank.values())))
def resize(pic,w,h):return pic.resize((w,h),Image.Resampling.LANCZOS)
def pixels(im):
    r,g,b,a=np.asarray(im.convert('RGBA'),dtype=np.uint16).transpose(2,0,1)
    return np.where(a<85,0,np.maximum(1,(r>>3)<<11|(g>>2)<<5|(b>>3))).astype('>u2').tobytes()
def art():
    scares=set(ids(181))
    office={174,175,176,165,138,122}
    desk=set(v for o in (475,474,473,472)for v in ids(o))
    cameras=set(ids(314))
    with open(dest/'art.bin','wb') as out:
        out.write(bytes(4096*8))
        def add(i,p):
            pos=out.tell();out.write(pixels(p))
            out.seek(i*8);out.write(struct.pack('<IHH',pos,*p.size));out.seek(0,2)
        for i in sorted(images):
            p=pic(i);w,h=p.size
            if i in office:size=(312,135)
            elif i in cameras and w>600:size=(270,135)
            elif i in desk:size=(round(w*.142),round(h*.142))
            elif i in scares:size=(max(1,w//2),max(1,h//2))
            else:
                s=min(1.,240/w,135/h)
                size=(max(1,round(w*s)),max(1,round(h*s)))
            add(i,resize(p,*size) if p.size!=size else p)
        main=Image.new('RGBA',(240,135),(0,0,0,255))
        for y in range(10):
            for x in range(20):main.alpha_composite(resize(pic(19),12,14),(x*12,round(y*13.5)))
        add(3000,main)
        for j,i in enumerate(portraits):
            face=resize(pic(i),18,24);add(3001+j,face)
            main.alpha_composite(face,(2+j%10*20,3+j//10*26))
        add(3051,main)
        for j,i in enumerate([174,165,138,122]):
            add(3060+j,resize(pic(i),(100),54))
        for j,i in enumerate([7,134,488,489,301,302,353,376]):add(3070+j,resize(pic(i),56,56))
        for j,i in enumerate([151,150,149,148,147,146,145,144,159,158,157,156,155,154,153,152,141,140,139,167,87,131,103,116]):
            add(3100+j,resize(pic(ids(i)[0]),40,12))
        # Two LCD-specific panels per character. Preserve the source English text.
        font=ImageFont.truetype('arial.ttf',32)
        for j,b in enumerate(order):
            s=text(objects[b][3][140:]).split(':',1)[1].strip()
            tmp=Image.new('RGBA',(870,320),(3,13,26,255));pen=ImageDraw.Draw(tmp)
            line='';y=4
            for word in s.split()+['']:
                if not word or pen.textlength(line+word,font=font)>850:
                    pen.text((6,y),line,font=font,fill='white');line='';y+=37
                line+=word+' '
            add(3150+j,resize(tmp.crop((0,0,870,y+4)),222,min(75,(y+4)//4)))
        print('Art',out.tell())
if __name__=='__main__':
    if '--audio' in sys.argv:audio()
    else:
        data();subtitles()
        if '--data' not in sys.argv:art()
