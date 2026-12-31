"""Read only named game content, never load the APK as an application."""
from pathlib import Path
import os,sys,struct,zipfile,io
import lz4.block
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parent
sd=root/'BinDeck/Games/SDV'
work=Path(os.environ['TEMP'])/'opencode/stardew'
for d in (sd,work):d.mkdir(parents=True,exist_ok=True)
apk=Path(os.environ['SDV_APK']) if 'SDV_APK' in os.environ else next(Path('D:/Downloads').glob('*/Stardew Valley-1.6.15.3-*.apk'))
z=zipfile.ZipFile(apk)
names={s[15:-4].lower():s for s in z.namelist() if s.startswith('assets/Content/') and s.endswith('.xnb')}
class Reader(io.BytesIO):
    def unpack(self,fmt):
        return struct.unpack('<'+fmt,self.read(struct.calcsize('<'+fmt)))
    def i(self):return self.unpack('i')[0]
    def byte(self):return self.read(1)[0]
    def vi(self):
        v=0
        for i in range(5):
            n=self.byte();v|=(n&127)<<(7*i)
            if n<128:return v
        raise ValueError('bad length')
    def string(self):return self.read(self.vi()).decode()
    def s(self):return self.read(self.i()).decode()
def xnb(name):
    b=z.read(names[name.lower()])
    assert b[:3]==b'XNB' and b[5] in (0,64)
    r=Reader(lz4.block.decompress(b[10:]) if b[5] else b[10:])
    r.types=[(r.string(),r.i())[0] for _ in range(r.vi())]
    assert r.vi()==0 and r.vi()==1
    return r
def pic(name):
    r=xnb(name)
    fmt,w,cw,h,ch,levels,n=r.unpack('i4Hii')
    assert fmt==0 and n==w*h*4,(name,fmt,w,h,n)
    im=Image.frombytes('RGBA',(w,h),r.read(n))
    return im.crop((0,0,cw or w,ch or h))
if __name__=='__main__':
    for name in sys.argv[1:]:
        r=xnb(name)
        if 'Texture' in r.types[0]:
            im=pic(name);print(name,im.size)
            im.save(work/(name.split('/')[-1]+'.png'))
        else:print(name,r.types[0][:80],r.read(290))
