"""Read Unity serialized data directly from the supplied APK. Never run Android code."""
from pathlib import Path
from zipfile import ZipFile
from collections import Counter, defaultdict
import re, json, hashlib, os, sys
import struct
import io

sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/frl-tools'))
import UnityPy
from UnityPy.helpers.MeshHelper import MeshHandler
from pyaxmlparser.axmlprinter import AXMLPrinter
import numpy as np

root=Path(__file__).resolve().parent
default=Path.home()/'Downloads'/'com.fengiiley.frlegends_217.xapk'
class Package:
    def __init__(self,path=default):
        digest=hashlib.sha256(path.read_bytes()).hexdigest()
        if digest=='24d87120a218a651e8556829d85381c46e88b865f16f7a2fb2e356fb8e4d0ed5':
            with ZipFile(path) as xapk:
                path=io.BytesIO(xapk.read('com.fengiiley.frlegends-217.apk'))
        elif digest!='a364198bb4c8bdec254283531da768192fb29afbaf3cd54b2c57eb4cdcff3ef5':
            raise ValueError('Expected the supplied build 217 APK')
        self.sha=digest
        self.env=UnityPy.Environment()
        groups=defaultdict(list)
        with ZipFile(path) as z:
            xml=AXMLPrinter(z.read('AndroidManifest.xml')).get_xml_obj()
            self.manifest={k.split('}')[-1]:v for k,v in xml.attrib.items()}
            for name in z.namelist():
                if not name.startswith('assets/bin/Data/'):continue
                n=name.split('/')[-1]
                base,_,part=n.partition('.split')
                if re.fullmatch(r'[0-9a-f]{32}|level\d+|sharedassets\d+\.assets|globalgamemanagers(?:\.assets)?|unity_builtin_extra|unity default resources',base):
                    groups[base].append((int(part or 0),name))
            for base,parts in groups.items():
                data=b''.join(z.read(name) for _,name in sorted(parts))
                if base=='globalgamemanagers':
                    self.scenes=[s.decode() for s in re.findall(rb'Assets/Scenes/[\w /-]+\.unity',data)]
                self.env.load_file(data,name=base)
        self.files=self.env.files
        self.resources=dict(next(o for o in self.objects('globalgamemanagers','ResourceManager')).read().m_Container)
    def objects(self,name,kind):
        return (o for o in self.files[name].objects.values() if o.type.name==kind)

def mesh_data(obj):
    m=MeshHandler(obj)
    m.process()
    v=np.asarray(m.m_Vertices,dtype=float)
    f=np.array([face for group in m.get_triangles() for face in group],dtype=np.int32).reshape(-1,3)
    if not len(f) or not np.isfinite(v).all() or f.min()<0 or f.max()>=len(v):
        raise ValueError('Invalid geometry')
    return v,f

if __name__=='__main__':
    apk=Package(Path(sys.argv[1]) if len(sys.argv)>1 else default)
    counts=Counter(o.type.name for f in apk.files.values() for o in f.objects.values())
    print(len(apk.files),counts.most_common(24))
    print(Counter(n.split('/')[0] for n in apk.resources).most_common(24))
    print('Cars:',[k for k in apk.resources if k.startswith('car/')])
    print('Parts:',Counter(k.split('/')[1] for k in apk.resources if k.startswith('part/')).most_common(30))
    maps=[]
    for i,scene in enumerate(apk.scenes):
        if '/Map/' not in scene:continue
        name=f'level{i}'
        d={'scene':scene,'id':i,'mesh_filters':0,'mesh_colliders':0,'box_colliders':sum(1 for _ in apk.objects(name,'BoxCollider'))}
        found={}
        for kind in ('MeshFilter','MeshCollider'):
            for o in apk.objects(name,kind):
                p=o.read().m_Mesh
                if not p.m_PathID:continue
                d['mesh_filters' if kind=='MeshFilter' else 'mesh_colliders']+=1
                found[p.m_FileID,p.m_PathID]=p
        d['unique_meshes']=len(found)
        d['unique_triangles']=0
        d['empty_meshes']=[]
        d['problems']=[]
        for p in found.values():
            try:
                obj=p.read()
                if not obj.m_VertexData.m_VertexCount and not obj.m_IndexBuffer and not obj.m_CompressedMesh.m_Vertices.m_NumItems:
                    d['empty_meshes'].append(obj.m_Name)
                    continue
                v,f=mesh_data(obj)
                d['unique_triangles']+=len(f)
            except Exception as e:
                d['problems'].append(repr(e)[:110])
        print(i,scene,d['unique_meshes'],d['unique_triangles'],len(d['problems']),d['problems'][:1])
        maps.append(d)
    report={'sha256':apk.sha,'manifest':apk.manifest,'unity':str(apk.files['globalgamemanagers'].unity_version),
            'counts':counts,'cars':[k for k in apk.resources if k.startswith('car/')],'tracks':maps}
    report['resource_paths']=Counter(k.split('/')[0] for k in apk.resources)
    report['db_entries']={}
    for key in ('cars','tracks','tires'):
        raw=apk.resources['data/db/'+key].deref().get_raw_data()
        start=(32+struct.unpack_from('<I',raw,28)[0]+3)&~3
        report['db_entries'][key]=struct.unpack_from('<I',raw,start)[0]
    print(report['db_entries'])
    (root/'inventory.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),'utf8')
