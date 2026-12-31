from pack import *

def variants(k):
    # Some prefabs consist only of primitive shapes or switchable, hidden parts.
    frames=[];pieces=[]
    for j,(p,n,o,v)in enumerate(scene(k)):
        t=(frames[p] if 0<=p<j else np.eye(4))@matrix(v.get('transform'))
        frames.append(t);m=v.get('mesh')
        if isinstance(m,str):m=resource(m)
        if not m:continue
        if m['type']=='ArrayMesh':
            for h,s in enumerate(m['_surfaces']):
                mat=v.get('surface_material_override/'+str(h),'')
                pieces.append(piece(s,t,mat if isinstance(mat,str)else '',n))
        else:
            pts,f=primitive(m)
            pieces.append((pts@t[:3,:3].T+t[:3,3],f,np.array([161,139,112])))
    return pieces

def assemble(k,xf=None,depth=0,joints=None,joint=0):
    if xf is None:xf=np.eye(4)
    if k.endswith('.glb'):k=one('/'+re.escape(k.split('/')[-1])+r'-.*\.scn$')
    data=resource(k)['_bundled']
    paths={'':xf};parts=[]
    if 'base_scene' in data:
        base=data['variants'][data['base_scene']]
        if base.endswith('/bus02.glb'):
            # The truck inherits a GLB containing several bodies and the
            # disconnected trailer. The derived scene selects its own panels.
            raw=scene(one('/bus02.glb-.*scn$'))
            overrides={n:v for p,n,o,v in scene(k) if p==0}
            transforms=[]
            for p,n,o,v in raw:
                over=overrides.get(n,{})
                t=(transforms[p] if p>=0 else xf)@matrix(over.get('transform',v.get('transform')))
                transforms.append(t)
                m=over.get('surface_material_override/0')
                if not isinstance(m,str) or not over.get('visible',True) or 'mesh' not in v:continue
                if re.search('glass|uveg|invisible',m,re.I):continue
                for surface in v['mesh']['_surfaces']:
                    a=piece(surface,t,m,'bus02/'+n)
                    if a:parts.append(a if joints is None else (*a,joint))
        else:parts,paths=assemble(base,xf,depth+1,joints,joint)
    own=model(k,xf)
    parts+=own if joints is None else [(*a,joint)for a in own]
    names=[]
    for j,(p,n,o,v)in enumerate(scene(k)):
        parent=data['node_paths'][p&0x3fffffff] if p>=1<<30 else names[p] if p>=0 else ''
        name='/'.join(filter(None,[parent,n])) if j else ''
        names.append(name)
        tr=paths.get(parent,xf)@matrix(v.get('transform'))
        paths[name]=tr
        if o and o.endswith('.tscn') and depth<5 and v.get('visible',True):
            tag=joint
            if joints is not None and not tag and len(joints)<24 and 'keep_awake' not in o:
                kind=next((i for i,r in enumerate(['fldoor','hood','trunk','wheel|felnitire|defhubfeher','engine','coolant'],1)
                           if re.search(r,n,re.I)),0)
                if kind:
                    tag=len(joints);joints.append((kind,tr[:3,3].copy()))
            more,subs=assemble(o,tr,depth+1,joints,tag)
            parts+=more
            paths.update({name+'/'+path:m for path,m in subs.items()if path})
    return parts,paths

def strut(a,b,r):
    """Keep the original endpoints of narrow bike rods at LCD resolution."""
    a,b=np.array(a),np.array(b)
    axis=b-a;axis/=np.linalg.norm(axis)
    u=np.cross(axis,[0.,0.,1.]);u*=r/np.linalg.norm(u)
    v=np.cross(axis,u)
    points=np.array([p+offset for p in (a,b) for offset in (u,v,-u,-v)])
    faces=[]
    for i in range(4):
        j=(i+1)%4;faces.extend([(i,j,j+4),(i,j+4,i+4)])
    return points,np.array(faces),np.array([115.,109.,96.]),'rod','steel',0

