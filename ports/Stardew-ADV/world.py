from content import *
def props(r):
    p={}
    for _ in range(r.i()):
        key=r.s();t=r.byte()
        p[key]=(r.byte,r.i,lambda:r.unpack('f')[0],r.s)[t]()
    return p
class Map:
    def __init__(self,name):
        r=xnb('Maps/'+name)
        assert r.i()>0 and r.read(6)==b'tBIN10'
        r.s();r.s();self.p=props(r)
        self.sheets={};self.layers={};self.actions={}
        for _ in range(r.i()):
            key=r.s();r.s();file=r.s().replace('\\','/').split('/')[-1]
            nx,ny,*_=r.unpack('8i')
            self.sheets[key]=(file,nx,props(r))
        for _ in range(r.i()):
            key=r.s();r.byte();r.s();w,h,tw,th=r.unpack('4i');props(r)
            self.w,self.h=w,h
            layer=[];sheet=''
            def static():
                i=r.i();r.byte()
                return (sheet,i,props(r))
            while len(layer)<w*h:
                c=r.read(1)
                if c==b'T':sheet=r.s()
                elif c==b'N':layer.extend([None]*r.i())
                elif c==b'S':layer.append(static())
                elif c==b'A':
                    r.i();frames=[];count=r.i()
                    while len(frames)<count:
                        c=r.read(1)
                        if c==b'T':sheet=r.s()
                        elif c==b'S':frames.append(static())
                        else:raise ValueError((name,c,r.read(30)))
                    frames[0][2].update(props(r));layer.append(frames[0])
                else:raise ValueError((name,key,len(layer),c,r.read(30)))
            if key=='Paths':
                self.paths=layer
                continue
            for idx,t in enumerate(layer):
                if t and 'Action' in t[2]:self.actions[idx%w,idx//w]=t[2]['Action']
            self.layers[key]=layer
        assert not r.read()
maps=['Farm','FarmHouse','BusStop','Town','SeedShop','Beach','Forest','Mountain','Mine','Mines/1','CommunityCenter_Ruins','CommunityCenter_Refurbished','ScienceHouse','AnimalShop','FishShop','Saloon','Blacksmith','Backwoods','FarmCave','Woods',
      'Hospital','JoshHouse','Trailer','SamHouse','ManorHouse','HaleyHouse','ArchaeologyHouse','ElliottHouse','WizardHouse','LeahHouse','AdventureGuild','Tent','JojaMart','Railroad','SebastianRoom','Tunnel','BathHouse_Entry','Greenhouse','Coop','Barn']
extraMaps='BoatTunnel Island_S Island_E Island_Hut Island_Shrine Island_N Island_FieldOffice IslandNorthCave1 Island_W IslandFarmHouse Island_FarmCave IslandWestCave1 Island_CaptainRoom QiNutRoom Island_SE IslandSouthEastCave_Pirates Caldera LeoTreeHouse Sewer BugLand WitchSwamp WitchHut Summit Desert SandyHouse SkullCave Club AbandonedJojaMart MovieTheater Sunroom BathHouse_Pool HarveyRoom'.split()
maps+=extraMaps
aliases=dict(zip('IslandSouth IslandEast IslandHut IslandShrine IslandNorth IslandFieldOffice IslandWest IslandFarmCave CaptainRoom IslandSouthEast IslandSouthEastCave VolcanoEntrance'.split(),[41,42,43,44,45,46,48,50,52,54,55,72]))
def pixels(im):
    a=np.asarray(im,dtype=np.uint16)
    r,g,b,alpha=a.transpose(2,0,1)
    color=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
    return np.where(alpha<96,0xf81f,np.where(color==0xf81f,0xf81e,color)).astype('>u2')

def bake(m,zone,season,upgrade=False):
    w,h=m.w,m.h
    outdoor='Outdoors' in m.p
    textures={}
    for k,(src,nx,_) in m.sheets.items():
        file='Maps/'+src
        if src.lower().startswith('volcano_'):file='Maps/Mines/'+src
        if src.lower().startswith('mine'):file='Maps/Mines/mine'+(['','_frost','_lava',''][season] if zone==9 else '')
        other=file.replace('spring_', ['spring_','summer_','fall_','winter_'][season])
        if other.lower() in names:file=other
        if file.lower()+'.ru-ru' in names:file+='.ru-RU'
        textures[k]=pic(file)
    im=Image.new('RGBA',(w*16,h*16),(0,0,0,255))
    flags=np.zeros((h,w),np.uint16)
    tiles={}
    for layer,v in m.layers.items():
        if layer in ('Set-Up','MainEvent'):continue
        for j,t in enumerate(v):
            if not t:continue
            k,i,p=t
            y,x=divmod(j,w)
            if (k,i) not in tiles:
                file,nx,ps=m.sheets[k]
                u=i%nx*16;b=i//nx*16
                sub=textures[k].crop((u,b,u+16,b+16))
                keys={f for f in ('Passable','Water','Diggable','NPCBarrier') if f'@TileIndex@{i}@{f}' in ps}
                tiles[k,i]=sub,keys
            sub,keys=tiles[k,i]
            if layer=='Back':
                flags[y,x]=0x8000 if 'Water'in keys or 'Water'in p else 0x4000 if 'Diggable'in keys else 0x2000
                if flags[y,x]==0x8000:im.paste((50,137,202,255),(x*16,y*16,x*16+16,y*16+16))
            if layer=='Buildings':
                if 'Passable' in keys or 'Passable' in p:flags[y,x]=0x2000
                elif flags[y,x]!=0x8000:flags[y,x]=0
            im.alpha_composite(sub,(x*16,y*16))
    if outdoor:
        tree=pic('TerrainFeatures/tree1_'+['spring','summer','fall','winter'][season]).crop((0,0,48,96))
        for j,t in enumerate(getattr(m,'paths',[])):
            if not t:continue
            y,x=divmod(j,w)
            if t[1] in (9,10,11) and (zone or x<48 or y>35) and zone<40:
                im.alpha_composite(tree,((x-1)*16,(y-5)*16))
                flags[y,x]=0
    def put(src,box,x,y):
        tex=pic(src)
        if box:tex=tex.crop(box)
        im.alpha_composite(tex,(x*16,(y+1)*16-tex.height))
    if zone==0:
        put('Buildings/houses',(0,0,160,144),58,14);flags[9:15,59:68]=0
        put('Buildings/Mailbox',None,68,16);flags[16,68]=0
        put('Buildings/Shipping Bin',None,71,16);flags[16,71:73]=0
        flags[15:17,63:66]=0x2000
        flags[17,59:76]=0x2000
        flags[18:25,58:73]=0x4000
        flags[16,28]=0x2000
        flags[12,49:57]=flags[12,39:46]=0x2000
    if zone==1:
        put('TileSheets/furniture',(0,1024,32,1088),8,7)
        put('TileSheets/furniture',(0,576,32,608),4,7)
        put('TileSheets/furniture',(416,704,448,768),1,5)
        put('TileSheets/furniture',(400,672,416,720),7,5)
        flags[6:8,8:10]=0;flags[7,4:6]=0
    if zone==4:flags[19:21,16:21]=0x2000
    if zone==20:flags[2:16,9:11]=0x2000
    if zone==37:flags[6:16,4:16]=0x4000
    if zone==40:put('LooseSprites/WillysBoat',(0,0 if upgrade else 263,160,112 if upgrade else 375),3,9)
    if zone==41:put('LooseSprites/WillysBoat',(196,56,284,200),15,46)
    if zone==48:
        flags[44:63,72:96]=0x4000
        flags[40:44,75:81]=0x2000
        flags[33,96]=0x2000
    if zone==49:put('TileSheets/furniture',(0,1024,32,1088),19,11)
    if zone==45:
        flags[38:40,21:42]=0x2000
        flags[37:40,11:18]=0x2000
        patch=Map('Island_Bridge_Repaired')
        for layer,v in patch.layers.items():
            for j,t in enumerate(v):
                if not t:continue
                k,i,p=t;src,nx,_=patch.sheets[k];u=i%nx*16;q=i//nx*16
                im.alpha_composite(pic('Maps/'+src).crop((u,q,u+16,q+16)),((12+j%4)*16,(37+j//4)*16))
    if upgrade and zone in (41,48):
        overlay,x,y=('Island_Resort',9,15) if zone==41 else ('Island_House_Restored',74,33)
        patch=Map(overlay)
        for layer,v in patch.layers.items():
            for j,t in enumerate(v):
                if not t:continue
                k,i,p=t;src,nx,_=patch.sheets[k];a,b=x+j%patch.w,y+j//patch.w
                if src not in textures:textures[src]=pic('Maps/'+src)
                u=i%nx*16;q=i//nx*16
                im.alpha_composite(textures[src].crop((u,q,u+16,q+16)),(a*16,b*16))
    if zone==62:
        sky=Image.new('RGBA',im.size,(114,199,254,255))
        for j in range(16*14):sky.paste((72+j//2,149+j//3,240,255),(0,j,im.width,j+1))
        mask=Image.fromarray(np.uint8(np.array(im)[:,:,:3].any(axis=2))*255)
        sky.paste(im,(0,0),mask);im=sky
    if zone==9:
        j=next(j for j,t in enumerate(m.layers['Buildings'])if t and t[1]==115)
        sy,sx=divmod(j,w);sy+=1
        # Restrict mining and spawn points to the connected cave floor.
        open_tiles={(sx,sy)};queue=list(open_tiles)
        for x,y in queue:
            for a,b in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
                if 0<=a<w and 0<=b<h and flags[b,a]&0x6000 and (a,b) not in open_tiles:
                    open_tiles.add((a,b));queue.append((a,b))
        assert len(queue)>15,(sx,sy,len(queue))
        flags[:]=0
        for x,y in queue:flags[y,x]=0x2000
    else:sx=sy=0
    if season==0 or zone>=79:im.resize((w*6,h*6)).save(work/f'area{zone}{"b" if upgrade else ""}.png')
    return atlasData(im,flags,sx,sy)

def atlasData(im,flags,sx,sy):
    h,w=flags.shape
    arr=pixels(im).reshape(h,16,w,16).transpose(0,2,1,3).reshape(-1,512//2)
    atlas={};out=bytearray()
    for j,tile in enumerate(arr):
        raw=tile.tobytes()
        if raw not in atlas:atlas[raw]=len(atlas);out.extend(raw)
        flags.flat[j]|=atlas[raw]
    assert len(atlas)<8192 and w*h<=14400
    return flags.tobytes(),out,sx,sy

def exits(m,i):
    ports=[]
    v=m.p.get('Warp','').split()
    for j in range(0,len(v),5):
        x,y,n,a,b=v[j:j+5]
        if n in maps:ports.append((int(x),int(y),maps.index(n),int(a),int(b),0))
        elif n in aliases:ports.append((int(x),int(y),aliases[n],int(a),int(b),0))
    for (x,y),p in m.actions.items():
        v=p.split()
        if v[0] in ('LockedDoorWarp','Warp') and len(v)>3 and v[3]in maps:
            ports.append((x,y,maps.index(v[3]),int(v[1]),int(v[2]),1))
    ports+={0:[(64,14,1,3,10,1),(28,15,37,10,22,1),(50,11,38,2,8,1),(40,11,39,11,13,1)],
            3:[(52,19,10,32,23,1),(53,19,10,33,23,1)],33:[(10,56,36,5,8,1)]}.get(i,[])
    if i==38:ports=[(2,10,0,50,12,0)]
    if i==39:ports=[(11,15,0,40,12,0)]
    ports+={14:[(4,3,40,6,12,1)],40:[(4,9,41,21,39,1)],41:[(21,43,40,6,11,1)],
        48:[(77,39,49,14,16,1),(20,22,53,7,8,1)],56:[(21,40,45,40,23,0),(11,37,45,40,23,0)],
        7:[(16,7,57,3,8,1)],6:[(94,101,58,3,48,1)],33:[(54,35,60,20,48,1),(24,35,62,10,28,1)],
        2:[(15,22,63,18,28,1)],63:[(18,27,2,15,23,1)],68:[(13,17,3,96,51,0),(14,17,3,96,51,0)],
        4:[(32,3,69,5,13,1)],36:[(5,5,70,6,3,1)],70:[(6,-1,36,5,7,0),(21,-1,36,5,7,0)],
        20:[(10,1,71,6,12,1)]}.get(i,[])
    if i==62:ports=[(x,y,z,24,36,d) for x,y,z,a,b,d in ports]
    if i==60:ports=[(20,44,33,54,36,0),(20,20,61,7,15,1)]
    return ports
def volcano(j):
    layout=pic('VolcanoLayouts/Layouts').crop((64*j,0,64*j+64,64))
    tex=pic('Maps/Mines/volcano_dungeon')
    im=Image.new('RGBA',(1024,1024),(26,16,28,255))
    flags=np.zeros((64,64),np.uint16)
    for y in range(64):
        for x in range(64):
            c=layout.getpixel((x,y))[:3]
            if c==(0,255,0):sx,sy=x,y
            if c==(255,0,0):tx,ty=x,y
            if c==(0,0,0):u,v=1+(x+y)%3,14+(x*19+y)%2
            elif c==(0,0,255):u,v=(x%4),20+y%3;flags[y,x]=0x8000
            else:u,v=8+(x+y)%3,(x*19+y)%3;flags[y,x]=0x2000
            im.alpha_composite(tex.crop((16*u,16*v,16*u+16,16*v+16)),(x*16,y*16))
    im.resize((384,384)).save(work/f'area{72+j}.png')
    return atlasData(im,flags,sx,sy),[(tx,ty,73+j if j<9 else 56,0 if j<9 else 21,0 if j<9 else 38,0)]
if __name__=='__main__':
    index=[];ports=[];guests=[]
    with (sd/'world.bin').open('wb') as bank:
        events=['Town-EggFestival','Beach-Luau','Town-Fair','Town-Christmas']
        for i,name in enumerate(maps[:40]+['Mines/'+str(j if j!=30 else 10) for j in range(2,41)]+events+extraMaps):
            m=Map(name);zone=i-43 if i>=83 else 9 if 40<=i<79 else i
            if 79<=i<83:
                guests.append([(0,0)]*29)
                for j,t in enumerate(m.layers['Set-Up']):
                    if not t or t[1]>=124:continue
                    who=[0,2,3,4,27,5,6,7,8,9,10,11,12,13,1,-1,14,15,16,-1,17,18,19,20,21,22,23,24,25,26,28][t[1]//4]
                    if who>=0:guests[-1][who]=(j%m.w,j//m.w)
            jumps=exits(m,zone) if i>=83 else exits(m,i) if i<40 else exits(m,-1)
            print(i,name,m.w,m.h,len(jumps))
            for season in range(4):
                if season==0 or (season==1 and zone in (40,41,48)) or (i<79 and (('Outdoors' in m.p and zone!=9) or (zone==9 and season<3))):
                    grid,tiles,sx,sy=bake(m,zone,i-79 if 79<=i<83 else 0 if i>=83 else season,i>=83 and season==1)
                    pos=bank.tell()//512
                    bank.write(grid);bank.write(bytes(-len(grid)%512))
                    bank.write(tiles)
                index.append((pos,m.w,m.h,sx,sy,len(ports),len(jumps)))
            ports+=jumps
        for j in range(10):
            (grid,tiles,sx,sy),jumps=volcano(j)
            index.extend([(bank.tell()//512,64,64,sx,sy,len(ports),1)]*4)
            ports+=jumps;bank.write(grid);bank.write(tiles)
    def array(a):return ',\n'.join('{'+','.join(map(str,row))+'}' for row in a)
    (root/'world.inc').write_text('constexpr Area areas[]={'+array(index)+'};\nconstexpr Gate gates[]={'+array(ports)+'};\nconstexpr u8 guests[][2]={'+array(sum(guests,[]))+'};\n')
