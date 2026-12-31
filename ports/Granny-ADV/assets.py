"""Convert the Unity meshes, material images, keyframes and audio from XAPK 93."""
from scene import *
import io,zlib,math
from scipy.signal import resample_poly
import soundfile as sf
import fmod_toolkit
def rgb565(pic):
    a=np.asarray(pic.convert('RGBA'),dtype=np.uint16)
    r,g,b,alpha=a.transpose(2,0,1)
    return np.where(alpha<64,0,np.maximum(1,((r>>3)<<11)|((g>>2)<<5)|(b>>3))).astype('>u2').tobytes()
def tile(pic,w,h):
    return pic.resize((w,h),Image.Resampling.LANCZOS)
def caption(s):
    return re.sub('[^A-Z0-9 ._-]',' ',s.upper())[:31].encode('ascii')
class Bank:
    def __init__(self,name):
        self.out=open(dest/(name+'.bin'),'wb');self.out.seek(1024*8);self.rows=[]
    def add(self,data):
        assert len(self.rows)<1024
        self.rows.append((self.out.tell(),len(data)))
        self.out.write(data)
    def close(self):
        print(self.out.name,len(self.rows),self.out.tell(),flush=True)
        self.out.seek(0)
        for pair in self.rows:self.out.write(struct.pack('<II',*pair))
        self.out.close()
def fileset():
    for k in ['sharedassets2.assets','level2','level3','sharedassets3.assets','sharedassets1.assets','sharedassets0.assets','globalgamemanagers.assets','unity default resources','unity_builtin_extra']+sorted(p.name for p in work.iterdir() if len(p.name)==32 and '.' not in p.name):
        f=load(k)
        if hasattr(f,'objects'):yield k,f
def collect():
    catalog={k:[] for k in ['Mesh','AnimationClip','Texture2D']}
    b=Bank('textures');models=Bank('models');animations=Bank('motion')
    texdir=work/'textures';texdir.mkdir(exist_ok=True)
    meshes={}
    for i,t,r in renderers():
        if t[0]==2 and r.m_Materials and r.m_Materials[0].m_FileID==2:
            meshes.setdefault(t[1],mat(r.m_Materials[0].m_PathID)[0])
    for i in range(10154,10187):
        r=get(i);meshes.setdefault(r.m_Mesh.m_PathID,mat(r.m_Materials[0].m_PathID)[0])
    for key,f in fileset():
        for i,o in f.objects.items():
            typ=o.type.name
            if typ not in catalog:continue
            n=o.peek_name() or str(i)
            info=dict(file=key,id=i,name=n)
            if typ=='Texture2D':
                q=o.read();info.update(width=q.m_Width,height=q.m_Height)
                if q.m_Width*q.m_Height:
                    pic=q.image.convert('RGBA')
                else:
                    pic=Image.new('RGBA',(1,1));info.update(empty=True)
                if key=='sharedassets2.assets':
                    pic.save(texdir/f'{i}.png',compress_level=1)
                b.add(texturePlate(pic,n))
            elif typ=='Mesh':
                v,uv,parts,h=meshdata(o)
                faces=np.vstack(parts) if parts else np.zeros((0,3),'i4')
                assert len(v)<65536 and (not len(faces) or faces.max()<len(v))
                tex=meshes.get(i,0) if key=='sharedassets2.assets' else 0
                info.update(vertices=len(v),triangles=len(faces),texture=tex)
                if len(v):
                    v-=(v.max(0)+v.min(0))/2;v/=max(.001,np.linalg.norm(v,axis=1).max())
                data=struct.pack('<32sIII',caption(n),len(v),len(faces),tex)
                data+=np.round(v*16384).astype('<i2').tobytes()
                data+=np.round(np.clip(uv,-63,63)*512).astype('<i2').tobytes()
                models.add(data+faces.astype('<u2').tobytes())
            else:
                q=o.read()
                tracks,duration=curves(q)
                info.update(duration=duration,channels=len(tracks))
                frames=max(2,min(240,round(duration*15)+1))
                seq=sample(tracks,duration,frames)
                out=struct.pack('<32sHHf',caption(n),len(tracks),frames,duration)
                for (p,attr),vals in tracks.items():
                    out+=struct.pack('<IBB',p,attr,vals.shape[1]-1)
                animations.add(out+seq.astype('<f2').tobytes())
                if key=='sharedassets2.assets':
                    np.savez(work/f'clip{i}.npz',**{str(p)+'_'+str(a):v for (p,a),v in tracks.items()})
            catalog[typ].append(info)
    for bank in (b,models,animations):bank.close()
    (root/'catalog.json').write_text(json.dumps(catalog,ensure_ascii=False,indent=1),'utf8')
    (root/'counts.inc').write_text(''.join(f'constexpr int {k}Count={len(v)};\n'for k,v in catalog.items()),'utf8')
