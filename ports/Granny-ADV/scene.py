from source import *
from functools import lru_cache
from scipy.spatial.transform import Rotation
from UnityPy.helpers.MeshHelper import MeshHandler
level=load('level2')
lib=load('sharedassets2.assets')
builtin=load('unity default resources')
files=[level,None,lib,builtin,load('sharedassets1.assets'),None,load('sharedassets0.assets')]
def xyz(v):return np.array([v.x,v.y,v.z])
def quat(q):return [q.x,q.y,q.z,q.w]
def pp(p):return p.m_FileID,p.m_PathID
@lru_cache(None)
def get(i):return level.objects[i].read()
def tr(i):return get(get(i).m_Component[0].component.m_PathID)
def name(i):return get(i).m_Name
def parent(i):
    p=tr(i).m_Father.m_PathID
    return get(p).m_GameObject.m_PathID if p else 0
@lru_cache(None)
def path(i):return (path(parent(i))+'/' if parent(i) else '')+name(i)
@lru_cache(None)
def active(i):return bool(get(i).m_IsActive) and (not parent(i) or active(parent(i)))
@lru_cache(None)
def matrix(i):
    t=tr(i);m=np.eye(4);m[:3,3]=xyz(t.m_LocalPosition)
    m[:3,:3]=Rotation.from_quat(quat(t.m_LocalRotation)).as_matrix()*xyz(t.m_LocalScale)
    return matrix(parent(i))@m if parent(i) else m
def pos(i):return matrix(i)[:3,3]
def component(i,kind):
    return next((get(p.component.m_PathID) for p in get(i).m_Component if p.component.type.name==kind),None)
@lru_cache(None)
def mat(m):
    obj=lib.objects[m].read()
    props=obj.m_SavedProperties
    tex=dict(props.m_TexEnvs).get('_MainTex') or dict(props.m_TexEnvs).get('_BaseMap')
    return (tex.m_Texture.m_PathID if tex else 0,obj.m_Name)
def meshdata(o):
    h=MeshHandler(o.read());h.process()
    v=np.asarray(h.m_Vertices,float)
    uv=np.array(h.m_UV0,float)[:,:2] if h.m_UV0 else np.zeros((len(v),2))
    fs=[np.asarray(a,int).reshape(-1,3)+s.baseVertex for a,s in zip(h.get_triangles(),h.src.m_SubMeshes)]
    return v,uv,fs,h
@lru_cache(None)
def mesh(t):return meshdata(files[t[0]].objects[t[1]])
objects=[i for i,o in level.objects.items() if o.type.name=='GameObject']
def renderers():
    for i in objects:
        r=component(i,'MeshRenderer')
        if not r:continue
        mf=component(i,'MeshFilter')
        if not mf or not mf.m_Mesh.m_PathID:continue
        yield i,pp(mf.m_Mesh),r
if __name__=='__main__':
    rows=[];mm={}
    for i,t,r in renderers():
        s=r.m_StaticBatchInfo
        mats=[p.m_PathID if p.m_FileID==2 else 0 for p in r.m_Materials]
        if t[0]==2 and mats and mats[0]:mm.setdefault(t[1],mats)
        rows.append(f'{i:4} {int(active(i) and r.m_Enabled)} {str(pos(i).round(1)):23} {t[0]}:{t[1]}:{s.firstSubMesh} {str(mats)[:19]} {path(i)}')
    (work/'scene.txt').write_text('\n'.join(rows),'utf8')
    (work/'coords.txt').write_text('\n'.join(f'{i} {pos(i).round(2)} {path(i)}' for i in objects if not component(i,'RectTransform')),'utf8')
    print(Counter((t[0],bool(active(i) and r.m_Enabled))for i,t,r in renderers()))
    for i in [873,1056,609,2082,112,101,1278,1646]:print(i,path(i),pos(i).round(2),matrix(i)[:3,2].round(2))
    print('granny',[(n,mat(n))for n in [96,165]])
    for i in [10155,10156,10167]:
        r=get(i);j=r.m_GameObject.m_PathID;print(i,path(j),pos(j),get(r.m_Bones[0].m_PathID).m_GameObject.read().m_Name)
    print([(i,lib.objects[i].peek_name(),v) for i,v in mm.items() if re.search('key|wire|cut|hammer|tang|gun|house|bow|plug|wrench|car|teddy|teddy|batt|code|fuel|motor|arrow|meat|pepp|trap|stick',lib.objects[i].peek_name(),re.I)])