def supports(name,parts):
    if name.startswith('bike'):
        for v,f,c,tag,m,j in list(parts):
            if tag.lower().endswith('mirrorbot'):
                parts.append(strut(v[v[:,1].argmin()],v[v[:,1].argmax()],.023))
            if tag.endswith(('/metals','/steering rod')):
                left,right=v[v[:,0].argmin()],v[v[:,0].argmax()]
                top=(left+right)*.5
                parts.append(strut(left,right,.034))
                parts.append(strut(v[v[:,1].argmin()],top,.033))
    if name=='bus01_full':
        # Flexible concertina between the two halves, drawn by a script on PC.
        for i in range(9):
            v,f=primitive({'type':'BoxMesh','size':(2.33 if i%2 else 2.26,2.4,.13)})
            parts.append((v+[0,.78,(i-4)*.125],f,np.full(3,55. if i%2 else 98.),'bellows','rubber',0))
    return parts

def vehicle_lod(parts,joints,budget=2280,resident=False):
    """Keep parts rigid: no welding between a wheel, a door and the chassis."""
    surfaces=[];seen=set()
    # The GLB of these two cars has mutually exclusive body variants and
    # temporary doors. Only the enabled material overrides belong to this body.
    variants={tag.split('/')[0] for v,f,c,tag,m,j in parts
              if m and tag.split('/')[-1] in ('hatchback body','body cabrio','body outer','cock pit')}
    for v,f,c,tag,material,j in sorted(parts,key=lambda a:not a[4]):
        if abs(v).max()>12 or abs(v[:,0]).max()>1.65 or abs(v[:,1]).max()>3:continue
        if tag.endswith(('hatchback body sunroof','hatchback carpet sunroof')):continue
        if not material and tag.split('/')[0] in variants:continue
        if not material and re.search(r'icosphere|window|glass|/gumi(_\d+)?$',tag,re.I):continue
        key=(j,len(f),v.min(0).round(4).tobytes(),v.max(0).round(4).tobytes())
        if key in seen:continue
        seen.add(key)
        a,b,d=v[f].transpose(1,0,2)
        area=np.linalg.norm(np.cross(b-a,d-a),axis=1).sum()
        kind=joints[j][0]
        weight=area**.69*len(f)**.18
        if tag in ('rod','bellows'):weight=0
        elif kind==4:weight*=1.6 if 'rubber' in material or 'tire' in material else 1.15
        elif re.search('mirrorbot$|steering rod|metals$|handle$|shock',tag,re.I):weight*=2.5
        elif kind>=5:weight*=.28
        elif re.search('body|rear part|kar_|hood|door|trunk|roof|fender|rear bumper pickup|cabin army',tag+material,re.I):weight*=2.6
        elif re.search('seat|interior|carpet|floor|rubber|dashboard',tag+material,re.I):weight*=.53
        if 'lada1_used' in material:c=np.minimum(c*1.65,255)
        surfaces.append((v,f,c,j,weight))
    for _ in range(10):
        total=sum(x[4] for x in surfaces)
        vs=[];fs=[];colors=[];tags=[];offset=0
        for v,f,c,j,weight in surfaces:
            limit=round(budget*weight/total) if weight else len(f)
            if limit<3:continue
            p,g=reduced(v,f,max(5,limit))
            if c.ndim==2 and f is not g:c=c[cKDTree(v[f].mean(1)).query(p[g].mean(1))[1]]
            vs.append(p);fs.append(g+offset);offset+=len(p)
            colors.append(np.broadcast_to(c,(len(g),3)))
            tags.extend([j]*len(p))
        p,g,c=map(np.concatenate,(vs,fs,colors))
        if len(p)<=2100 and 4+len(p)*6+len(g)*8<=28000:break
        budget=int(budget*.9)
    assert len(p)<=2100 and 4+len(p)*6+len(g)*8<=28000
    if resident:return p,g,c
    pivots=[]
    for j,(kind,center)in enumerate(joints):
        z=p[np.array(tags)==j,2]
        if kind in (2,3) and len(z) and np.median(z)>center[2]:kind=-kind
        pivots.append(struct.pack('<ifff',kind,*center))
    return encode(p,g,c),b''.join(pivots).ljust(384,b'\0')+bytes(tags).ljust(2176,b'\0')

