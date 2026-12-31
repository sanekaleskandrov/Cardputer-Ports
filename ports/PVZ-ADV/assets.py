"""Read the bundled OBB and PopCap RSB v3 from the supplied 3190 XAPK."""
from pathlib import Path
from zipfile import ZipFile
from functools import lru_cache
import os,sys,struct,zlib,hashlib,io,re
from PIL import Image,ImageDraw,ImageFont,ImageEnhance
import numpy as np

root=Path(__file__).resolve().parent
work=Path(os.environ['TEMP'])/'opencode/pvz'
work.mkdir(exist_ok=True,parents=True)
out=root/'BinDeck/Games/PVZ'
out.mkdir(exist_ok=True,parents=True)
source=Path(sys.argv[1]) if len(sys.argv)>1 and sys.argv[1].endswith('.xapk') else next(Path('D:/Downloads').glob('*/com.ea.game.pvzfree_row_3190.xapk'))
with source.open('rb') as f:assert hashlib.file_digest(f,'sha256').hexdigest()=='bdc12ac195a26bbc76a31e27cccac9081b1c9354e3573ef4ac862a88b641c578'
with ZipFile(source) as x:
    for dest,name in [('main.apk','com.ea.game.pvzfree_row-3190.apk'),('arm.apk','config.arm64_v8a-3190.apk')]:
        if not (work/dest).exists():(work/dest).write_bytes(x.read(name))
apk=ZipFile(work/'main.apk')
obb=ZipFile(io.BytesIO(apk.read('assets/main.0.com.ea.game.pvzfree_row.obb')))
rsb=obb.read('main.rsb')
def ints(i,n=1):return struct.unpack_from('<%dI'%n,rsb,i)
head=ints(0,27)
assert head[:2]==(0x72736231,3)
def string(i):return rsb[head[26]+i:head[26]+i+250].split(b'\0')[0].decode('utf8')
groups={};regions={};sounds={}
for i in range(head[10]):
    pos=head[11]+head[12]*i
    key=rsb[pos:pos+128].split(b'\0')[0].decode()
    groups[key]=ints(pos+128,19)
def entries(key):
    base=groups[key][0];size,off=ints(base+72,2)
    prefixes={};i=0
    while i<size:
        path=prefixes.get(i,'')
        while True:
            t=ints(base+off+i)[0];i+=4
            if t>>8:prefixes[(t>>8)*4]=path
            if not t&255:break
            path+=chr(t&255)
        kind,offset,length=ints(base+off+i,3);i+=12
        idx=-1
        if kind:idx=ints(base+off+i)[0];i+=20
        yield path,offset,length,idx
p=head[24]
for i in range(head[13]):
    _,count,_=ints(p,3);p+=12
    for j in range(count):
        scale,lang,key,n=ints(p,4);p+=16
        offsets=ints(p,n);p+=4*n;key=string(key)
        if scale!=480 or (lang and not key.endswith('_ENUS')):continue
        paths={path.rsplit('.',1)[0]:idx for path,start,size,idx in entries(key)}
        for val in offsets:
            _,_,_,info,num,path,_=ints(head[25]+val,7)
            if not info:continue
            name=string(num).split('|')[0]
            _,_,_,_,x,y,w,h,rows,cols,parent=struct.unpack_from('<10HI',rsb,head[25]+info)
            idx=paths.get(string(path).upper(),0)
            regions[name]=(key,idx,(x,y,x+w,y+h) if parent else None,rows,cols)
@lru_cache(None)
def texture(key,index):
    v=groups[key];start=v[0]+v[9]
    raw=zlib.decompress(rsb[start:start+v[10]])
    off=next(a for n,a,b,i in entries(key) if i==index)
    w,h,_,t=ints(head[22]+(index+v[-1])*head[23],4)
    m=np.frombuffer(raw,'<u2',w*h,off).reshape(h,w)
    if t>=20:m=m.reshape(h//32,w//32,32,32).transpose(0,2,1,3).reshape(h,w);t-=20
    if t==1:rgba=[(m>>k&15)*17 for k in (12,8,4,0)]
    elif t==2:rgba=[(m>>11)*255//31,(m>>5&63)*255//63,(m&31)*255//31]
    elif t==3:rgba=[(m>>k&31)*255//31 for k in (11,6,1)]
    else:raise ValueError((key,t))
    return Image.fromarray(np.stack(rgba,2).astype('u1')).convert('RGBA')
def image(name):
    key,idx,box,rows,cols=regions['IMAGE_'+name]
    a=texture(key,idx)
    return a.crop(box) if box else a.copy()
def samples():
    v=groups['LoadingSounds_Sounds'];start=v[0]+v[5]
    for path,a,n,i in entries('LoadingSounds_Sounds'):
        yield path.split('\\')[-1].split('.')[0].lower(),rsb[start+a:start+a+n]
if __name__=='__main__':
    print(len(regions),[k for k in regions if 'LOGO' in k])
    print([k for k,b in samples()])
    sheet=Image.new('RGB',(800,640),'#567349')
    for i,k in enumerate(['CACHED_PLANT_%02d'%j for j in range(49)]+['CACHED_ZOMBIE_%02d'%j for j in range(26)]+['TOMBSTONES','SCARY_POT','SEEDPACKETS','BRAIN','CACHED_MOWER_0']):
        im=image(k);im.thumbnail((78,77));sheet.paste(im,((i%10)*80,i//10*80),im)
        if i>=75:print(k,regions['IMAGE_'+k],image(k).size)
    sheet.save(work/'sheet.png')
    for i,n in enumerate(['1','2','3','4','5','6BOSS','_GREENHOUSE']):
        image('BACKGROUND'+n).save(work/('lawn%d.png'%i))
