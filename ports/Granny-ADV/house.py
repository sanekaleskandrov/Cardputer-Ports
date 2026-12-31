"""Flatten the level's static batches, keeping source UVs and swing-door identities."""
from scene import *
import subprocess
doors=[211,213,391,847,945,1022,1082,1093,1111,1462,1535,1662,1678,1709,1737,1807,1912]
doors+=[2026,126,198,209,245,246,446,447,935,1063,1117,1436,1547,1621,1787,2017,2018]
doors+=[515,625,756,850,868,1321,1409,1755,1835,2016,2094,2102]
locks={606:80,767:81,768:81,769:81,1575:82,1576:82,1955:84,1957:84,1958:84,
       1293:85,1294:85,1295:85,1296:85,1380:86,1356:87,818:88,1711:88,2055:88}
def movement(i):
    anim=component(i,'Animation')
    if anim:
        for ref in anim.m_Animations:
            a=lib.objects[ref.m_PathID].read()
            if 'open' not in a.m_Name.lower() or 'little' in a.m_Name.lower():continue
            for p in a.m_PositionCurves:
                if p.path:continue
                v=xyz(p.curve.m_Curve[-1].value)-xyz(p.curve.m_Curve[0].value)
                if parent(i):v=matrix(parent(i))[:3,:3]@v
                if np.linalg.norm(v)>.05:return [*v,0]
            for p in a.m_RotationCurves:
                if p.path:continue
                q=Rotation.from_quat(quat(p.curve.m_Curve[-1].value))*Rotation.from_quat(quat(p.curve.m_Curve[0].value)).inv()
                v=q.as_rotvec()
                if parent(i):
                    m=matrix(parent(i))[:3,:3]
                    v=(m/np.linalg.norm(m,axis=0))@v
                if abs(v[1])>.1:return [0,0,0,v[1]]
    return [0,0,0,1.54]
def build():
    triangles=[];textures={};bounds={};seen=set();count=0
    lm=[j.m_Lightmap.m_PathID for j in get(10199).m_Lightmaps]
    for i,t,r in renderers():
        if not active(i) or not r.m_Enabled or (t[0]==3 and i!=142):continue
        if re.search('GrannyParent/|/GrannyTest6/|/Player/|^Player/|^EscapeSpiderCellarScene/|^.*EndScene/|LightBox|^UsefulObjects/|^.*Camera/|^.*[Ss]now|^.*[Hh]alloween|^.*Christmas',path(i)):continue
        v,uv,parts,h=mesh(t)
        s=r.m_StaticBatchInfo
        if t[0]!=0:v=v@matrix(i)[:3,:3].T+pos(i)
        for j,m in enumerate(r.m_Materials):
            sub=s.firstSubMesh+j if t[0]==0 else j
            if sub>=len(parts):continue
            if not t[0]:
                assert (t,sub) not in seen;seen.add((t,sub))
            f=parts[sub]
            if not len(f):continue
            tex=mat(m.m_PathID)[0] if m.m_FileID==2 else 0
            if not (work/f'textures/{tex}.png').is_file():tex=0
            idx=textures.setdefault(tex,len(textures))
            points=v[f]
            if i in doors:
                flat=points.reshape(-1,3)
                bounds[i]=(flat.min(0),flat.max(0))
            a,b,c=points.transpose(1,0,2)
            area=np.linalg.norm(np.cross(a-b,a-c),axis=1)*.5
            light=-1;uv2=np.zeros_like(uv)
            if r.m_LightmapIndex<len(lm) and h.m_UV1:
                light=textures.setdefault(lm[r.m_LightmapIndex],len(textures))
                uv2=np.asarray(h.m_UV1)[:,:2]
                if t[0]:
                    st=r.m_LightmapTilingOffset
                    uv2=uv2*[st.x,st.y]+[st.z,st.w]
            tag=doors.index(i)+1 if i in doors else locks.get(i,0)
            tri=np.column_stack([np.concatenate([points,uv[f],uv2[f]],axis=2).reshape(-1,21),np.full(len(f),idx),np.full(len(f),tag),np.full(len(f),light)])
            triangles.append(tri[(area>.0004)&(np.abs(points).max(axis=(1,2))<120)])
            count+=1
    raw=np.vstack(triangles).astype('<f4')
    print('surfaces',count,len(seen),len(raw),len(textures),flush=True)
    raw.tofile(work/'scene.dat')
    with (root/'doors.inc').open('w') as dst:
        dst.write('constexpr Door doors[]={\n')
        for i in doors:
            a,b=bounds[i];c=(a+b)*.5;size=(b-a)*.5
            print(i,name(i),c.round(1),size.round(1))
            dst.write('{'+','.join('%.3ff'%x for x in [*c,*size,pos(i)[0],pos(i)[2],*movement(i)])+'},\n')
        dst.write('};\n')
    samples=[]
    with (work/'tex.dat').open('wb') as out:
        for tex in textures:
            im=Image.open(work/f'textures/{tex}.png').convert('RGB') if tex else Image.new('RGB',(1,1),(102,91,76))
            if tex not in lm:
                samples.append(np.asarray(im.resize((64,64)),float))
            out.write(struct.pack('<II',*im.size)+im.transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes())
    from scipy.spatial import cKDTree
    s=np.vstack(samples)
    sample=np.vstack([s*k+5 for k in [.25,.42,.6,.74,1]])
    palette=np.asarray(Image.fromarray(np.minimum(255,sample).astype('u1')).quantize(256).getpalette()).reshape(-1,3)
    rgb=np.indices((32,32,32)).reshape(3,-1).T*8+4
    index=cKDTree(palette).query(rgb)[1].astype('u1')
    index.tofile(work/'palette.dat')
    r,g,b=palette.T
    (root/'palette.inc').write_text('constexpr u16 palette[]={'+','.join(map(str,(r>>3)<<11|(g>>2)<<5|(b>>3)))+'};\n','ascii')
if __name__=='__main__':
    if '--reuse' not in sys.argv:build()
    if '--data' not in sys.argv:
        cc=Path(os.environ['TEMP'])/'opencode/cru-zig/ziglang/zig.exe'
        subprocess.run([cc,'c++','-O3','-UNDEBUG','-fno-exceptions','-std=c++17',root/'visibility.cpp','-o','pages.exe'],cwd=work,check=True)
        subprocess.run([work/'pages.exe'],cwd=work,check=True)
        shutil.copyfile(work/'world.bin',dest/'world.bin')
