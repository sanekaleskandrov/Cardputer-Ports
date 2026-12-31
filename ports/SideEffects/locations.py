"""Export the four single-player sets, in Unity world space, for the ADV."""
import struct
import numpy as np
import meshes as m
from source import assets, data, dest, UnityPy

# These are material IDs in the room pass, not RGB565 colours.
WALL,SIDE,FLOOR,DESK,WHITE,ROOF=range(1,7)
levels=(3,2,7,8)
def primitive(ref):
    if ref==10209:
        return np.array([[-5,0,-5],[5,0,-5],[5,0,5],[-5,0,5]]),np.array([[0,1,2],[2,3,0]])
    if ref==10206:
        a=np.arange(8)*np.pi/4
        x=np.column_stack([np.cos(a)*.5,np.ones(8),np.sin(a)*.5])
        return np.vstack([x,x*[1,-1,1]]),np.array([[i,(i+1)%8,i+8] for i in range(8)]+
            [[i+8,(i+1)%8,8+(i+1)%8] for i in range(8)])
    v=np.indices((2,2,2)).reshape(3,-1).T-.5
    return v,np.array([[a,b,c] for a,b,c,d in [(0,1,3,2),(4,5,7,6),(0,1,5,4),
        (2,3,7,6),(0,2,6,4),(1,3,7,5)] for a,b,c in [(a,b,c),(c,d,a)]])

def budget(level,path,name):
    root=path[0]
    if level==3:
        if root in ('RoomSet','Table','EnemyChair','PlayerChair') and 'Collider' not in name:return 180
        if root.startswith('IV_Drip'):return {'IV_Drip1':210,'Bloodbag':72}.get(name)
        if root=='Screen':return 72 if name=='polySurface27' else 24
        if root=='AnnounceMent_Speaker':return 64
        if root.startswith('Unit '):
            if path[1]=='HeartMachine' and name=='HeartMachine_Base':return 310
            if path[1]=='Tray':return {'Outer':156,'Lid':32,'Stat_Base':36,'ScreenHolder':44,
                'Reroll_handle':36,'Reroll_button':32,'SideAttach':20}.get(name)
    if level==2:
        if root in ('Wall','Floor','SecuirityCamera','Reviver'):return 90 if name=='Camera' else 42
        if root=='StartComputer' and name not in ('Plane','Main_Screen'):return 810 if name=='ComputerBase' else 48
    if level==7:
        if root=='Doctor (1)':return {'Fullbody1':580,'turtleneck':126,'pSphere1':50}.get(name)
        if root!='Props' or path[1].startswith(('MouthClamp','Death_Bed')):return
        if path[1].startswith('Screen'):return 46 if name=='polySurface27' else 10 if name=='holder' else None
        if path[1].startswith('Item_Dispenser') and name!='Outer':return
        if name in ('Glass','Outerglass','inner','Screen'):return
        if name=='HeartMachine_Base':return 80
        if name=='IV_Drip1':return 100
        if 'DentistLight' in path:return 112
        return 25
    if level==8:
        if root=='C_Patient':
            return {'Fullbody':1040,'Eye_R':42,'Eye_L':42,'Nose':40,'Ear_L':22,'Ear_R':22,
                    'Top_Gum':30,'Bottom_Gum':30,'Tongue':30}.get(name)
        if root.startswith('OneScrollSection'):
            if name.startswith('Wall'):return 2
            if 'Door' in path:return 54
        if root in ('Floor','Death_Bed','Blanket','DeathTag'):return 440 if root in ('Death_Bed','Blanket') else 64

def material(name,path):
    if path[0]=='Doctor (1)':return (20,24,30)
    if path[0]=='C_Patient':return 'Eye_02' if name.startswith('Eye_') else 'Character_T_Character_Skin'
    if name=='Table':return 'Table_T_Table'
    if name=='HeartMachine_Base':return 'HeartMachine_T_HeartMachine'
    if name in ('Bloodbag','inner'):return (151,126,104)
    if name=='Glass':return (9,18,24)
    if name=='Wall_Glass':return (47,58,66)
    if name=='Light':return (255,247,189)
    if name in ('Camera','IV_Drip1','Death_Bed'):return (118,136,135)
    if name in ('Reroll_button','pCube69'):return (195,39,20)
    if name=='Blanket':return (89,131,165)
    if name in ('Tag','String'):return (239,217,163)
    if path[0]=='StartComputer':return 'StartComputer_T_StartComputer'
    if 'Item_Dispenser' in path:return 'Itemdispenser_T_Item_Dispenser'
    if name=='polySurface27':return (21,28,34)
    return (79,88,91)

