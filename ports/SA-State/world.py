"""Compile all exterior IPLs, the SA paths and native materials into streamable cells."""
import subprocess,sys
from assets import *

def rooms():
    world.update(img('gta_int'))
    doors=[r for k in maps if k.endswith('.ipl') and k in files for r in records(k,('enex',)) if len(r)>=14]
    ext=[r for r in doors if int(r[11])==0]
    targets={r[13]:r for r in doors if int(r[11]) and r[13] not in ('""','null')}
    inst=[]
    for k in maps:
        if k.endswith('.ipl') and k in files:
            for r in records(k,('inst',)):
                if len(r)==11 and int(r[2])&255:
                    inst.append((int(r[0]),int(r[2])&255,np.array(list(map(float,r[3:10])))))
    for name,b in world.items():
        if not name.endswith('.ipl') or b[:4]!=b'bnry':continue
        n,at=struct.unpack_from('<I20xI',b,4)
        for r in struct.iter_unpack('<7f3i',b[at:at+40*n]):
            if r[8]&255:inst.append((r[7],r[8]&255,np.array(r[:7])))
    locations={}
    entries=[]
    for r in ext:
        key=r[13]
        if key not in targets:continue
        t=targets[key]
        x,y,z=map(float,t[7:10])
        if key not in locations:
            group=[(k,p) for k,area,p in inst if area==int(t[11]) and max(abs(p[:3]-[x,y,z]))<49]
            if not group:continue
            n=len(locations)
            center=np.array([(n%16)*336-2808,(n//16)*336-2808,24.])
            locations[key]=center
            for k,p in group:
                v=p.copy();v[:3]+=center-[x,y,z]
                yield k,v
        # Map icon / interaction and both ENEX headings. Keep the exit trigger
        # separate from CJ's interior spawn, in eighths of a metre.
        name=key.strip('"').upper()
        kind=next((k for prefix,k in [('BARBER',5),('FDPIZA',6),('FDCHICK',9),('FDBURG',10),
            ('CSCHP',17),('CS',11),('CLOTH',11),('LACS',11),('AMMUN',12),('GYM',13),
            ('TAT',14),('FD',16),('DINER',16),('LACRAK',18),('CARLS',2)] if name.startswith(prefix)),0)
        dx,dy=round((float(t[0])-x)*8),round((float(t[1])-y)*8)
        entries.append(struct.pack('<3f4h2bBx',*map(float,r[:3]),*map(int,locations[key][:2]),
                                   round(float(t[10])),round(float(r[10])),
                                   max(-127,min(127,dx)),max(-127,min(127,dy)),kind))
    print(len(locations),'rooms',len(entries),'outside doors')
    (out/'doors.bin').write_bytes(struct.pack('<4sI',b'DOR2',len(entries))+b''.join(entries))
def build():
    inside='--inside' in sys.argv
    target=out if not inside else root/'__pycache__'
    tmp=Path(os.environ['TEMP'])/'opencode'
    exe=tmp/('sa-rooms.exe' if inside else 'sa-world.exe')
    target.mkdir(parents=True,exist_ok=True)
    subprocess.run([tmp/'cru-zig/ziglang/zig.exe','c++','-std=c++17','-O3',f'-DINTERIOR={int(inside)}',root/'bake.cpp','-o',exe],check=True)
    with subprocess.Popen([exe],cwd=target,stdin=subprocess.PIPE) as proc:
        send=proc.stdin.write
        # Path links are a flat pool of (area, node) pairs after the navigation nodes.
        nodes={};segments=[];nav={}
        for i in range(0 if inside else 64):
            d=read(f'data/paths/nodes{i}.dat')
            n,c,w,m,l=struct.unpack_from('<5I',d)
            links=20+n*28+14*m
            for j in range(m):
                nav[i,j]=struct.unpack_from('<bbxB',d,20+n*28+14*j+8)
            for j in range(n):
                x,y,z,_,link,area,key=struct.unpack_from('<hhhHHHH',d,20+j*28+8)
                nodes[area,key]=(x,y,z)
                flags=struct.unpack_from('<I',d,20+j*28+24)[0]
                if flags&128:continue # water paths
                for k in range(flags&15):
                    target=struct.unpack_from('<HH',d,20+n*28+14*m+4*(link+k))
                    if (area,key)<target:
                        ref=struct.unpack_from('<H',d,links+4*l+768+2*(link+k))[0] if j<c else None
                        segments.append(((area,key),target,ref))
        lines=[]
        for a,b,ref in segments:
            if b not in nodes:continue
            flags=0
            if ref is not None:
                dx,dy,lanes=nav.get((ref>>10,ref&1023),(0,0,9))
                fwd,rev=lanes&7,(lanes>>3)&7
                if dx*(nodes[b][0]-nodes[a][0])+dy*(nodes[b][1]-nodes[a][1])<0:fwd,rev=rev,fwd
                if not (fwd or rev):fwd=rev=1
                flags=1+256*(min(3,fwd)+4*min(3,rev))
            lines.append((*nodes[a],*nodes[b],flags))
        print('Road lane pairs:',np.unique([x[-1]>>8 for x in lines],return_counts=True))
        send(struct.pack('<I',len(lines)))
        send(np.asarray(lines,'<i2').tobytes())
        print(len(nodes),'path nodes',len(lines),'links',flush=True)
        bank={}
        def tile(d,name,color):
            key=(d,name) if name else tuple(color)
            if key not in bank:
                im=txd(d).get(name) if name else None
                if im is None:
                    c=color if max(color)<248 else [161,150,144]
                    im=Image.new('RGBA',(8,8),tuple(c)+(255,))
                small=im.resize((16,16),Image.Resampling.LANCZOS)
                pal=small.convert('RGB').quantize(15,dither=Image.Dither.NONE)
                ids=np.where(np.asarray(small.getchannel('A'))<70,0,np.asarray(pal)+1).astype('u1')
                r,g,b=np.asarray(pal.getpalette()[:45],int).reshape(-1,3).T
                packed=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
                data=(ids[:,::2]|(ids[:,1::2]<<4)).tobytes()+bytes(2)+packed.astype('<u2').tobytes().ljust(30,b'\0')
                assert len(data)==160
                bank[key]=len(bank)
                send(struct.pack('<i',-1)+data)
            return bank[key]
        @lru_cache(1024)
        def load(name,d):
            result=[]
            for g in geometries(world[name+'.dff']):
                v,f,uv,m,mat,col=geometry(g)
                if not len(f) or not len(v):continue
                tex=np.asarray([tile(d,t,c) for t,c in mat])
                if max(m)>=len(tex) or f.max()>=len(v):continue
                night=sub(sub(g,3),0x253f2f9)
                def level(c,default):
                    if c is None:return np.full(len(f),default,dtype='i4')
                    brightness=c[:,:3].astype('i4')@[2,5,1]
                    return (brightness[f].sum(1)//24).astype('i4')
                day=level(col,96)
                dark=level(np.frombuffer(night,'u1',4*len(v),4).reshape(-1,4) if len(night)>=4+4*len(v) else None,28)
                result.append((v,f,uv,tex[m],day|(dark<<8)))
            return result
        total=0
        fmt=np.dtype([('v','<f4',(3,5)),('tex','<i4'),('illum','<i4')])
        for iid,p in (rooms() if inside else instances()):
            if iid not in ide:continue
            name,d=ide[iid]
            if name.startswith('lod') or name.endswith('_lod') or name+'.dff' not in world:continue
            road=any(w in name for w in ('road','street','freew','hiway','rd_', 'rdla','pavem','bridge')) and 'sign' not in name
            land=road or any(w in name for w in ('land','ground','grass','grnd','park','drain','glen','beach','pave','hill','mount','cunt'))
            tree=not (land or name.startswith('vegas')) and (
                any(w in name for w in ('bush','tree','palm','plant','bch_')) or name.startswith('veg_'))
            if ('alpha' in name and not tree) or 'seabed' in name:continue
            for v,idx,uv,m,illum in load(name,d):
                pos=v@rot(p[3:])+p[:3]
                if not np.isfinite(pos).all() or np.max(abs(pos))>5000:continue
                a=np.empty(len(idx),fmt)
                a['v']=np.column_stack([pos,uv])[idx]
                a['tex']=m
                a['illum']=illum
                send(struct.pack('<ii',len(a),0 if tree else 3 if road else 2 if land else 1))
                send(a.tobytes());total+=len(idx)
        print(total,'input triangles',len(bank),'materials',flush=True)
        send(struct.pack('<i',0));proc.stdin.close()
        if proc.wait():raise RuntimeError('Sector compiler failed')
    if inside:
        (target/'state.bin').replace(out/'inside.bin')
        return
    p=out/'radar.bin'
    Image.fromarray(np.frombuffer(p.read_bytes(),np.uint8).reshape(384,384)[::-1]*75).save(root/'state.png')
if __name__=='__main__':build()
