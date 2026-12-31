"""Read Clickteam's mobile image bank, object animations and frame placements."""
from pathlib import Path
import os,sys,struct,zlib,io,zipfile,hashlib,re
from PIL import Image,ImageDraw,ImageFont
import numpy as np
root=Path(__file__).resolve().parent
work=Path(os.environ['TEMP'])/'opencode/fnaf'
work.mkdir(exist_ok=True,parents=True)
out=root/'BinDeck/Games/FNAF'
out.mkdir(exist_ok=True,parents=True)
apk=Path(sys.argv[1]) if len(sys.argv)>1 and sys.argv[1].lower().endswith('.apk') else next(Path('D:/Downloads').glob('*/five-nights-at-freddy-s-2_0_6-polnaja-versija.apk'))
with apk.open('rb') as f:assert hashlib.file_digest(f,'sha256').hexdigest()=='1d9bcb7e2e75fbe0c1dfb0548dffa31561173b9bc326e317ba39af6f8e38dac2'
archive=zipfile.ZipFile(apk)
app=archive.read('res/raw/application.ccn')
assert app[:4]==b'PAMU'
def chunks(data,p):
    while p<len(data):
        i,flags,n=struct.unpack_from('<HHI',data,p);p+=8
        assert not flags and p+n<=len(data)
        yield i,data[p:p+n];p+=n
def word(v,p):return struct.unpack_from('<H',v,p)[0]
def string(v):return v.decode('utf-16le').rstrip('\0')
frames=[];objects={};names={};images={};sounds={};texts={}
for tag,b in chunks(app,16):
    if tag==0x3333:frames.append(dict(chunks(b,0)))
    if tag==0x2229:
        for i,v in chunks(b,4):
            if i==0x4444:k,typ=struct.unpack_from('<HH',v)
            if i==0x4445:names[k]=string(v)
            if i==0x4446:objects[k]=v
    if tag==0x6666:
        p=4
        for j in range(word(b,2)):
            i,typ,w,h,x,y,ax,ay,n=struct.unpack_from('<HIHHhhhhI',b,p);p+=22
            images[i]=(w,h,x,y,typ,b[p:p+n]);p+=n
        assert p==len(b)
    if tag==0x6668:
        p=4
        for j in range(word(b,2)):
            i,flags,dur,hz,n=struct.unpack_from('<HHIIH',b,p);p+=14
            sounds[i]=string(b[p:p+2*n]);p+=2*n
    if tag==0x2238:
        p=4
        for j in range(word(b,0)):
            n=word(b,p)*2;p+=2;name=string(b[p:p+n]).split('\\')[-1];p+=n
            size=struct.unpack_from('<I',b,p)[0];p+=4
            texts[name]=b[p:p+size];p+=size
def picture(i):
    w,h,x,y,typ,data=images[i]
    if typ==5:return Image.open(io.BytesIO(data)).convert('RGBA')
    buf=zlib.decompress(data)
    if typ==0:return Image.frombytes('RGBA',(w,h),buf)
    a=np.frombuffer(buf,'<u2').reshape(h,-1)[:,:w]
    if typ==4:return Image.frombytes('RGB',(w,h),a.tobytes(),'raw','BGR;16').convert('RGBA')
    assert typ==1
    return Image.fromarray(np.stack([((a>>j)&15)*17 for j in (12,8,4,0)],axis=2).astype('u1'))
def sequences(k):
    v=objects[k]
    if v[46:50]!=b'SPRI':return []
    p=word(v,36);result=[]
    if not p:return []
    for j in range(word(v,p+2)):
        off=word(v,p+4+j*2)
        if not off:continue
        for d in range(32):
            q=word(v,p+off+d*2)
            if not q:continue
            pos=p+off+q
            low,high,repeat,back,n=struct.unpack_from('<BBHHH',v,pos)
            ids=struct.unpack_from('<%dH'%n,v,pos+8)
            result.append((j,d,high,ids))
    return result
def placement(f):
    b=frames[f].get(0x3338)
    if not b:return []
    return [struct.unpack_from('<HHiiHHHH',b,4+j*20) for j in range(word(b,0))]
if __name__=='__main__':
    print(len(images),len(objects),len(frames),len(sounds),list(texts)[:12])
    with (work/'objects.txt').open('w',encoding='utf8') as f:
        for k,v in objects.items():print(k,names.get(k),v[46:50],sequences(k),file=f)
    with (work/'layout.txt').open('w',encoding='utf8') as f:
        for j,frame in enumerate(frames):
            print('Scene',j,string(frame[0x3335]),file=f)
            for a,k,x,y,u,t,r,l in placement(j):print(k,names.get(k),x,y,u,t,r,l,file=f)
    for a in range(0,630,120):
        pic=Image.new('RGB',(1200,12*86),'#414050');d=ImageDraw.Draw(pic)
        for i in range(a,a+120):
            if i not in images:continue
            im=picture(i);w,h=im.size;im.thumbnail((118,67))
            x=i%10*120;y=(i-a)//10*86
            pic.paste(im,(x,y),im);d.text((x,y+68),f'{i} {w}x{h}',fill='white')
        pic.save(work/f'bank{a}.jpg',quality=95)