# A separate set of assembled scene LODs, in world units. The component library
# retains duplicate and hidden meshes as individually selectable resources.
def bake():
    bank=Bank('scenes')
    names={};empty=[];errors=[];rigs={}
    def add(name,parts):
        bounds=np.concatenate([a[0]for a in parts])
        extent=np.ptp(bounds,axis=0).max()
        if 0<extent<.25:
            # Some standalone prefabs have a 0.01 root scale cancelled by
            # the mounting node in-game. Recenter before int16 conversion.
            center=(bounds.max(0)+bounds.min(0))/2
            parts=[((v-center)/extent,f,c)for v,f,c,*_ in parts]
        special=name=='haz02' or 'full' in name or name in ('muhely','benzinkut01','legjobb_benzinkut','nagy_benzinkut','mansion','old_house','oldpetrolstation','yellow_food_kut','viztorony')
        blob=encode(*(assembled(parts,2350) if special else geom(parts,850,False)))
        if len(blob)>28000 or struct.unpack_from('<H',blob)[0]>2100:
            blob=encode(*geom(parts,460,False))
        assert len(blob)<=28000 and struct.unpack_from('<H',blob)[0]<=2100
        names[name]=len(bank.rows);bank.append(name,blob)
    start=car()
    wheels=start.pop('wheel')
    mounted=[(v+[x,-.43,z],f,c,tag,m) for x in (-.68,.68) for z in (-1.063,1.352)
             for v,f,c,tag,m in wheels]
    names['car01']=0
    bank.append('car01',vehicle_lod([(*part,0) for part in sum(start.values(),[])+mounted],[(0,np.zeros(3))])[0])
    add('haz02',house()['house'])
    for k in sorted(find(r'^assets/.*\.tscn.remap$'),key=lambda k:(not '/cars/'in k,k)):
        name=k.split('/')[-1].split('.')[0]
        if name=='car01':continue
        try:
            if '/cars/full/' in k:
                joints=[(0,np.zeros(3))]
                parts=assemble(k,joints=joints)[0]
                blob,rig=vehicle_lod(supports(name,parts),joints)
                names[name]=len(bank.rows);rigs[len(bank.rows)]=rig
                bank.append(name,blob)
                continue
            parts=[] if '/full/' in k else model(k)
            if not parts:parts=assemble(k)[0]
            if not parts:parts=variants(k)
            if name.startswith(('car06','car08','car12','bus02','car07','car11')):
                parts=[a for a in parts if np.max(np.abs(a[0]))<10 and np.max(np.abs(a[0][:,1]))<4]
                if name.startswith(('car07','car08','car11','car12')):
                    parts=[a for a in parts if abs(a[0][:,0]).max()<1.6 and abs(a[0][:,2]).max()<3.1]
            if not parts:empty.append(name);continue
            extent=np.max([abs(v).max()for v,*_ in parts])
            if extent>=63:parts=[(v*50/extent,f,c)for v,f,c,*_ in parts]
            add(name,parts)
        except Exception as e:errors.append((k,str(e)[:100]))
    print('empty',len(empty),empty[:14],'errors',len(errors),errors[:6])
    if errors:raise ValueError(errors)
    bank.done()
    (sd/'rigs.bin').write_bytes(b''.join(rigs.get(i,bytes(2560))for i in range(len(bank.rows))))
    (tmp/'skipped.json').write_text(json.dumps([empty,errors]),'utf8')
    (root/'scenes.inc').write_text(''.join(f'constexpr int scene_{k}={v};\n'for k,v in names.items()if k.isascii() and k.isidentifier()),'utf8')
if __name__=='__main__':bake()
