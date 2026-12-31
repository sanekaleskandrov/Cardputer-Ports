"""Extract supplied multimedia and offline conversion inputs. No APK installation."""
from pathlib import Path
import os,sys,zipfile,hashlib,struct,zlib,shutil
from functools import lru_cache
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/side-tools'))
from PIL import Image,ImageDraw
import numpy as np
import UnityPy
root=Path(__file__).resolve().parent
work=Path(os.environ.get('TERRA_WORK','D:/GoldDeck-Work/terraria'))
dest=root/'BinDeck/Games/TER'
for path in (work,dest):path.mkdir(exist_ok=True,parents=True)
if __name__=='__main__' and len(sys.argv)>1:
    path=Path(sys.argv[1])
    with path.open('rb') as f:assert hashlib.file_digest(f,'sha256').hexdigest()=='5deffc33703f0ea1f87e8688cd7e66a76e6d235eae3262498e80447bf2add4a4'
    with zipfile.ZipFile(path) as apk:
        for n in ('data.unity3d','resources.resource'):
            with apk.open('assets/bin/Data/'+n) as src,(work/n).open('wb') as dst:shutil.copyfileobj(src,dst)
        for n,key in [('meta.dat','assets/bin/Data/Managed/Metadata/global-metadata.dat'),('logic.so','lib/arm64-v8a/libil2cpp.so')]:
            (work/n).write_bytes(apk.read(key))
env=UnityPy.load(str(work/'data.unity3d'))
assets=env.file.files['resources.assets'].objects
paths={k:v.m_PathID for obj in env.objects if obj.type.name=='ResourceManager' for k,v in obj.read().m_Container}
def obj(path):return assets[paths['content/'+path.lower()]].read()
def raw(name):return obj('packedimages/'+name).m_Script.encode('utf8','surrogateescape')
@lru_cache(12)
def page(name,num):
    p='packedimages/'+name+str(num+1)
    idx=np.asarray(obj(p).image)[:,:,3]
    h,w=idx.shape
    pal=np.asarray(obj(p+'_p').image)
    y,x=np.ogrid[:h,:w]
    stride=(w+255)//256
    im=pal[((y//256+1)*stride-1-x//256)%len(pal),idx]
    if 'content/'+p+'_a' in paths:im[:,:,3]=np.asarray(obj(p+'_a').image)[:,:,3]
    return Image.fromarray(im)
@lru_cache(16)
def table(group):return raw(group)
def sprite(group,name):
    group=group.lower()
    b=table(group);key=zlib.crc32((name.lower()+'.png').encode())
    p=b.find(struct.pack('<I',key))
    if p<0:raise KeyError(name)
    atlas,w,h,x,y,_,fw,fh=struct.unpack_from('<IHHHHHhh',b,p+4)
    im=page(group,atlas)
    if fw<0:return im.crop((x,y,x+w,y+h))
    result=Image.new('RGBA',(w,h))
    p+=23
    for j in range(0,h,fh):
        for i in range(0,w,fw):
            u,v,l,t,r,d=struct.unpack_from('<6h',b,p);p+=12
            if l>=0:result.paste(im.crop((x+l,y+t,x+r,y+d)),(i-u,j-v))
    return result
def sheet(group,names,cols=6,cell=(140,82),suffix=''):
    w,h=cell
    im=Image.new('RGB',(cols*w,((len(names)+cols-1)//cols)*h),'#333848')
    dr=ImageDraw.Draw(im)
    for i,name in enumerate(names):
        try:pic=sprite(group,name)
        except KeyError:continue
        x,y=i%cols*w,i//cols*h
        pic.thumbnail((w-2,h-15))
        im.paste(pic,(x,y),pic);dr.text((x,y+h-14),name,fill='white')
    im.save(work/(group+suffix+'.png'))
if __name__=='__main__':
    sheet('ui',['logo','logo2','heart','mana','inventory_back','inventory_back9'],3,(240,94))
    sheet('tiles',['tiles_'+str(i) for i in [0,1,2,4,5,6,7,9,30,53,59,80,147,161,23,25,57,58]],6,(150,120))
    sheet('item',['item_'+str(i)for i in [1,2,3,4,5,6,7,8,9,10,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,39,40,41,42,48,49,50,53,62,70,71,72,73,74,75,81,84,86,87,88,93,94,95,96,98,99,100,101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,123,128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146]],10,(78,56))
    sheet('npc',['npc_'+str(i)for i in [1,2,3,4,5,6,7,16,21,22,35,36,42,48,49,50,55,61,65,68]],10,(85,154))
    sheet('background',['background_'+str(i) for i in range(7,55)],6,(162,95))
    sheet('player',['player_0_'+str(i) for i in range(16)]+['player_hair_1','player_hair_2'],6,(130,156))
