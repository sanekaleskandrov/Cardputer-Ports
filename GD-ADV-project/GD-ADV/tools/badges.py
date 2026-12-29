"""Compact extra creator-menu art from the supplied APK into a single palette."""
import hashlib,plistlib,re,zipfile
from pathlib import Path
from PIL import Image,ImageFilter
from convert import Assets,SHA,array,R

def build(apk,output):
    assert hashlib.sha256(apk.read_bytes()).hexdigest()==SHA
    with zipfile.ZipFile(apk) as z:
        art=Assets(z)
        for path in z.namelist():
            if re.fullmatch(r'assets/(GJ_GameSheet\w*|GJ_LaunchSheet|GJ_ShopSheet\w*|GJ_PathSheet)-hd.plist',path):
                for key,frame in plistlib.loads(z.read(path).strip())['frames'].items():
                    art.frames[key]=(path[7:-9],frame)
        spec=[(f'pathIcon_{i:02}',21) for i in range(1,11)]
        spec.extend((f'chest_0{i}_0{frame}',23+4*(i-1)) for i in (1,2) for frame in (1,2,3))
        spec.extend(('GJ_'+key+'Icon',12) for key in
                    ['sDownload','sLike','sTrending','sRecent','sMagic','sStars','featured','sSave','search'])
        pixels=[]
        info=[]
        for key,width in spec:
            im=art.frame(key)
            scale=width/max(im.size)
            im=im.resize(tuple(max(1,round(n*scale)) for n in im.size),R)
            alpha=im.getchannel('A')
            im=im.filter(ImageFilter.UnsharpMask(radius=.8,percent=104,threshold=3))
            im.putalpha(alpha)
            info.append((len(pixels),*im.size))
            pixels.extend(im.get_flattened_data())
        sheet=Image.new('RGB',(len(pixels),1))
        sheet.putdata([(r,g,b) if a>90 else (0,0,0) for r,g,b,a in pixels])
        indexed=sheet.quantize(colors=255,dither=Image.Dither.NONE)
        colors=indexed.getpalette()
        pal=[0]+[(colors[i]&248)<<8|(colors[i+1]&252)<<3|(colors[i+2]>>3) for i in range(0,len(colors),3)]
        indexes=[k+1 if p[3]>90 else 0 for k,p in zip(indexed.get_flattened_data(),pixels)]
        with output.open('w') as f:
            print('// Generated from the provided menu sprites by tools/badges.py.',file=f)
            array(f,'static const uint16_t badgeColors[]',pal)
            array(f,'static const uint8_t badgeArt[]',indexes)
            array(f,'static const uint16_t badgeInfo[][3]',['{%d,%d,%d}'%r for r in info],6)
        print(len(spec),'sprites',len(indexes)+len(info)*6+len(pal)*2,'bytes')

if __name__=='__main__':
    import sys
    build(Path(sys.argv[1]),Path(__file__).resolve().parents[1]/'main/badges.inc')
