"""Reproduce the scene camera and UI curves. Every 3D shot uses a movable 3D camera."""
from assets import *
import subprocess
from scipy.spatial.transform import Rotation
def paths():
    ending=load('sharedassets3.assets')
    shots=Bank('cuts')
    owners={}
    for i in objects:
        q=component(i,'Animation')
        if q:
            for p in q.m_Animations:owners.setdefault(p.m_PathID,i)
    pages=[[],[]]
    for row in json.loads((root/'catalog.json').read_text('utf8'))['AnimationClip']:
        i=row['id'];end=i in (18,20)
        if i not in (1321,1322,1329,1332,1334,1356,1357,1361,1362,1407,1408,1409,1410,1411,1412,1413,1414,1439,1440,1451,1452,1470,1471,1472,1478,1480,1485,18,20,58,9,10,11,12,13):
            shots.add(b'\0'*8);continue
        q=(ending if end else files[4] if i==58 else files[6] if i<14 else lib).objects[i].read()
        tracks,duration=curves(q)
        n=max(2,min(330,round(duration*18)+1));times=np.linspace(0,duration,n)
        def cols(v):return np.stack([np.interp(times,v[:,0],col) for col in v.T[1:]],1)
        if i<=13 or i==58:
            data=np.zeros((n,6));data[:,2]=1
            for j,c in enumerate(q.m_FloatCurves):
                if c.attribute not in ('m_AnchoredPosition.x','m_AnchoredPosition.y','m_Color.a'):continue
                k=('m_AnchoredPosition.x','m_AnchoredPosition.y','m_Color.a').index(c.attribute)
                data[:,k]=cols(tracks[zlib.crc32(c.path.encode()),5+j])[:,0]
            if (0,2) in tracks:data[:,3]=Rotation.from_quat(cols(tracks[0,2])).as_euler('xyz')[:,2]
            shots.add(struct.pack('<If',n,duration)+data.astype('<f4').tobytes());continue
        owner=None if end else owners[i]
        base=np.eye(4) if end else matrix(parent(owner)) if parent(owner) else np.eye(4)
        if end:base[:3,3]=[.87172586,-.08023264,52.14127]
        pathID=zlib.crc32(b'CameraShakeAnim') if i in (1407,1408) else 0
        if i in (1407,1408):base=matrix(owner)
        t=cols(tracks[pathID,1]) if (pathID,1) in tracks else np.tile(xyz(tr(owner).m_LocalPosition),(n,1))
        r=Rotation.from_quat(cols(tracks[pathID,2])).as_matrix() if (pathID,2) in tracks else np.tile(np.eye(3),(n,1,1))
        pos=t@base[:3,:3].T+base[:3,3];rot=base[:3,:3]@r
        rot/=np.linalg.norm(rot,axis=1,keepdims=True)
        x,y,z=rot[:,:,2].T
        yaw=np.arctan2(x,z);pitch=np.arcsin(np.clip(y,-1,1))
        roll=np.arctan2(rot[:,1,0],rot[:,1,1])
        ids=[]
        for p in pos:
            group=pages[int(end)]
            if not group or np.linalg.norm(group[-1][0]-p)>3.2:group.append([p])
            else:group[-1].append(p)
            ids.append(len(group)-1+(len(pages[0]) if end else 0))
        data=np.column_stack((pos,yaw,pitch,roll,ids)).astype('<f4')
        shots.add(struct.pack('<If',n,duration)+data.tobytes())
    shots.close()
    return pages
def outside(folder):
    f=load('level3');lib3=load('sharedassets3.assets')
    textures=[lib3.objects[i].read().image for i in (10,12,11)]
    textures.extend(lib.objects[mat(i)[0]].read().image for i in (278,279))
    with (folder/'tex.dat').open('wb')as out:
        for im in textures:out.write(struct.pack('<II',*im.size)+im.convert('RGB').transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes())
    with (folder/'scene.dat').open('wb')as out:
        for j in (1,2,3):
            v,u,parts,h=meshdata(f.objects[j]);uv=np.array(h.m_UV1)[:,:2]
            for ix,part in enumerate(parts):
                tx=0 if j==2 and ix==0 else 1 if j==3 else 3 if len(part)==72 else 4
                data=np.column_stack([np.concatenate([v[part],u[part],uv[part]],axis=2).reshape(-1,21),np.full(len(part),tx),np.zeros(len(part)),np.full(len(part),2)])
                out.write(data.astype('<f4').tobytes())
def build():
    groups=paths();out=Bank('views')
    folder=work/'shots';folder.mkdir(exist_ok=True)
    for j,group in enumerate(groups):
        shutil.copyfile(work/'palette.dat',folder/'palette.dat')
        if not j:
            for file in ('scene.dat','tex.dat'):shutil.copyfile(work/file,folder/file)
        else:outside(folder)
        with (folder/'eyes.dat').open('wb')as f:
            for pts in group:
                v=np.array(pts)[np.linspace(0,len(pts)-1,min(len(pts),8)).astype(int)]
                f.write(struct.pack('<I',len(v))+v.astype('<f4').tobytes())
        subprocess.run([work/'pages.exe'],cwd=folder,check=True)
        with (folder/'world.bin').open('rb') as f:
            for i in range(len(group)):
                f.seek(i*8);offset,length=struct.unpack('<II',f.read(8));f.seek(offset)
                out.add(f.read(length))
    out.close()
if __name__=='__main__':build()
