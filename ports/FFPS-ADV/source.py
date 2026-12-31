"""Read the Android Fusion data supplied with Pizzeria Simulator 1.0.8."""
import sys,os,zipfile,struct,io,json,re,zlib
from pathlib import Path
from functools import lru_cache
from collections import Counter
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/side-tools'))
from PIL import Image,ImageDraw,ImageFont
import numpy as np
root=Path(__file__).resolve().parent
work=Path(os.environ['TEMP'])/'opencode/ffps'
dest=root/'BinDeck/Games/PIZ'
for p in (dest,work):p.mkdir(parents=True,exist_ok=True)
if __name__=='__main__' and len(sys.argv)>1:
    import hashlib
    with open(sys.argv[1],'rb') as src:assert hashlib.file_digest(src,'sha256').hexdigest()=='959a0810f66b1ace3f64b7e34aa0dab5ba8a63a30c0df80788fac60cc8118351'
    with zipfile.ZipFile(sys.argv[1]) as apk:
        (work/'app.ccn').write_bytes(apk.read('res/raw/application.ccn'))
        for name in apk.namelist():
            if re.fullmatch(r'res/raw/s\d+\.(ogg|mp3|wav)',name):
                (work/Path(name).name).write_bytes(apk.read(name))
d=(work/'app.ccn').read_bytes()
assert d[:4]==b'PAMU'
def unpack(s,b,p=0):return struct.unpack_from('<'+s,b,p)
def u16(b,p=0):return unpack('H',b,p)[0]
def u32(b,p=0):return unpack('I',b,p)[0]
def chunks(b,p):
    while p<len(b):
        id,t,n=unpack('HHI',b,p);p+=8
        assert t==0 and p+n<=len(b)
        yield id,b[p:p+n]
        p+=n
def text(b):return bytes(b).decode('utf-16le').split('\0')[0]
frames=[];objects={};images={};sounds={};subs={}
for c,b in chunks(memoryview(d),16):
    if c==0x3333:
        f=dict(chunks(b,0))
        inst=list(struct.iter_unpack('<HHiiHHHH',f[0x3338][4:4+20*u32(f[0x3338])])) if 0x3338 in f else []
        inst=[(a,b^516,x,y,t,h,l,z)for a,b,x,y,t,h,l,z in inst]
        frames.append((text(f[0x3335]),inst,f))
    if c==0x2229:
        for code,data in chunks(b,4):
            if code==0x4444:oid,typ=unpack('HH',data);name='';seq={};props=b''
            if code==0x4445:name=text(data)
            if code==0x4446:
                props=data
                if typ==2 and (a:=u16(data,36)):
                    for j in range(u16(data,a+2)):
                        off=u16(data,a+4+2*j)
                        if not off:continue
                        for k in range(32):
                            sub=u16(data,a+off+2*k)
                            if not sub:continue
                            p=a+off+sub;n=u16(data,p+6)
                            seq[j,k]=list(unpack(str(n)+'H',data,p+8))
            if code==0x7f7f:objects[oid]=(name,typ,seq,props)
    if c==0x6666:
        p=4
        for j in range(u16(b,2)):
            h,t,flag,w,y,x1,y1,x2,y2,n=unpack('HHHHHhhhhI',b,p);p+=22
            images[h]=(w,y,x1,y1,t,b[p:p+n]);p+=n
        assert p==len(b)
    if c==0x6668:
        p=4
        for j in range(u16(b,2)):
            h,t,ms,hz,n=unpack('HHIIH',b,p);p+=14
            sounds[h]=(text(b[p:p+2*n]),ms);p+=2*n
        assert p==len(b)
    if c==0x2238:
        p=4
        for j in range(u32(b)):
            n=u16(b,p)*2;p+=2;name=text(b[p:p+n]).split('\\')[-1];p+=n
            size=u32(b,p);p+=4;subs[name]=bytes(b[p:p+size]);p+=size
def ids(i):return [x for a in objects[i][2].values() for x in a]
@lru_cache(40)
def pic(i):
    w,h,_,_,fmt,data=images[i]
    if fmt==5:return Image.open(io.BytesIO(data)).convert('RGBA')
    raw=zlib.decompress(data)
    if fmt==0:return Image.frombytes('RGBA',(w,h),raw)
    x=np.frombuffer(raw,'<u2').reshape(h,-1)[:,:w]
    if fmt==1:rgba=[(x>>j&15)*17 for j in (12,8,4,0)]
    elif fmt==2:rgba=[(x>>j&31)*255//31 for j in (11,6,1)]+[(x&1)*255]
    elif fmt==4:rgba=[(x>>11)*255//31,(x>>5&63)*255//63,(x&31)*255//31,x*0+255]
    else:raise ValueError(fmt)
    return Image.fromarray(np.stack(rgba,2).astype('u1'))
def sheet(name,items,cols=8,cell=(140,91)):
    ww,hh=cell
    result=Image.new('RGB',(ww*cols,hh*((len(items)+cols-1)//cols)),'#303034');pen=ImageDraw.Draw(result)
    for k,i in enumerate(items):
        im=pic(i).copy();im.thumbnail((ww-3,hh-15))
        x,y=k%cols*ww,k//cols*hh
        result.paste(im,(x,y),im);pen.text((x,y+hh-14),str(i)+' '+str(images[i][:2]),fill='white')
    result.save(work/(name+'.png'))
def inventory():
    print(len(images),len(sounds),len(objects),len(frames),Counter(q[1] for q in objects.values()))
    print('missing',set(x for i in objects for x in ids(i))-images.keys())
    for i,(name,inst,f)in enumerate(frames):
        out=[]
        for a,b,x,y,t,h,l,z in inst:
            label,typ,seq,props=objects[b];imgs=ids(b)
            out.append(f'{l:2} {b:4} {x:5} {y:5} {label:28} {typ:2} {len(imgs):4} '+(' '.join(map(str,imgs[:6]))+' '+str(images[imgs[0]][:4]) if imgs and imgs[0]in images else ''))
        (work/f'f{i}.txt').write_text('\n'.join(out),'utf8')
        print(i,name,len(inst))
    (work/'objects.txt').write_text('\n'.join(f'{i:4} {t:2} {name:36} {len(ids(i))} '+str(ids(i)[:12]) for i,(name,t,s,_)in sorted(objects.items())),'utf8')
    (work/'sounds.txt').write_text('\n'.join(f'{i:3} {name} {ms}' for i,(name,ms)in sorted(sounds.items())),'utf8')
    for name,b in subs.items():
        if '_ru-' in name or '_en-' in name:(work/name).write_bytes(b)
    for t in range(6):
        li=[i for i in images if images[i][4]==t]
        if not li:continue
        for i in li[:3]:
            w,h,_,_,fmt,raw=images[i]
            print(i,fmt,w,h,len(zlib.decompress(raw))/h if fmt!=5 else 0)
    sheet('sample',[h for t in range(6)for h in [i for i in images if images[i][4]==t][:16]])
if __name__=='__main__':inventory()
