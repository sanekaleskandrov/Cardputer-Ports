"""Build sector-aligned image, subtitle and sound banks for the ADV."""
from events import *
import soundfile as sf
from scipy.signal import resample_poly
from PIL import ImageEnhance
from math import gcd
import json

def align(f):f.write(bytes(-f.tell()%512))
def graphics(h):
    with (out/'VIEWS.BIN').open('wb') as f:
        f.write(b'FNAF206A');align(f)
        print('struct ImageInfo {unsigned short block,w,h;short x,y;};\nconstexpr ImageInfo art[]={',file=h)
        for i in range(max(images)+1):
            if i not in images:
                print('{},',file=h);continue
            w,ht,x,y,typ,_=images[i]
            scale=3/16
            if i in (121,134,135,159,160,161,163,164,178,179,180,*range(107,119)):scale=.25
            if i in (42,50,54,71,72,73,74,75,76,77,78,79,200,201,204,205,475,481):scale=.265
            if i==24:scale=.39
            if i in (5,470,473):scale=.23
            if i in (306,302,330,332,333,334,335,336,481):scale=.31
            if i in (12,13,14,15,16,17,18,20):scale=.09375
            if i in (45,46,53,55,56,68,70,132):scale=.216
            if i in (59,60,233,387):scale=3/16
            size=tuple(max(1,round(z*scale)) for z in (w,ht))
            im=picture(i)
            assert im.size==(w,ht)
            im=im.resize(size,Image.Resampling.LANCZOS)
            if typ in [4,5] and w>100 and i not in (574,):
                im=im.point([round(255*(a/255)**.77) for a in range(256)]*3+list(range(256)))
            if typ==0 or ht<100:im=ImageEnhance.Sharpness(im).enhance(1.65)
            rgba=np.array(im,dtype='uint16');alpha=rgba[:,:,3]
            if typ==0:
                # Preserve fine lettering at 240px; black is the title's backdrop.
                rgba[:,:,:3]=(rgba[:,:,:3]*np.minimum(255,alpha*3//2)[:,:,None])//255
            a,b,c=rgba[:,:,:3].transpose(2,0,1)
            packed=((a>>3)<<11)|((b>>2)<<5)|(c>>3)
            packed[packed==1]=0
            packed[alpha<(18 if typ==0 else 115)]=1
            info=f.tell()//512,*size,round(x*scale),round(y*scale)
            print('{%d,%d,%d,%d,%d},'%info,file=h)
            f.write(packed.astype('<u2').tobytes());align(f)
        print('};',file=h)
        print('Images',len(images),f.tell())
    def array(name,seq):print('constexpr unsigned short '+name+'[]={'+','.join(map(str,seq))+'};',file=h)
    for k,j,name in [(60,1,'westDoor'),(61,1,'eastDoor'),(69,0,'monitor'),(164,0,'outage'),(59,0,'fan'),(9,0,'snow'),(53,0,'glitch')]:
        array(name,sequences(k)[j][3])
    array('rush',next(seq for j,d,r,seq in sequences(51) if j==51))
    array('nightLabel',[seq[0] for _,_,_,seq in sequences(46)])
    coords={i:(round(x*3/16),round(y*3/16))for _,i,x,y,*_ in placement(5)}
    cams=[75,76,85,77,78,79,80,81,82,83,84]
    for axis in (0,1):array('cam'+'XY'[axis],[coords[i][axis] for i in cams])
    for j in (0,1):array(['camOff','camOn'][j],[sequences(i)[j][3][0]for i in cams])
    print('constexpr int menuPos[][2]={'+','.join('{%d,%d}'%(round(x*3/16),round(y*3/16))for k in (12,13,20,24,34,33) for _,i,x,y,*_ in placement(3) if k==i)+'};',file=h)
    rules=dict((l,g)for l,p,flags,g in events(5))
    location={j:v[0] for j,d,r,v in sequences(87)}
    by_room={word(g[0][4][0][1],8):location[word(g[-1][4][0][1],0)] for l,g in rules.items() if 618<=l<=628}
    array('roomLabels',[by_room[i]for i in [1,2,99,3,22,33,4,42,5,6,7]])
    print('constexpr int levels[][4]={',file=h)
    for l in range(513,519):
        row={k:word(a[0][1],8) for test,t,op,k,a in rules[l] if not test and op==80}
        print('{%d,%d,%d,%d},'%tuple(row[k] for k in (120,97,105,110)),file=h)
    print('};',file=h)
    array('moveMs',[next(struct.unpack_from('<I',a[0][1])[0] for test,t,op,k,a in rules[l] if t==-4) for l in (388,386,387,389)])
    # Native room indices directly mirror the mobile movement targets.
    rooms=cams+[99,100,101,102,122]
    print('constexpr int exits[][2]={',file=h)
    for l in [*range(401,415),*range(438,451),*range(644,651)]:
        src=next(word(a[0][1],2)for test,t,op,k,a in rules[l] if t==2 and op==-4)
        dst=next(word(a[0][1],0)for test,t,op,k,a in rules[l] if t==2 and op==1)
        print('{%d,%d},'%(rooms.index(src),rooms.index(dst)),file=h)
    print('};',file=h)
    manifest={'scenes':[string(f[0x3335]) for f in frames],'audio':sounds,'animations':{str(k)+' '+names[k]:sequences(k) for k in objects if sequences(k)}}
    (root/'scenes.json').write_text(json.dumps(manifest,indent=1),encoding='utf8')

def soundbank(h):
    print('struct Clip {unsigned offset,length;};\nconstexpr Clip clips[]={',file=h)
    with (out/'AUDIO.PCM').open('wb') as f:
        for i in range(max(sounds)+1):
            if i not in sounds:print('{},',file=h);continue
            name=next(k for k in archive.namelist() if k.startswith(f'res/raw/s{i:04d}.'))
            x,r=sf.read(io.BytesIO(archive.read(name)),dtype='float32',always_2d=True)
            d=gcd(r,16000);x=resample_poly(x.mean(1),16000//d,r//d)
            x*=min(6.,.94/max(.001,np.max(np.abs(x))))
            print('{%d,%d},'%(f.tell(),len(x)),file=h)
            f.write(np.rint(x*127).clip(-127,127).astype('i1').tobytes());align(f)
        print('Audio',len(sounds),f.tell())
    print('};',file=h)

def subtitles(h):
    languages=[n.split('_')[1] for n in texts if n.endswith('_forced.txt')]
    forced=['13-ad','12-the end','14-the end 2','16-the end 3','68','73','piratecove','23','69','70','71','72']
    print('constexpr unsigned short tracks[][16]={',file=h)
    count=0
    with (out/'CAPTIONS.BIN').open('wb') as f:
        for lang in languages:
            fontName={'ja-JP':'msgothic.ttc','ko-KR':'malgunbd.ttf','zh-CHS':'msyhbd.ttc'}.get(lang,'ARIALNB.TTF')
            face=ImageFont.truetype('C:/Windows/Fonts/'+fontName,11)
            def sections(key):
                b=texts['subtitles_'+lang+'_'+key+'.txt'].decode('utf8').replace('\r','')
                return [(n.strip('/'),dict(re.findall(r'^(\w+)\s*=(.*)',a,re.M)))for n,a in re.findall(r'^\[([^]]+)\](.*?)(?=^\[|\Z)',b,re.M|re.S)]
            blocks=[];extra=dict(sections('forced'))
            for kind in ['voiceover1c','voiceover2a','voiceover3','voiceover4',*forced]:
                blocks.append(f.tell()//512)
                if kind in forced:
                    row=extra.get(kind,{})
                    lines=[(j*2300,(j+1)*2300,row.get(f'dat{j*2+1}',''),row.get(f'dat{j*2+2}',''))for j in range(int(row.get('steps',0)))]
                else:
                    entries=[r for n,r in sections(kind) if 'sta'in r]
                    lines=[(int(r['sta']),int(r.get('end',entries[j+1]['sta'] if j+1<len(entries) else int(r['sta'])+2900)),r.get('dat1',''),r.get('dat2','')) for j,r in enumerate(entries)]
                assert len(lines)<=84
                head=f.tell();f.write(bytes(512));index=bytearray()
                for start,end,a,b in lines:
                    if not a and not b:continue
                    img=Image.new('L',(224,24))
                    for j,line in enumerate((a,b)):
                        if not line:continue
                        x,y,r,t=face.getbbox(line);w=r-x
                        if not w:continue
                        strip=Image.new('L',(w,t-y))
                        ImageDraw.Draw(strip).text((-x,-y),line,font=face,fill=255)
                        strip=strip.resize((min(224,w),min(t-y,12)),Image.Resampling.LANCZOS)
                        img.paste(strip,((224-strip.width)//2,(j*12 if b else 6)+(12-strip.height)//2))
                    index.extend(struct.pack('<HHH',start//10,end//10,f.tell()//512))
                    a=np.asarray(img).ravel()>>4
                    f.write((a[::2]|a[1::2]<<4).tobytes());align(f);count+=1
                tail=f.tell();f.seek(head);f.write(index);f.seek(tail)
            print('{'+','.join(map(str,blocks))+'},',file=h)
        print('Captions',languages,count,f.tell())
    print('};',file=h)

if __name__=='__main__':
    with (root/'data.h').open('w',encoding='utf8') as h:
        graphics(h);soundbank(h);subtitles(h)
    if not (out/'NIGHT.SAV').exists():
        (out/'NIGHT.SAV').write_bytes(b''.join(b'FNAFADV1'+bytes([bank])+bytes(1024-9) for bank in range(2)))
