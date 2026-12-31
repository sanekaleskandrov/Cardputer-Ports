"""Fit radar guidance to walkable cells of the baked world, including the low layer under bridges."""
from pathlib import Path
import struct
import numpy as np
from scipy import ndimage, sparse
from scipy.sparse.csgraph import dijkstra
root=Path(__file__).resolve().parent
out=root/'BinDeck/Games/SA2'
data=(out/'state.bin').read_bytes()
offsets=np.frombuffer(data,'<u4',16385,508)
def guide(start,end,margin,vehicle,bridges=False,via=None):
    if via:
        # Respect the starting heading in the station parking bay and alley.
        a=guide(start,via,40,vehicle,bridges)
        b=guide(via,end,margin,vehicle,bridges)
        n,m=[struct.unpack_from('<I',p)[0] for p in (a,b)]
        assert n+m-1<=384
        return (struct.pack('<I',n+m-1)+a[4:4*n]+b[4:4+4*m]).ljust(2048,b'\0')
    x0,y0=np.minimum(start,end)-margin
    width,height=abs(np.subtract(end,start))+2*margin+1
    xs,ys=np.meshgrid(np.arange(x0,x0+width),np.arange(y0,y0+height))
    cells=offsets[((ys+3072)//48)*128+(xs+3072)//48]
    h=np.frombuffer(data,'u1')[cells+128+(ys%48)*48+xs%48]
    f=np.frombuffer(data,'<f4')
    z=np.where(h,f[cells//4+2]+(h.astype(float)-1)*f[cells//4+3],-200.)
    if bridges:
        # A low canal bed and a higher road can share the same XY. Plan
        # over the vehicle links, while the runtime selects by approach Z.
        for j in range((y0+3072)//48-1,(y0+height+3072)//48+2):
            for i in range((x0+3072)//48-1,(x0+width+3072)//48+2):
                p=offsets[j*128+i]
                if p==offsets[j*128+i+1]:continue
                base,step,n=struct.unpack_from('<ffI',data,p+8)
                for a,b,c,d,e,g,car,_ in struct.iter_unpack('<8B',data[p+4992:p+4992+8*n]):
                    if not car:continue
                    x=i*48-3112-x0+a*.5;y=j*48-3112-y0+b*.5
                    dx=(d-a)*.5;dy=(e-b)*.5
                    region=np.s_[max(0,int(min(y,y+dy))-5):max(0,int(max(y,y+dy))+6),
                                 max(0,int(min(x,x+dx))-5):max(0,int(max(x,x+dx))+6)]
                    u=xs[region]-x0+.5-x;v=ys[region]-y0+.5-y
                    t=np.clip((u*dx+v*dy)/max(.01,dx*dx+dy*dy),0,1)
                    deck=base+step*(c+(g-c)*t)
                    mask=((u-t*dx)**2+(v-t*dy)**2<4.5**2)&(deck>z[region]+1.25)
                    z[region][mask]=deck[mask]
    # Prefer broad, level paths over narrow shortcuts through yards.
    edge=ndimage.maximum_filter(z,3)-ndimage.minimum_filter(z,3)
    clearance=ndimage.distance_transform_edt((z>-50)&(edge<.9))
    cost=1+19/(1+clearance**2)+30*(edge>1.0)+vehicle*80*(clearance<2.1)
    ids=np.arange(z.size).reshape(z.shape)
    a=[];b=[];w=[]
    for dx,dy in [(1,0),(0,1),(1,1),(-1,1)]:
        p=ids[max(0,-dy):height-max(0,dy),max(0,-dx):width-max(0,dx)].ravel()
        q=p+width*dy+dx
        valid=(z.flat[p]>-50)&(abs(z.flat[p]-z.flat[q])<.95)
        p,q=p[valid],q[valid]
        a.append(p);b.append(q);w.append((cost.flat[p]+cost.flat[q])*np.hypot(dx,dy)/2)
    graph=sparse.csr_matrix((np.concatenate(w),(np.concatenate(a),np.concatenate(b))),shape=(z.size,z.size))
    def at(pt):return (pt[1]-y0)*width+pt[0]-x0
    distance,parent=dijkstra(graph,directed=False,indices=at(start),return_predecessors=True)
    k=at(end);assert np.isfinite(distance[k]),(start,end)
    points=[]
    while k>=0:
        points.append((x0+k%width+.5,y0+k//width+.5))
        k=parent[k]
    path=np.array(points[::-1]);path=path[list(range(0,len(path)-1,5))+[-1]]
    print(start,end,len(path),int(np.linalg.norm(np.diff(path,axis=0),axis=1).sum()),'m')
    assert len(path)<=384
    return (struct.pack('<I',len(path))+(path*2).astype('<i2').tobytes()).ljust(2048,b'\0')
if __name__=='__main__':
    journeys=[((2246,-1262),(2495,-1687),85,0),((971,-1109),(1644,-1052),150,0),
              ((1644,-1052),(2493,-1670),115,0),((2473,-1690),(2078,-1793),120,1),
              ((2508,-1667),(2301,-1755),90,1),((2300,-1764),(2284,-1646),80,0),
              ((2284,-1646),(2171,-1677),70,0),((2171,-1677),(2513,-1673),95,1),
              ((2508,-1672),(2404,-1892),95,1),((2396,-1918),(2513,-1673),110,1),
              ((2513,-1673),(2066,-1696),110,1),((2506,-1676),(2453,-2004),95,1),
              ((2453,-2004),(2066,-1696),120,1),((2071,-1705),(2245,-1664),110,0),
              ((2508,-1667),(2132,-1380),120,1),((2132,-1380),(2079,-1364),75,1),
              ((2079,-1364),(2102,-1288),75,1),((2102,-1288),(2161,-1266),75,1),
              ((2161,-1266),(1984,-1236),90,1),((1984,-1236),(2075,-1831),250,1),
              ((2075,-1831),(2507,-1671),120,1)]
    with (out/'routes.bin').open('wb') as fp:
        for r in journeys:fp.write(guide(*r))
        from assets import read
        for suffix,count in [('',926),('3',300)]:
            rail=np.array([list(map(float,s.split()[:3])) for s in read('data/paths/tracks'+suffix+'.dat').splitlines()[1:]])
            assert rail.shape==(count,3)
            fp.write(np.vstack((rail,rail[0])).astype('<f4').tobytes())
        from PIL import Image,ImageDraw
        # 2 m water cells, in individually addressable SD sectors.
        water=Image.new('I',(3072,3072),-32768);draw=ImageDraw.Draw(water)
        for row in read('data/water.dat').splitlines()[1:]:
            r=np.array(list(map(float,row.split()[:-1]))).reshape(-1,7)
            for ids in ((0,1,2),(1,3,2)) if len(r)==4 else [(0,1,2)]:
                draw.polygon([tuple(np.rint((r[i,:2]+3072)/2).astype(int)) for i in ids],round(r[0,2]*32))
        fp.seek(58368)
        fp.write(np.asarray(water,'<i2').reshape(192,16,192,16).transpose(0,2,1,3).tobytes())
        # New guides go after the existing rail and water sections.
        fp.write(guide((2508,-1667),(2764,-1979),140,1,True))
        fp.write(guide((2764,-1979),(2509,-1672),140,1,True))
        from assets import records,frames,world
        seats=np.zeros(212,'u1')
        for r in records('data/vehicles.ide',('cars',)):
            model=r[1].split()[0]
            nodes={name for _,_,name,_ in frames(world[model+'.dff'])}
            seats[int(r[0])-400]={'door_lr_dummy','door_rr_dummy'}<=nodes
        assert seats[92] and not seats[11]
        fp.write(np.packbits(seats,bitorder='little').tobytes())
        # 32 instants, two cars. In the original scene 154 starts half a
        # second before 153. Record XY in 1/8 m and the forward direction.
        from assets import text
        b=read('data/paths/carrec.img')
        tracks={}
        for i,j,h,k in struct.iter_unpack('<IHH24s',b[8:8+32*struct.unpack_from('<I',b,4)[0]]):
            if text(k) not in ('carrec153.rrr','carrec154.rrr'):continue
            rows=struct.iter_unpack('<I6x6b4x3f',b[i*2048:(i+(h or j))*2048])
            tracks[text(k)]=np.array([row for row in rows if row[7]])
        fp.write(bytes(512-27))
        for ms in range(0,32*132,132):
            for index in (153,154):
                path=tracks[f'carrec{index}.rrr']
                x,y,z,dx,dy=[np.interp(ms-(500 if index==153 else 0),path[:,0],path[:,v]) for v in (7,8,9,4,5)]
                fp.write(struct.pack('<hhhbb',round(x*8),round(y*8),round((z-.8)*8),round(dx),round(dy)))
        for trip in [
                ((2508,-1667),(2653,-2010),130,1,True),((2644,-2018),(1793,-1905),130,1,True),
                ((2075,-1689),(1532,-1673),220,1),((1532,-1673),(2454,-1285),220,1,False,(1660,-1731)),
                ((2471,-1286),(2301,-1505),130,0,True,(2498,-1276)),((2301,-1505),(783,-1631),220,1),
                ((2068,-1695),(2514,-1412),130,1,True)]:
            fp.write(guide(*trip))
        # SMOKE2's flight is scripted along the Jefferson staircase, not a road.
        import scm
        route=[(2472,-1402.32)]
        for pc,_,name,args in scm.listing(28):
            if name=='SET_LVAR_FLOAT' and 246<=pc<906:
                if (pc-246)%30==0:x=args[1]
                if (pc-246)%30==10:route.append((x,args[1]))
        assert len(route)==23
        chase=[route[0]]
        for a,b in zip(route,route[1:]):
            n=int(np.ceil(np.linalg.norm(np.subtract(a,b))/4))
            chase.extend(np.linspace(a,b,n+1)[1:])
        assert len(chase)<=384
        fp.write((struct.pack('<I',len(chase))+np.rint(np.array(chase)*2).astype('<i2').tobytes()).ljust(2048,b'\0'))
