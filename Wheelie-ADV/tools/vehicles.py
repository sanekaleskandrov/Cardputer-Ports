"""Bake independent tinted layers; keep Unity axle, limb and trick anchors."""
from scene import *
import re,json,gc

def plane(m):
    return m[np.ix_([0,1,3],[0,1,3])]

parts='Thigh2 Shin2 Arm2 ForeArm2 Hand2 Body Head Thigh1 Shin1 Arm1 ForeArm1 Hand1'.split()
def bake(n):
    s=Scene(f'sharedassets{20+n}.assets')
    root=next(j for j in s.mat if s.name[j]=='Car'+str(n))
    inv=np.linalg.inv(s.mat[root])
    nodes={p.split('/',1)[1]:i for i,p in s.path.items() if p.startswith(s.name[root]+'/')}
    def pos(j):return plane(inv@s.mat[j])
    def transform(name):
        j=nodes[name]
        m=pos(j)
        return m[0,2],m[1,2],math.atan2(m[1,0],m[0,0])
    wheels=[]
    for k in ('WheelRear','WheelFront'):
        x,y,_=transform(k)
        d=s.part(nodes[k],'CircleCollider2D')
        wheels.extend((x,y,d['m_Radius']*np.linalg.norm(pos(nodes[k])[:2,0])))
    layers=[];wheel=1;tags=set()
    for path,j in nodes.items():
        if re.search('Trick|Ragdoll|BottomLight|Particle|Pipes/|LuggageBox',path):continue
        sprdata=s.sprite(j)
        if not sprdata:continue
        file,i,d=sprdata
        if file!='sharedassets1.assets':continue
        name=art()[0].objects[i].peek_name()
        if path.startswith(('WheelRear/','WheelFront/')):
            if m:=re.match('Wheel([0-9])',name):wheel=int(m[1])
            continue
        tag=1
        if m:=re.search('ColorPart([0-9]+)$',path):
            tag=min(19,int(m[1])+2)
            tags.add(tag-2)
        if 'Mirror' in path:tag=20
        if 'Carrier' in path:tag=21
        if 'Tail' in path:tag=22
        if 'Fender' in path:tag=23
        if 'FrontLight' in path:tag=24
        if 'Outline' in name:tag=-1
        layers.append((d['m_SortingOrder'],tag==-1,j,i,tag,d['m_FlipX'],d['m_FlipY']))
    # Keep the two wheel assemblies in the car's rest coordinates, with their
    # own tint masks. ShockRear can also live under Engine on the scooters.
    planes=[(Image.new('RGBA',(360,216)),Image.new('L',(360,216),1)) for _ in range(3)]
    for _,_,j,i,tag,fx,fy in sorted(layers):
        path=s.path[j].split('/')
        k=1 if 'ShockRear' in path else 2 if 'ShockFront' in path else 0
        dst,layer=planes[k]
        stamp(dst,layer,i,pos(j),tag,60,fx,fy)
    pixels=bytearray();cuts=bytearray();bounds=[]
    for dst,mask in planes:
        p=np.frombuffer(indexed(dst,mask,(120,72)),dtype='u1').reshape(72,120)
        y,x=np.where(p)
        if len(y):
            l,t,r,b=map(int,(x.min(),y.min(),x.max()+1,y.max()+1))
        else:l=t=r=b=0
        bounds.append([l,t,r-l,b-t])
        cuts.extend(struct.pack('<H4B',len(pixels),*bounds[-1]))
        pixels.extend(p[t:b,l:r].tobytes())
    poses=bytearray();counts=[]
    for who,cap in (('Driver',10),('Passenger',4)):
        names=[who+'Trick'+str(i) for i in range(cap) if who+'Trick'+str(i)+'/Body' in nodes]
        assert names
        counts.append(len(names))
        for i in range(cap):
            for part in parts:
                key=names[i%len(names)]+'/'+part
                x,y,a=transform(key)
                poses.extend(struct.pack('<hhh',round(x*1000),round(y*1000),round(a*1000)))
    raw=struct.pack('<6h4BI',*[round(v*1000) for v in wheels],*counts,wheel,int('Keskio' in nodes),sum(1<<i for i in tags))
    raw+=poses+cuts+pixels
    meta=dict(id=n,wheels=[round(float(i),3) for i in wheels],driver=counts[0],passenger=counts[1],
              tire=wheel,pedals='Keskio' in nodes,paint=sorted(tags),layers=bounds)
    assert 0.15<wheels[2]<1.5 and 0.15<wheels[5]<1.5 and wheels[3]-wheels[0]>1 and len(layers)>3,meta
    return raw,meta

def part(refs,entries,offset=0):
    dst=Image.new('RGBA',(108,108))
    layer=Image.new('L',dst.size,1)
    for off,tag in entries:
        if off not in refs:continue
        stamp(dst,layer,refs[off],np.array([[1,0,0],[0,1,offset],[0,0,1]]),tag,60)
    return indexed(dst,layer,(28,28))