def curves(q):
    out={}
    if q.m_Legacy:
        for attr,g in enumerate((q.m_PositionCurves,q.m_RotationCurves,q.m_ScaleCurves,q.m_EulerCurves,q.m_FloatCurves),1):
            for j,c in enumerate(g):
                rows=[]
                for k in c.curve.m_Curve:
                    rows.append([k.time]+(quat(k.value) if attr==2 else [k.value] if attr==5 else xyz(k.value).tolist()))
                if rows:out[zlib.crc32(c.path.encode()),attr if attr!=5 else 5+j]=np.asarray(rows)
        return out,max([a[-1,0] for a in out.values()]+[0.])
    c=q.m_MuscleClip.m_Clip.data
    st=c.m_StreamedClip;d=c.m_DenseClip
    dur=q.m_MuscleClip.m_StopTime
    times=np.linspace(0,dur,max(2,min(240,round(dur*30)+1)))
    buf=np.array(st.data,dtype='<u4').tobytes();offset=0
    stream=[[] for _ in range(st.curveCount)]
    while offset<len(buf):
        t,n=struct.unpack_from('<fi',buf,offset);offset+=8
        for _ in range(n):
            idx,*coef=struct.unpack_from('<i4f',buf,offset);offset+=20
            stream[idx].append((t,*coef))
    channels=[]
    for keys in stream:
        x=np.asarray(keys)
        t,a,b,c1,e=x[np.maximum(0,np.searchsorted(x[:,0],times,side='right')-1)].T
        dt=np.where(t<0,0,times-t)
        channels.append(((a*dt+b)*dt+c1)*dt+e)
    if d.m_CurveCount:
        dense=np.array(d.m_SampleArray).reshape(-1,d.m_CurveCount)
        channels.extend(np.interp(times,np.arange(len(dense))/d.m_SampleRate+d.m_BeginTime,v) for v in dense.T)
    channels.extend(np.full(len(times),x) for x in c.m_ConstantClip.data)
    idx=0
    for j,b in enumerate(q.m_ClipBindingConstant.genericBindings):
        size=(4 if b.attribute==2 else 3) if b.typeID==4 else 1
        key=(b.path,b.attribute) if b.typeID==4 else (j,0)
        out[key]=np.column_stack([times,*channels[idx:idx+size]])
        idx+=size
    assert idx==len(channels),(q.m_Name,idx,len(channels))
    return out,dur
def sample(tracks,dur,frames):
    t=np.linspace(0,dur,frames)
    values=[np.interp(t,v[:,0],col) for v in tracks.values() for col in v.T[1:]]
    return np.column_stack(values) if values else np.empty((frames,0))
def texturePlate(pic,n):
    plate=Image.new('RGB',(240,135),(23,19,17))
    w,h=pic.size;s=min(240/w,135/h)
    if not pic.getbbox():pic.putalpha(255)
    pic=tile(pic,max(1,round(w*s)),max(1,round(h*s)))
    plate.paste(pic,((240-pic.width)//2,(135-pic.height)//2),pic)
    return struct.pack('<32sHH',caption(n),w,h)+rgb565(plate)
def menu():
    m=load('sharedassets1.assets')
    bank=Bank('art')
    for i in [23,9,8,21,32,31,49,53,39]:
        pic=m.objects[i].read().image.convert('RGBA')
        bank.add(rgb565(tile(pic,240,135)))
    for i,w,h in [(52,102,46),(7,60,26),(35,60,26),(34,58,26),(43,47,19),(57,45,20),(26,26,34),(40,21,26),(48,21,26),(56,21,20),(37,73,18),(17,48,16),(15,112,54),(6,112,54),(18,112,54),(22,112,54),(38,112,54),(51,25,25)]:
        pic=m.objects[i].read().image.convert('RGBA')
        pic=pic.crop(pic.getbbox());bank.add(struct.pack('<HH',w,h)+rgb565(tile(pic,w,h)))
    for i,w,h in [(7,58,57),(5,151,59),(5,151,59),(3,105,56),(6,27,27)]:
        pic=files[6].objects[i].read().image.convert('RGBA')
        bank.add(struct.pack('<HH',w,h)+rgb565(tile(pic,w,h)))
    from interface import panels
    panels(bank,m,rgb565)
    bank.close()
def audio():
    out=bytearray(512)
    ids=[63,62,64,59,1717,1754,67,1628,1615,1525,1601,1725,1589,1748,1745,1728,1644,1570,1734,1657,1715,1757,1690,1703,1576,1587,1592,1759,1729,1534,1517,1634,66,1542,1761,1737,1654]
    ids.extend([1770,1784,1800,1532,1530,1586,1567,1777,1771,1767,1760,1598,1572,1544,1780,1781,1546,1547,1545,1802,1562,1610,1774,1776,1647,1790,1783])
    for j,i in enumerate(ids):
        q=(files[4] if i<100 else lib).objects[i].read();r=q.m_Resource
        with (work/r.m_Source).open('rb') as f:f.seek(r.m_Offset);data=f.read(r.m_Size)
        wav=next(iter(fmod_toolkit.raw_to_wav(data,q.m_Name,q.m_Channels,q.m_Frequency).values()))
        a,hz=sf.read(io.BytesIO(wav),always_2d=True)
        a=resample_poly(a.mean(1),8000,hz)
        out+=bytes(-len(out)%512)
        struct.pack_into('<II',out,j*8,len(out),len(a))
        out+=np.clip(a*115/max(.001,max(abs(a))),-127,127).astype('i1').tobytes()
    (dest/'audio.bin').write_bytes(out)
    print('audio',len(out))
if __name__=='__main__':
    if '--menu' in sys.argv:menu()
    elif '--media' in sys.argv:menu();audio()
    else:collect()
