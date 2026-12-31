"""Timecycle keyframes and DFF 2DFX light sources, indexed on the world grid."""
from assets import *

def samples():
    rows=[]
    for line in read('data/timecyc.dat').decode('latin1').splitlines():
        line=line.split('//')[0].strip()
        if not line:continue
        values=list(map(float,line.split()))
        if len(values)==49:values[:1]=values[:1]*3
        assert len(values)==51
        rows.append(values)
    assert len(rows)==23*8
    return np.array(rows,'<f4').reshape(23,8,51)

@lru_cache(None)
def lamps(name):
    result=[]
    for g in geometries(world.get(name+'.dff',b'')):
        fx=sub(sub(g,3),0x253f2f8)
        if len(fx)<4:continue
        off=4
        for i in range(struct.unpack_from('<I',fx)[0]):
            if off+20>len(fx):break
            x,y,z,kind,size=struct.unpack_from('<3fII',fx,off);off+=20
            data=fx[off:off+size];off+=size
            if kind!=0 or len(data)<76:continue
            r,g,b,alpha,far,radius,corona,shadow=struct.unpack_from('<4B4f',data)
            if not alpha or not max(r,g,b) or corona<=0:continue
            result.append((np.array([x,y,z]),(r,g,b),corona,radius))
    return result

if __name__=='__main__':
    bins=[[] for _ in range(128*128)]
    for iid,p in instances():
        if iid not in ide:continue
        name,d=ide[iid]
        if name.startswith('lod'):continue
        for local,col,size,radius in lamps(name):
            x,y,z=local@rot(p[3:])+p[:3]
            i,j=int((x+3072)//48),int((y+3072)//48)
            if 0<=i<128 and 0<=j<128 and -100<z<850:
                bins[j*128+i].append((radius+size,x,y,z,col,size,radius))
    with (out/'light.bin').open('wb') as f:
        f.write(samples().tobytes())
        moon=dict(textures(read('models/particle.txd')))['coronamoon']
        f.write(moon.convert('L').resize((16,16)).tobytes())
        offsets=[];f.seek(38400+4*16385)
        total=0
        for lights in bins:
            offsets.append(f.tell())
            for _,x,y,z,(r,g,b),s,rad in sorted(lights,reverse=True)[:24]:
                f.write(struct.pack('<hhhHBB',round(x*8),round(y*8),round(z*8),
                                    (r>>3)<<11|(g>>2)<<5|(b>>3),min(255,round(s*16)),min(255,round(rad*4))))
                total+=1
        offsets.append(f.tell());f.seek(38400);f.write(np.array(offsets,'<u4').tobytes())
        print('23 timecycles, 8 keys each;',total,'world lights')