def bluePart(name,blue,white,offset=0):
    """Keep the original blue/white clothing masks and contour ink on the default outfit."""
    dst=Image.new('RGBA',(108,108));layer=Image.new('L',dst.size,1)
    stamp(dst,layer,name,np.array([[1,0,0],[0,1,offset],[0,0,1]]),1,60)
    dst=dst.resize((28,28),Image.Resampling.LANCZOS)
    r,g,b,a=np.asarray(dst,dtype=np.int32).transpose(2,0,1)
    mask=(b>r+22)&(b>g+18)
    out=np.where(mask,blue*8+np.clip((b+12)//28,0,7),white*8+np.clip((r+g+b+36)//105,0,7))
    out[a<78]=0
    return out.astype('u1').tobytes()

def rider(female):
    refs=portrait_refs(female)
    result={}
    # Arrays on ResSpritesRiderMale / ResSpritesRiderFemale, in serialized order.
    for i,(shin,thigh) in enumerate(((52,104),(156,196),(236,276),(316,356),(396,436))):
        result['leg'+str(i)]=part(refs,[(704,2),(thigh,4),(thigh+12,5)] if i in (0,4) else [(704,2),(thigh,4)])
        result['leg'+str(i)]+=part(refs,[(692,2),(shin,4)]+([(64,5)] if i==0 else []),.44)
    for i in range(5):
        result['shoe'+str(i)]=part(refs,[(496+i*40,6),(520+i*40,1)],.44)
    for i,(start,end) in enumerate(zip((828,1012,1196,1392,1588,1784,1968),(1012,1196,1392,1588,1784,1968,2140))):
        body=b''
        for index,name in enumerate(('Arm','ForeArm','Hand','Body')):
            items=[]
            for off,j in refs.items():
                if not start<=off<end:continue
                label=art()[0].objects[j].peek_name()
                if label.startswith(name):
                    tag=2 if '-belly' in label or name=='Hand' else 5 if label.endswith('-1') else 3
                    items.append((off,tag))
            assert items,(female,start,name)
            body+=part(refs,items)
        result['top'+str(i)]=body
    starts=[i for i in refs if 2100<i<4100 and art()[0].objects[refs[i]].peek_name().startswith('Head') and art()[0].objects[refs[i]].peek_name().endswith('-0')]
    for i,(a,b) in enumerate(zip(starts,starts[1:]+[4100])):
        entries=[(off,7+(off-a)//12%4) for off in refs if a<=off<b and
                 art()[0].objects[refs[off]].peek_name().startswith('Head')]
        entries.append((max(o for o in refs if a<=o<b),1))
        result['head'+str(i)]=part(refs,entries)
    assert len(starts)==19,len(starts)
    for i in range(10):
        result['head'+str(19+i)]=part(refs,[(4856,2),(4124+i*16,11)])
    for i in range(11):
        result['hat'+str(i)]=part(refs,[(4284+i*52+k*12,7+k) for k in range(3)])
    if not female:
        result['leg0']=bluePart('LegBlue',4,5)+bluePart('ShinBlue-old',4,5,.44)
        result['shoe0']=bytes(784)
        result['head0']=bluePart('HeadBlue',7,8)
        result['top0']=bluePart('Arm',3,5)+bluePart('ForeArmBlue',3,5)+bluePart('Hand',3,3)+bluePart('BodyBlue',3,5)
    return result

def pipeImages():
    scene=Scene('sharedassets21.assets')
    inv=np.linalg.inv(scene.mat[next(j for j in scene.mat if scene.name[j]=='Car1')])
    b=objects('level1').objects[1322].get_raw_data()
    references={i:j for i in range(32,1381,4) if struct.unpack_from('<i',b,i)[0]==2 and
                (j:=struct.unpack_from('<q',b,i+4)[0]) in art()[0].objects and art()[0].objects[j].type.name=='Sprite'}
    res=[]
    for k in range(12):
        j=next(j for j,p in scene.path.items() if p.endswith('/Pipes/Pipe'+str(k)))
        ident=scene.part(j,'SpriteRenderer')['m_Sprite']['m_PathID']
        i=next(i for i,v in references.items() if v==ident)
        m=plane(inv@scene.mat[j])
        m[0,2]+=.9
        dst=Image.new('RGBA',(192,120));layer=Image.new('L',dst.size,1)
        for offset in range(i-64,i-4,12):
            if offset in references:
                id=references[offset];name=art()[0].objects[id].peek_name()
                if name.startswith('colorPart'):stamp(dst,layer,id,m,26+int(name[-1]),60)
        stamp(dst,layer,ident,m,-1,60)
        res.append(indexed(dst,layer,(48,30)))
    return res

def wheelImages():
    result={}
    for i in range(10):
        for t in range(2):
            key='Wheel'+str(i)+('OffRoad' if t else ('OffStreet' if i==5 else 'Street'))
            im=spr(key)[0]
            result['tire'+str(i*2+t)]=indexed(im,Image.new('L',im.size,1),(32,32))
    for i in range(14):
        im=spr('Rim'+str(i))[0]
        result['rim'+str(i)]=indexed(im,Image.new('L',im.size,25),(28,28))
    return result

if __name__=='__main__':
    catalog=[];shocks=[]
    for n in range(1,83):
        b,meta=bake(n)
        wheels=[]
        for o in objects(f'sharedassets{20+n}.assets').objects.values():
            if o.type.name!='WheelJoint2D':continue
            d=o.read_typetree();p=d['m_Suspension']
            wheels.append((d['m_Anchor']['x'],round(p['m_Frequency'],2),round(p['m_DampingRatio'],2),round(p['m_Angle'],2)))
        assert len(wheels)==2
        shocks.append([w[1:] for w in sorted(wheels)])
        catalog.append(meta)
        (work/f'bike{n}').write_bytes(b)
        if n%10==0:print('Bikes',n,flush=True);gc.collect()
    (work/'vehicles.json').write_text(json.dumps(catalog,indent=1))
    (work/'shocks.json').write_text(json.dumps(shocks))
    print('Pedal bikes',[m['id'] for m in catalog if m['pedals']])
    print('Longest rig',max((work/f'bike{k}').stat().st_size for k in range(1,83)))
