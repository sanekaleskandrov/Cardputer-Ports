"""Bake GoldSrc v30 worlds into bounded, sector-aligned visibility pages."""
from pathlib import Path
from collections import defaultdict,deque,Counter
from struct import unpack_from as get, pack, iter_unpack
import re,sys,os,math
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parent
steam=Path(os.environ.get('HL_ROOT','D:/Steam/steamapps/common/Half-Life'))
maps={'HL1':['c1a1a','c1a1b','c1a2','c1a2a','c1a2b','c1a2c','c1a3','c1a3a','c2a1','c2a5'],
      'CS1':['de_dust2','de_dust','de_inferno','de_aztec','de_nuke','de_train','de_vertigo','de_piranesi','de_chateau','de_storm']}
maps['CS1']+='de_airstrip de_cbble de_prodigy de_survivor de_torn cs_office cs_italy cs_assault cs_747 cs_backalley cs_estate cs_militia cs_siege cs_havana as_oilrig'.split()
maps['HL1']+='c1a3b c1a4 c2a3 c2a3d c2a4a c2a4e c2a4f c2a5f c2a5g c4a1a c1a0 c1a0d c1a0a c1a0b c1a0e c1a1 c0a0 c0a0a c0a0b c0a0c c0a0d c0a0e'.split()
maps['HL1']+='c1a2d c1a3d c1a4b c1a4d c1a4f c1a4i c2a1a c2a1b c2a2a c2a2b2 c2a2c c2a2d c2a2e c2a2f c2a2g c2a2h c2a4d c2a4g c2a5w c3a1b c3a2 c3a2a c3a2d c3a2e c4a1b c4a1c c4a2 c4a3 c5a1'.split()
monsters='houndeye bullchicken alien_grunt alien_controller human_assassin sentry gargantua bigmomma nihilanth'.split()
tracks=[('trainstop1','trainstop23'),('trainstop23','trainstop56'),('trainstop56','lower37'),
        ('lower37','lower76'),('lower76','lower104'),('lower104','lower110')]
def mapfile(i):return 'map'+str(i)+'.bin'
def folder(game):
    p=root/'BinDeck/Games'/game
    p.mkdir(parents=True,exist_ok=True)
    return p
def rgb565(a):
    r,g,b=np.asarray(a,dtype=np.uint16).T
    return ((r>>3<<11)|(g>>2<<5)|(b>>3)).T.astype('<u2').tobytes()
def name(s):return s.split(b'\0')[0].decode('latin1').lower()
def align(f):f.write(bytes(-f.tell()%512))
def vec(s):return tuple(map(float,s.split()))
def dist(a,b):return sum((x-y)**2 for x,y in zip(a,b))
def wad_files(game,world):
    w={}
    for path in world.get('wad','').lower().split(';')+['halflife.wad','xeno.wad','liquids.wad']:
        for g in (game,'valve'):
            p=steam/g/Path(path).name
            if not p.is_file():continue
            data=p.read_bytes()
            n,i=get('<ii',data,4)
            for j in range(n):
                offset,sz,_,t,key=get('<iiiB3x16s',data,i+j*32)
                if t==67:w.setdefault(name(key),data[offset:offset+sz])
            break
    return w
