"""Prepare display-ready frames, Fusion animation lists, subtitles and audio."""
from source import *
import textwrap

def groups(i):
    f=bytes(frames[i][2].get(0x333d,b''))
    if b'ERev' not in f:return
    p=f.index(b'ERev')+12
    while p+16<=len(f):
        size,c,a,flags,line=unpack('hBBHH',f,p)
        if size>=0:break
        q=p+16;items=[]
        for j in range(c+a):
            n,t,op,o=unpack('HhhH',f,q)
            items.append((t,op,o,f[q:q+n]));q+=n
        assert q==p-size
        yield line,items[:c],items[c:]
        p=q

def data():
    result=''
    def array(name,seq):
        nonlocal result
        result+='constexpr u16 '+name+'[]={'+','.join(map(str,seq))+'};\n'
    for i,name in [(19,'titleFrames'),(68,'monitor'),(76,'terminal'),(186,'walker'),
                   (115,'runner'),(597,'gallery'),(289,'morning'),(376,'suit')]:
        array(name,ids(i))
    # KYSO extension stores the real frames of placeholder active objects.
    for i,name in enumerate(['springLeft','springRight','springClose','bear'],272):
        props=objects[i][3]
        seq=unpack(str(u16(props,160))+'H',props,162)
        array(name,[s for s in seq if s!=250])
    for i,name in [(185,'balloon'),(196,'chicken'),(202,'pirate')]:array(name,ids(i))
    events={n:(c,a) for n,c,a in groups(3)}
    for key,lines in [('emptyCam',[214,217,233,237,244,222,226,248,253,257,623,625,627,629,631]),
                      ('fullCam',[215,219,234,238,245,223,227,249,254,259,624,626,628,630,632]),
                      ('otherCam',[216,220,235,239,246,224,228,250,255,260])]:
        values=[]
        for line in lines:
            action,=[x for t,k,o,x in events[line][1] if o==96 and k==17]
            seq=objects[96][2][u16(action,len(action)-2),0]
            values.extend((seq*4)[:4])
        array(key,values)
    loc={v:k for k,v in enumerate([0,81,83,82,84,85,86,87,88,89,90,150,152,154,155,156,105,106,107,108,173,109])}
    def route(line):
        c,a=events[line]
        src,=[u16(x,22) for t,k,o,x in c if o==98 and k==-4]
        dst,=[u16(x,18) for t,k,o,x in a if o==98 and k==1]
        return loc[src],loc[dst]
    routes=[route(i) for i in range(275,300)]
    vents=[route(i) for i in range(700,710)]
    array('routes',[v for pair in routes for v in pair])
    for_lure=[{o:loc[u16(x,22)] for t,k,o,x in events[i][0] if k==-4 and o in (98,126)} for i in range(370,393)]
    array('lures',[v for row in for_lure for v in (row[98],row[126])])
    array('ventOut',[b for a,b in vents])
    array('hourSec',[u32(events[i][0][0][3],20)//1000 for i in range(741,745)])
    array('ventSec',[u32(events[i][0][1][3],20)//1000 for i in range(536,541)])
    (root/'data.inc').write_text(result,'utf8')
    catalog={'scenes':[(name,len(inst),len(list(groups(i)))) for i,(name,inst,f) in enumerate(frames)],
             'sounds':sounds,'images':{i:v[:5]for i,v in images.items()},'routes':routes,'vents':vents}
    (root/'catalog.json').write_text(json.dumps(catalog,ensure_ascii=False),'utf8')
    print('Routes',routes,vents)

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
    s=s.upper().replace('Ё','Е').replace('—','-').replace('…','...').replace('’',"'").replace('–','-')
    return bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) if 32<=ord(c)<127 else 32 for c in s)
def captions():
    with open(dest/'subs.bin','wb') as out:
        out.write(bytes(8192))
        for lang,key in enumerate(['ru-RU','en-US']):
            for i in [31,37,33,34,35,36,90,91]:
                name,ms=sounds.get(i,('forced',16000))
                txt=subs[f'subtitles_{key}_{name}.txt'].decode('utf8','replace')
                rows=[]
                for tag,chunk in re.findall(r'^\[([^\]]+)\](.*?)(?=^\[|\Z)',txt,re.M|re.S):
                    lines=[s.strip() for s in re.findall(r'^dat\d+=(.*)',chunk,re.M)]
                    if i>=90:
                        if tag.strip('/')!=('09-ad' if i==90 else '12-the end 2'):continue
                        rows=[(k*1000,' '.join(lines[k:k+2]))for k in range(0,len(lines),2)]
                    elif (stamp:=re.search(r'sta=(\d+)',chunk)):
                        rows.append((int(stamp[1]),' '.join(lines)))
                assert rows,(key,i)
                pos=out.tell()
                for k,(start,words) in enumerate(rows):
                    end=rows[k+1][0] if k+1<len(rows) else ms
                    parts=textwrap.wrap(words,38)
                    assert len(parts)<=4
                    out.write(struct.pack('<II39s39s39s39s',start,end,
                                          *[encoded(x)for x in (parts+['']*4)[:4]]))
                out.seek((lang*512+i)*8);out.write(struct.pack('<II',pos,len(rows)));out.seek(0,2)
        print('Captions',out.tell())

def art():
    with open(dest/'art.bin','wb') as out:
        out.write(bytes(4096*8))
        def put(i,im,size=None):
            if not size:
                w,h=im.size
                scale=min(312/w,135/h,1.)
                size=max(1,round(w*scale)),max(1,round(h*scale))
            im=im.convert('RGBA').resize(size,Image.Resampling.LANCZOS)
            a=np.asarray(im).astype('u2')
            rgb=np.rint((a[:,:,:3]/255.)**.81*255).astype('u2')
            c=(rgb[:,:,0]>>3)<<11|(rgb[:,:,1]>>2)<<5|(rgb[:,:,2]>>3)
            c=np.where(a[:,:,3]<100,0,np.maximum(c,1))
            pos=out.tell();out.write(c.astype('>u2').tobytes())
            out.seek(i*8);out.write(struct.pack('<IHH',pos,*size));out.seek(0,2)
        for i in sorted(images):
            im=pic(i)
            if im.size==(825,650) or im.size==(1024,768):put(i,im,(240,135))
            else:put(i,im)
        # Bake transparent layers at source resolution to avoid multi-bank
        # streaming on idle office frames. Leave the fan for the renderer.
        for alarm in range(2):
            for stage in range(5):
                im=Image.new('RGBA',(2000,768),'black')
                im.alpha_composite(pic(545),(232,70));im.alpha_composite(pic(52),(1256,7))
                if stage==1:im.alpha_composite(pic(206),(1327,57))
                if stage==2:im.alpha_composite(pic(516),(565,146))
                if stage==4:im.alpha_composite(pic(202),(1035,409))
                im.alpha_composite(pic(512 if alarm else 238),(0,0))
                im.alpha_composite(pic(544 if alarm else 513),(1024,0))
                if stage==3:im.alpha_composite(pic(529),(131,182))
                put(1400+stage+alarm*5,im,(312,135))
        for idx,i in enumerate([272,273,274,275,185,196,202]):
            seq=unpack(str(u16(objects[i][3],160))+'H',objects[i][3],162) if 272<=i<=275 else ids(i)
            for k,v in enumerate(seq):
                w,h,x,y=images[v][:4]
                im=Image.new('RGBA',(1024,768))
                im.alpha_composite(pic(v),((647-x,766-y) if i==202 else (-x,-y)))
                put(1500+idx*50+k,im,(240,135))
        # Original platform placement, decor and walkable floor per arcade room.
        solids=[]
        for j in range(6):
            scene=Image.new('RGBA',(3072,2304),'black')
            for a,b,x,y,t,h,l,z in frames[19+j][1]:
                name,m,seq,p=objects[b]
                if m==1:
                    v=u16(p,len(p)-2)
                    scene.alpha_composite(pic(v),(x,y))
                    if b in [414,449,477,525,527,528,531]:
                        solids.append([j,x,y,images[v][0]])
                if b in [507,508,520,522,526,534,559,560,561,562,566,569,557] and y<1500:
                    v=ids(b)[0];scene.alpha_composite(pic(v),(x-images[v][2],y-images[v][3]))
            for k in range(9):
                x=k%3*1024;y=k//3*768
                put(2000+j*9+k,scene.crop((x,y,x+1024,y+768)),(240,135))
        (root/'platforms.inc').write_text('constexpr int ledges[][4]={\n'+''.join('{'+','.join(map(str,row))+'},\n' for row in solids)+'};\n','ascii')
        put(3199,pic(276),(240,135))
        print('Art',out.tell())
if __name__=='__main__':
    data();captions()
    if '--data' not in sys.argv:audio();art()
    save=dest/'state.sav'
    if not save.exists():save.write_bytes(b''.join(bytes(496)+b'GOLD-FN3-SAVE01'+bytes([i])for i in range(2)))
