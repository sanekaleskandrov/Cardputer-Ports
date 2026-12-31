from source import *
from scenes import scenes

def store(out,i,im):
    assert 0<=i<3200 and im.width<=240 and im.height<=135
    r,g,b,a=np.asarray(im,dtype='uint16').transpose(2,0,1)
    pix=np.where(a<85,0,np.maximum(1,(r>>3)<<11|(g>>2)<<5|(b>>3))).astype('>u2')
    out.write(bytes(-out.tell()%512));pos=out.tell();out.write(pix.tobytes())
    out.seek(i*8);out.write(struct.pack('<IHH',pos,*im.size));out.seek(0,2)

def graphics():
    icons=set(i for k in (679,763,772,773)for i in ids(k))-{914}
    actors={j for i,(name,*_) in objects.items() if name.startswith('propStageCharsSprite')for j in ids(i)}
    sprites={1850,1924,1925,1929,1947,404,1083,1250,1229,2364,2373,2404,2061,2152,2206,2222,2019,2135,2027,2270,1174,1193,1245,2370,1254}
    with (dest/'art.bin').open('wb') as out:
        out.write(bytes(3200*8))
        for i in sorted(images):
            im=pic(i);w,h=im.size
            scale=min(1.,240/w,135/h)
            if w<=600 and h<=500:scale=min(scale,.55)
            if i in icons:scale=min(scale,49/max(w,h))
            if i in actors:scale=min(scale,36/max(w,h))
            if i in [31,390,388,389,231,237,289,275,281,280,283,259,257,286,267,270,258,527,939,938,387,246,165,276,225,553,552,945,2427,1959,2295,1947,1852,1854,150,554] or 367<=i<=384:
                scale=min(scale,.14)
            if i in [1552,1563,1565,1567,1906,1340,2503,2504,2486,1787]:
                scale=min(scale,.2)
            if i in [137,200,201,634,130,131,16,986,537,1439,1440,1441,1591,787,788,1661,1662,1227,1590,1851,525,166,392,1155,420,422,1462,543,765,1738,1824,1828,1835,1842,1521,1990,554,1594,1853,2032,2024,2028,1652,2036]:
                scale=min(scale,.15)
            if i in sprites:scale=min(scale,36/max(w,h))
            if i in (226,243):scale=min(scale,146/w)
            if i in (1603,1604,1605,1606):scale=74/w
            if i in (710,711,712,713,714,715):scale=86/w
            if i in (791,792,2566,789):scale=min(scale,110/w,83/h)
            im=im.resize((max(1,round(w*scale)),max(1,round(h*scale))),Image.Resampling.LANCZOS)
            if images[i][4] in (4,5):im=im.point([round(255*(q/255)**.8) for q in range(256)]*3+list(range(256)))
            store(out,i,im)
        used=set(images)
        for i,im in scenes():
            assert i not in used
            used.add(i);store(out,i,im)
        print('Images',len(used),out.tell())
def audio():
    import soundfile as sf
    from scipy.signal import resample_poly
    with (dest/'audio.bin').open('wb') as out:
        out.write(bytes(512*8))
        for i in sorted(sounds):
            path,=work.glob(f's{i:04d}.*')
            a,hz=sf.read(path,dtype='float32',always_2d=True)
            a=resample_poly(a.mean(1),8000,hz)
            out.write(bytes(-out.tell()%512));pos=out.tell()
            out.write(np.clip(a*126,-127,127).astype('i1').tobytes())
            out.seek(i*8);out.write(struct.pack('<II',pos,len(a)));out.seek(0,2)
        print('Audio',len(sounds),out.tell())
if __name__=='__main__':
    if '--audio' in sys.argv:audio()
    else:graphics()