def texture(d):
    w,h,o,_,_,last=get('<6I',d,16)
    pal=last+(w*h//64)+2
    return np.frombuffer(d,np.uint8,768,pal).reshape(-1,3)[np.frombuffer(d,np.uint8,w*h,o).reshape(h,w)]

class World:
    def __init__(self,game,level):
        self.level=level
        self.cs=game=='CS1'
        self.mod='cstrike' if self.cs else 'valve'
        d=(steam/self.mod/'maps'/(level+'.bsp')).read_bytes()
        assert get('<i',d)[0]==30
        self.l=[d[a:a+n] for a,n in iter_unpack('<ii',d[4:124])]
        self.entities=[dict(re.findall(r'"([^"]+)"\s*"([^"]*)"',s)) for s in re.findall(r'\{(.*?)\}',self.l[0].decode('latin1'),re.S)]
        def records(i,fmt):return list(iter_unpack('<'+fmt,self.l[i]))
        self.models=records(14,'9f7i')
        self.plane=records(1,'4fi')
        self.clip=records(9,'ihh')
        self.bsp=records(5,'ihh16x')
        self.leaves=records(10,'ii12xHH4x')
        self.marks=records(11,'H')
        self.vis={}
        self.nodes=[]
        self.payload=[]
        self.tram=level.startswith('c0a0')
        if self.tram:self.railway()
        else:self.build_nav()
    def railway(self):
        track={e['targetname']:e for e in self.entities if e['classname']=='path_track'}
        self.train=int(next(e['model'][1:] for e in self.entities if e.get('globalname')=='intro_train'))
        key,end=tracks[maps['HL1'].index(self.level)-26]
        pts=[]
        while True:
            e=track[key]
            pts.append(vec(e['origin']))
            if key==end:break
            key={'upper1':'lower1','lower88':'lower89'}.get(key,e.get('target'))
            assert len(pts)<100
        # Sample at constant arclength, deriving a smooth heading across switches.
        pts=np.array(pts)
        arc=np.r_[0,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
        self.xyz=np.rint(np.stack([np.interp(np.linspace(0,arc[-1],int(arc[-1]/24)+1),arc,col) for col in pts.T],1)).astype(int)
        self.xyz[:,2]+=70
        self.nodes=self.xyz
        self.nav=self.xyz.astype('<i2').tobytes()
        self.payload=[(0,0,0)]
        self.zones=defaultdict(list)
        for x,y,z in self.xyz.tolist():self.zones[x//384,y//384,z//256].append((x,y,z))
        print('  rail',len(pts),len(self.xyz),'zones',len(self.zones))
    def vertical(self,x,y):
        # Intersect a vertical line with hull 1 (standing player), back to front.
        spans=[]
        stack=[(self.models[0][10],-4096.,4096.)]
        while stack:
            i,lo,hi=stack.pop()
            while i>=0:
                p,a,b=self.clip[i]
                u,v,w,d,_=self.plane[p]
                k=d-u*x-v*y
                if abs(w)<1e-6:i=a if k<=0 else b;continue
                if w<0:a,b=b,a
                z=k/w
                if z<=lo:i=a
                elif z>=hi:i=b
                else:
                    stack.append((a,z,hi));hi=z;i=b
            if i!=-2:
                if spans and abs(spans[-1][1]-lo)<.01:spans[-1]=(spans[-1][0],hi)
                else:spans.append((lo,hi))
        return [(round(z),top) for z,top in spans if z>-4000 and top-z>.5]
    def build_nav(self):
        pts=defaultdict(list)
        for e in self.entities:
            typ=e.get('classname','')
            if 'origin' in e:
                a=float(e.get('angle',e.get('angles','0 0 0').split()[1]))
                pts[typ].append((*vec(e['origin']),a))
            if typ in ('func_bomb_target','func_hostage_rescue','func_vip_safetyzone','func_button','func_healthcharger','func_recharge'):
                m=self.models[int(e['model'][1:])]
                pt=tuple((a+b)*.5 for a,b in zip(m[:3],m[3:6]))+(0,)
                pts['site' if typ=='func_bomb_target' else typ+'_center'].append(pt)
                pts['button_'+e.get('target','')].append(pt)
            if 'targetname' in e and 'origin' in e:pts['named_'+e['targetname']].append((*vec(e['origin']),0))
        # Choose authored spawns facing an open lane, not the back of a crate.
        slot={'de_nuke':3,'de_train':3,'de_dust2':1}.get(self.level,0)
        spawn=pts['info_player_deathmatch' if self.cs else 'info_player_start'][slot]
        # The map entry is on the isolated upper elevator. Play the combat floor.
        if self.level=='c3a2e':spawn=pts['monster_human_assassin'][0]
        x0,y0,z0,x1,y1,z1=self.models[0][:6]
        grid={}
        for x in range(int(x0)//32,int(x1)//32+1):
            for y in range(int(y0)//32,int(y1)//32+1):
                for z,top in self.vertical(x*32+16,y*32+16):
                    if z0<=z<=z1:grid.setdefault((x,y),[]).append((z,top))
        def pos(p):return (32*p[0]+16,32*p[1]+16,p[2])
        first=min(((x,y,z) for (x,y),levels in grid.items() for z,_ in levels), key=lambda p:dist(pos(p),spawn))
        ladders={}
        for e in self.entities:
            if e['classname']!='func_ladder' or self.level in maps['HL1'][20:26]:continue
            box=self.models[int(e['model'][1:])]
            x,y=[(box[i]+box[i+3])/2 for i in range(2)]
            nearby=[(a,b,h) for a in range(int(x//32)-3,int(x//32)+4)
                    for b in range(int(y//32)-3,int(y//32)+4) for h,_ in grid.get((a,b),[])]
            def landing(z):
                return min(nearby,key=lambda p:dist(pos(p),(x,y,z+36)),default=None)
            lo,hi=landing(box[2]),landing(box[5])
            if not lo or hi[2]-lo[2]<66 or lo in ladders or hi in ladders:continue
            if any(dist(pos(p),(x,y,z+36))>96**2 for p,z in [(lo,box[2]),(hi,box[5])]):continue
            ladders[lo]=hi;ladders[hi]=lo
        # Exhaust the original floor first. Optional landings must fit both runtime buffers.
        visited={first:0}
        q=deque([first]);pending=deque()
        def zone(p):return (p[0]//12,p[1]//12,p[2]//256)
        usedZones={zone(first)}
        def enqueue(dest):
            if len(visited)>=(10400 if self.cs else 7600):return False
            if zone(dest) not in usedZones and len(usedZones)>=192:return False
            usedZones.add(zone(dest));q.append(dest);visited[dest]=0
            return True
        while q or pending:
            if not q:
                dest=pending.popleft()
                if dest in visited or not enqueue(dest):continue
            p=q.popleft()
            if p in ladders:pending.append(ladders[p])
            x,y,z=p
            for i,(dx,dy) in enumerate([(1,0),(-1,0),(0,1),(0,-1)]):
                if self.level=='c4a3' and (32*(x+dx)+16)**2+(32*(y+dy)+16)**2>1550**2:continue
                for h,top in grid.get((x+dx,y+dy),[]):
                    if abs(h-z)>40:continue
                    if not any(min(z,h)-20<=mid<=max(z,h)+18 and roof>=max(h,z)-1 for mid,roof in self.vertical(x*32+16+16*dx,y*32+16+16*dy)):continue
                    dest=x+dx,y+dy,h
                    if dest not in visited and not enqueue(dest):continue
                    visited[p]|=1<<i
                    break
        self.nodes=sorted(visited,key=lambda p:(p[1],p[0],p[2]))
        index={p:i for i,p in enumerate(self.nodes)}
        climbs=[(30,index[p],index[k]) for p,k in ladders.items() if p in visited and k in visited and p[2]<k[2]]
        for _,i,j in climbs:
            visited[self.nodes[i]]|=16;visited[self.nodes[j]]|=16
        self.nav=b''.join(pack('<hBBBB',z,x+128,y+128,visited[x,y,z],0) for x,y,z in self.nodes)
        self.xyz=np.array([pos(p) for p in self.nodes])
        self.zones=defaultdict(list)
        for x,y,z in self.xyz.tolist():self.zones[x//384,y//384,z//256].append((x,y,z+28))
        def add(kind,pt,limit=1e6):
            ds=((self.xyz-pt[:3])**2).sum(axis=1)
            j=int(ds.argmin())
            if ds[j]<=limit**2:self.payload.append((kind,j,int(pt[3])%360))
            return ds[j]**.5
        if self.level=='c3a2e':
            ds=np.min([((self.xyz-p[:3])**2).sum(1) for p in pts['monster_human_assassin']],axis=0)
            x,y,z=self.xyz[np.where(abs(self.xyz[:,2]-spawn[2])<100,ds,-1).argmax()]
            spawn=(x,y,z,math.degrees(math.atan2(spawn[1]-y,spawn[0]-x)))
        if self.level in ('c2a5g','c1a2d','c2a3d'):
            ds=((self.xyz-spawn[:3])**2).sum(1)
            choices=[j for j in np.argsort(ds) if 120**2<ds[j]<340**2 and visited[self.nodes[j]]&15==15 and abs(self.xyz[j,2]-spawn[2])<65]
            if choices:
                x,y,z=self.xyz[choices[0]];spawn=(x,y,z,math.degrees(math.atan2(y-spawn[1],x-spawn[0])))
        add(0,spawn)
        if self.cs:
            add(1,(pts['info_vip_start'] or pts['info_player_start'])[0])
            if pts['hostage_entity']:
                for p in pts['func_hostage_rescue_center'] or pts['info_hostage_rescue'] or pts['info_player_start'][:1]:add(3,p)
                for p in pts['hostage_entity']:add(4,p)
            elif pts['func_vip_safetyzone_center']:add(5,pts['func_vip_safetyzone_center'][0])
            else:
                # Some maps use several adjacent brushes for one bomb site.
                a,b=max(((a,b) for a in pts['site'] for b in pts['site']),key=lambda pair:dist(*pair))
                for p in sorted([a,b],reverse=True):add(2,p)
        elif self.level in maps['HL1'][20:26]:
            stages={'c1a0':['named_barneyatdesk','named_c1a0toc1a0d'],
                'c1a0d':['button_redspot','named_airlockbarney'],'c1a0a':['button_elebuttonmm1'],
                'c1a0b':['named_ctrlsci1','button_ele_x'],'c1a0e':['named_test_airlock_sci1','button_motorstartmm','named_sample_cart2'],
                'c1a1':['weapon_crowbar']}
            for key in stages[self.level]:add(16,pts[key][0])
            for i,t in enumerate(['monster_scientist','monster_barney']):
                for p in pts[t]:add(17+i,p,100)
        elif self.level=='c5a1':
            add(17,pts['monster_gman'][0])
        else:
            for i,t in enumerate(['monster_zombie','monster_headcrab','monster_alien_slave','monster_human_grunt','item_healthkit','item_battery','ammo_9mmclip','ammo_buckshot','weapon_shotgun','ammo_9mmAR']):
                for p in pts[t]:add(4+i,p,112)
            for i,t in enumerate(monsters):
                for p in pts['monster_'+t]:
                    add(20+i,p,1400 if t=='nihilanth' else 900 if t=='alien_controller' else 112)
            enemies=[k for k,j,a in self.payload if 4<=k<8 or k>=20]
            assert 0<len(enemies)<=24 and len(set(enemies))<=5,(self.level,enemies)
            slots=5-len(set(enemies))
            for kind,key in [(31,'monster_scientist'),(32,'monster_barney')]:
                if not slots:break
                before=len(self.payload)
                for p in pts[key][:6]:add(kind,p,88)
                if len(self.payload)>before:slots-=1
            for kind,key in [(33,'func_healthcharger_center'),(34,'func_recharge_center')]:
                for p in pts[key]:add(kind,p,80)
        self.payload+=climbs
        print('  nav',len(visited),'zones',len(self.zones),'entities',Counter(p[0] for p in self.payload),'start',self.xyz[self.payload[0][1]])
    def visible(self,pos):
        x,y,z=pos
        i=self.models[0][9]
        while i>=0:
            p,a,b=self.bsp[i]
            u,v,w,d,_=self.plane[p]
            i=a if x*u+y*v+z*w>=d else b
        i=~i
        if i in self.vis:return self.vis[i]
        idx=self.leaves[i][1]
        out=set()
        if idx>=0:
            data=self.l[4];j=1
            while j<=self.models[0][13]:
                b=data[idx];idx+=1
                if b==0:j+=8*data[idx];idx+=1;continue
                for k in range(8):
                    if b&(1<<k):
                        _,_,s,n=self.leaves[j+k]
                        out.update(a for a, in self.marks[s:s+n])
                j+=8
        self.vis[i]=out
        return out
    def geometry(self):
        l=self.l
        wad=wad_files(self.mod,self.entities[0])
        textures=[]
        for off, in iter_unpack('<i',l[2][4:4+4*get('<i',l[2])[0]]):
            if off<0:textures.append(('skip',None));continue
            d=l[2][off:off+40];key=name(d[:16])
            raw=l[2][off:] if get('<i',d,24)[0] else wad.get(key)
            textures.append((key,texture(raw) if raw else None))
        verts=np.frombuffer(l[3],'<f4').reshape(-1,3)
        edges=np.frombuffer(l[12],'<u2').reshape(-1,2)
        surf=np.frombuffer(l[13],'<i4')
        vv=verts[edges[abs(surf),(surf<0).astype(int)]]
        info=list(iter_unpack('<8fii',l[6]))
        faces=list(iter_unpack('<HHiHH4xi',l[7]))
        used=Counter()
        records={};bounds=[];ids=[];brush=[]
        models=[0]+[int(e['model'][1:]) for e in self.entities if e.get('model','').startswith('*') and e['classname'] in ('func_wall','func_breakable','func_illusionary','func_ladder','func_conveyor','func_plat','func_healthcharger','func_recharge') and e.get('rendermode','0') not in ('2','4','5')]
        breakable=[int(e['model'][1:]) for e in self.entities if e['classname']=='func_breakable' and e.get('model','').startswith('*')]
        spawn=self.xyz[self.payload[0][1]]
        moving=[self.train] if self.tram else [30,82] if self.level=='c1a0e' else []
        models.extend(moving)
        parts=defaultdict(list)
        for m in models:
            if m in breakable:
                box=self.models[m]
                if np.all(spawn>=np.array(box[:3])-16) and np.all(spawn<=np.array(box[3:6])+16):continue
            tag=breakable.index(m)+1 if m in breakable and breakable.index(m)<255 else 0
            a,b=self.models[m][-2:]
            for i in range(a,a+b):
                plane,side,start,n,t,light=faces[i]
                tex=info[t][-2];key,im=textures[tex]
                if im is None or key in ('sky','clip','origin','aaatrigger','null','skip','hint') or key.startswith('{') or not 3<=n<=24:continue
                xyz=vv[start:start+n]
                uv=xyz@np.array(info[t][:8]).reshape(2,4)[:,:3].T+np.array(info[t][:8])[3::4]
                lum=120
                if light>=0:
                    size=np.ceil(uv.max(0)/16)-np.floor(uv.min(0)/16)+1
                    lm=l[8][light:light+int(size.prod())*3]
                    if lm:lum=np.frombuffer(lm,np.uint8).mean()
                level=max(3,min(15,round(13*(lum/130)**.52)))
                uv*=512/np.array(im.shape[1::-1]);uv-=np.floor(uv.min(0)/512)*512
                raw=np.rint(np.column_stack((xyz,uv))).astype('<i2').tobytes()
                lo,hi=xyz.min(0),xyz.max(0)
                area=np.sort(hi-lo)[1:].prod()
                used[tex]+=min(65536,area)+4000
                records[i]=(tex,bytes([n,level,tag])+raw)
                if m in moving:
                    parts[m].append(i);continue
                ids.append(i);bounds.append([lo,hi]);brush.append(bool(m))
        chosen=[i for i,n in used.most_common(64)]
        tiles=[np.asarray(Image.fromarray(textures[t][1]).resize((32,32),Image.Resampling.LANCZOS)) for t in chosen]
        av=np.array([x.mean((0,1)) for x in tiles])
        idx={t:chosen.index(t) if t in chosen else int(np.argmin(((av-textures[t][1].mean((0,1)))**2).sum(1))) for t in used}
        self.faces={i:bytes([idx[t]])+raw for i,(t,raw) in records.items()}
        for m in moving:
            data=b''.join(self.faces[i]for i in parts[m])
            if self.tram:self.payload=[(0,len(data),0)]
            elif m==30:self.payload[0]=(len(data),*self.payload[0][1:])
            else:self.payload[1]=(*self.payload[1][:2],len(data))
            self.nav+=data
            assert len(self.nav)<45600
        tiles.extend([tiles[0]]*(64-len(tiles)))
        atlas=Image.fromarray(np.vstack(tiles)).quantize(256,dither=Image.Dither.NONE)
        pal=np.asarray(atlas.getpalette(),float).reshape(-1,3)
        self.atlas=atlas.tobytes()+b''.join(rgb565(np.clip(pal*(.16+.076*i),0,255)) for i in range(16))
        self.ids=np.array(ids)
        self.bounds=np.array(bounds)
        self.brush=np.array(brush)
        print('  surfaces',len(ids),'materials',len(used),'sky',self.entities[0].get('skyname'))
    def save(self,path):
        assert len(self.nodes)<=(10400 if self.cs else 7600) and len(self.zones)<=192 and len(self.payload)<=64
        self.geometry()
        sky=self.entities[0].get('skyname','black')
        p=next((steam/g/'gfx/env'/(sky+'ft.tga') for g in (self.mod,'valve') if (steam/g/'gfx/env'/(sky+'ft.tga')).exists()),None)
        bg=Image.open(p).convert('RGB').resize((128,128)) if p else Image.new('RGB',(128,128))
        with path.open('wb') as f:
            f.write(pack('<4sIII',b'GSV2',len(self.nodes),len(self.zones),len(self.payload)))
            for rec in self.payload:f.write(pack('<3H',*rec))
            f.write(self.nav+self.atlas+rgb565(bg.crop((0,23,128,87)).resize((64,32))))
            index=f.tell();f.write(bytes(12*len(self.zones)))
            pages=[];blocks={};peak=0
            for zone,points in self.zones.items():
                visible=set()
                for p in points:visible.update(self.visible(p))
                center=(np.array(zone)+.5)*[384,384,256]
                delta=np.maximum(0,np.maximum(self.bounds[:,0]-center,center-self.bounds[:,1]))
                dd=(delta*delta).sum(1)
                mask=np.isin(self.ids,list(visible)) | self.brush | (dd<400**2)
                choices=self.ids[np.argsort(dd+~mask*1e9)[:mask.sum()]]
                page=bytearray()
                for i in choices:
                    if len(page)+len(self.faces[i])>77824:break
                    page.extend(self.faces[i])
                peak=max(peak,len(page))
                align(f)
                key=bytes(page)
                if key not in blocks:
                    blocks[key]=f.tell()
                    f.write(page)
                pages.append(pack('<bbbxII',*zone,blocks[key],len(page)))
            f.seek(index);f.write(b''.join(pages))
        print('  peak page',peak,'bytes, file',path.stat().st_size)
if __name__=='__main__':
    for g,levels in maps.items():
        for i,m in enumerate(levels):
            if len(sys.argv)>1 and m not in sys.argv and '--nav' not in sys.argv:continue
            print(m)
            w=World(g,m)
            if '--nav' not in sys.argv:w.save(folder(g)/mapfile(i))
