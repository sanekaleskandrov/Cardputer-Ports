"""Re-use a single volumetric tree from the Drift Park static batch."""
from assets import MeshHandler,np,Package
import fast_simplification as fs

def export(apk,table):
    r=next(o.read() for o in apk.objects('level19','MeshRenderer')
           if o.read().m_GameObject.read().m_Name=='GROUND_TREES1')
    g=r.m_GameObject.read()
    h=MeshHandler(next(x.component.read().m_Mesh.read() for x in g.m_Component if x.component.type.name=='MeshFilter'))
    h.process()
    faces=np.array(h.get_triangles()[r.m_StaticBatchInfo.firstSubMesh])
    # Ten trees of 224 triangles, followed by the background undergrowth.
    tri=faces[:224]
    points=np.array(h.m_Vertices)[tri]
    uv=np.array(h.m_UV0)[tri].mean(1)
    im=np.asarray(dict(r.m_Materials[0].read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read().image.convert('RGB'))
    rgb=im[((1-uv[:,1])*len(im)).astype(int)%len(im),(uv[:,0]*im.shape[1]).astype(int)%im.shape[1]].astype(float)
    center=points[:12].mean((0,1));center[1]=points[:,:,1].min()
    points-=center
    print('Tree bounds',points.min((0,1)),points.max((0,1)))
    verts=[];indices=[]
    for leaves,count in [(False,10),(True,42)]:
        mask=(rgb[:,1]>rgb[:,0])==leaves
        pts,ids=np.unique(points[mask].reshape(-1,3).round(3),axis=0,return_inverse=True)
        if not leaves:
            p,t=fs.simplify(pts,ids.reshape(-1,3).astype('i'),target_count=count)
        else:
            # Collapsing all the separate branches at once leaves holes in
            # the silhouette. Retain the outer six tips in each height band.
            p=[];t=[]
            for j,(lo,hi) in enumerate([(2.7,4.7),(4.9,6.45),(6.5,8.5),(8.6,10.7),(10.8,12.6)]):
                group=pts[(pts[:,1]>=lo)&(pts[:,1]<hi)]
                for k in range(6):
                    angle=(k+.2*(j%2))*np.pi/3
                    p.append(group[np.argmax(group[:,0]*np.cos(angle)+group[:,2]*np.sin(angle))])
                    a=j*6+k;b=j*6+(k+1)%6
                    if j:t.extend([[a-6,b-6,b],[b,a,a-6]])
                    if j==4:t.append([a,b,30])
            p.append([0,points[:,:,1].max(),0])
            p=np.array(p);t=np.array(t)
        mid=p[t].mean(1)
        for i,face in enumerate(t):
            nearest=np.argmin(((points[mask].mean(1)-mid[i])**2).sum(1))
            c=rgb[mask][nearest]
            f=.68+.024*mid[i,1]+.049*mid[i,0]-.028*mid[i,2] if leaves else .68
            red,green,blue=np.clip(c*f*[.92,1.04,1.04],0,255).astype(int)
            col=(red>>3)*2048+(green>>2)*32+(blue>>3)
            indices.append([*(face+len(verts)),col&255,col>>8])
        verts.extend(p)
    q=np.round(np.array(verts)*[16,7,16]).astype(int)
    assert abs(q).max()<128 and len(q)<256
    print('Tree',len(q),len(indices))
    table('int8_t','treeV',q)
    table('uint8_t','treeT',indices)
    # Keep the trunk, lower and central rings and the crown tip. At 75 m
    # the whole canopy is under 25 pixels tall on the Cardputer.
    bottom=len(q)-31
    far=indices[:len(indices)-54]
    for k in range(6):
        a=bottom+k;b=bottom+(k+1)%6
        for u,v,w,t in ((a,b,b+12,k*2),(b+12,a+12,a,k*2+1),(a+12,b+12,bottom+30,24+2*k)):
            far.append([u,v,w,*indices[-54+t][3:]])
    table('uint8_t','farTree',far)

def write(apk):
    import os
    from pathlib import Path
    with (Path(os.environ['TEMP'])/'opencode/frl-build/trees.h').open('w') as f:
        def table(kind,name,x):
            print('static const',kind,name+'[]={',file=f)
            for row in x:print(','.join(map(str,row))+',',file=f)
            print('};',file=f)
        export(apk,table)

if __name__=='__main__':write(Package())