def scene(level):
    f=m.f=env.files[next(k for k in env.files if k.endswith('level'+str(level)))]
    n={7:96,8:12}.get(level,1)
    curves={}
    for clip in {7:['DoctorAnim','WinSceneAllProps'],8:['Footmove','TagMove']}.get(level,[]):
        curves.update(m.track(clip,n))
    world=m.world(curves,n,0)
    pieces=[]
    for ob in f.objects.values():
        if ob.type.name not in ('MeshFilter','SkinnedMeshRenderer'):continue
        obj=ob.read();g=obj.m_GameObject.read();t=g.m_Component[0].component.read()
        if not g.m_IsActive:continue
        path=m.paths(t);name=path[-1]
        target=budget(level,path,name)
        if not target:continue
        ref=obj.m_Mesh
        paint=material(name,path)
        box=ref.m_PathID in (10202,10206,10209) and ref.m_FileID!=0
        if box:
            p,tri=primitive(ref.m_PathID)
            p=np.column_stack((p,np.ones(len(p))))
            rgb=np.tile([54,61,65],(len(tri),1))
        else:
            mesh=ref.read()
            tex=paint if isinstance(paint,str) else None
            if tex and tex!='Eye_02':tex+='_AlbedoTransparency'
            handler,nearest,p,tri,rgb=m.reduce(mesh,tex,target,weld=True)
            if not len(tri):continue
            if not tex:rgb[:]=paint
        if ob.type.name=='SkinnedMeshRenderer':
            bones=np.asarray(handler.m_BoneIndices)[nearest]
            weights=np.asarray(handler.m_BoneWeights)[nearest] if handler.m_BoneWeights is not None else np.ones_like(bones)
            xyz=np.zeros((n,len(p),3))
            for idx in np.unique(bones):
                inds,slots=np.where((bones==idx)&(weights>0))
                if not len(inds):continue
                q=mesh.m_BindPose[idx]
                bind=np.array([[getattr(q,f'e{i}{j}') for j in range(4)] for i in range(4)])
                pose=world(obj.m_Bones[idx].m_PathID)@bind
                xyz[:,inds]+=(p[inds]@pose[:,:3].transpose(0,2,1))*weights[inds,slots,None]
        else:xyz=p@world(t.object_reader.path_id)[:,:3].transpose(0,2,1)
        if level==8 and name.startswith('Wall') and not -15<=xyz[0,:,0].mean()<=5:continue
        # Keep the door in section-local coordinates; the hall scrolls in game.
        if level==8 and 'Door' in path:xyz[:,:,0]-=50
        if level==3 and path[0]=='IV_Drip (1)':continue  # entirely behind all gameplay cameras
        if level==3 and path[0]=='PlayerChair':continue
        # Bake key and fill from the room lights. Textured faces use the live camera.
        a,b,c=xyz[0,tri].transpose(1,0,2)
        normal=np.cross(b-a,c-a)
        normal/=np.maximum(1e-8,np.linalg.norm(normal,axis=1)[:,None])
        power=.34+.65*np.abs(normal@np.array([.27,.85,-.46]))
        if path[0]=='C_Patient':power*=1.32
        if name=='Light':power[:]=1
        if level==3 and name not in ('Bloodbag','IV_Drip1'):power*=.59
        if level==3 and 'Item_Dispenser' in path:power*=.75
        rgb=np.clip(rgb*power[:,None]*[.87,1,1.04],0,255).astype('u2')
        color=(rgb[:,0]>>3)<<11|(rgb[:,1]>>2)<<5|(rgb[:,2]>>3)
        color=np.maximum(32,color)
        if name.startswith('Wall') and box:
            color[:]=np.where(abs(normal[:,0])>.9,SIDE,WHITE if level==8 else WALL)
        if name.startswith('Floor'):color[:]=FLOOR
        if name=='Wall_Glass':color[:26]=SIDE
        if name=='Table':color[(xyz[0,tri,1].min(1)>2.73)&(abs(normal[:,1])>.98)]=DESK
        if name.startswith('Roof') or name=='Cube':color[:]=ROOF
        if level==8 and name=='Blanket':color[:]=np.maximum(color,0x2186)
        if not np.ptp(xyz,axis=0).max()>.001:xyz=xyz[:1]
        pieces.append((name,xyz,tri,color))
    # Put enclosing surfaces last for early depth rejection.
    door={'DoorBase','Glass1','Frame1'}
    pieces.sort(key=lambda p:(-len(p[1]),p[0] in door,p[0].startswith(('Wall','Floor','Roof','Cube')),p[0]!='Table'))
    nv=sum(p.shape[1] for _,p,_,_ in pieces)
    live=sum(p.shape[1] for _,p,_,_ in pieces if len(p)>1)
    nt=sum(len(t) for _,_,t,_ in pieces)
    assert nv*6+nt*8<=33056
    print('level',level,len(pieces),'meshes',nv,'vertices',nt,'triangles',live,'animated',nv*6+nt*8,'bytes')
    verts=np.concatenate([p[:1] for _,p,_,_ in pieces],axis=1)
    def pack(v):
        assert np.isfinite(v).all() and abs(v).max()<32
        return np.round(v*1024).astype('<i2').tobytes()
    buf=bytearray(pack(verts))
    offset=0
    split=0
    boundary=0
    for name,p,tri,color in pieces:
        if not boundary and offset+p.shape[1]>1320:
            boundary=offset
            split=(len(buf)-nv*6)//8
        buf+=np.column_stack([tri+offset,color]).astype('<u2').tobytes()
        offset+=p.shape[1]
    if live:buf+=pack(np.concatenate([p[1:] for _,p,_,_ in pieces if len(p)>1],axis=1))
    if level==8:
        start=nv-sum(p.shape[1] for name,p,_,_ in pieces if name in door)
        assert 0<start<nv
        struct.pack_into('<H',out,64,start)
    return buf,(nv,nt,live,n,boundary or nv,split or nt)

if __name__=='__main__':
    m.bank=assets()
    env=UnityPy.load(*[str(data/f'level{i}') for i in levels],*map(str,data.glob('*.assets')))
    out=bytearray(512)
    for i,level in enumerate(levels):
        buf,counts=scene(level)
        struct.pack_into('<I6H',out,16*i,len(out),*counts)
        out+=buf
    (dest/'rooms.bin').write_bytes(out)
