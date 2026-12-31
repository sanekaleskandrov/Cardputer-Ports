"""Bake the supplied Godot scene transforms, materials, meshes and sounds for TLD."""
from params import *
from PIL import Image
import texture2ddecoder as tex
import fast_simplification as simplify
from scipy.spatial import cKDTree
import math
sys.stdout.reconfigure(encoding='utf8')

def image(name):
    return decode(get(one('/'+re.escape(name.split('/')[-1])+r'-[^/]+\.ctex$')))
def decode(b):
    mode,w,h,levels,fmt=struct.unpack_from('<IHHII',b,36)
    if mode:return Image.open(io.BytesIO(b[56:])).convert('RGBA')
    if fmt in [4,5]:return Image.frombytes('RGB'if fmt==4 else 'RGBA',(w,h),b[52:]).convert('RGBA')
    fun={17:tex.decode_bc1,19:tex.decode_bc3,21:tex.decode_bc5,22:tex.decode_bc7}[fmt]
    return Image.frombytes('RGBA',(w,h),fun(b[52:],w,h),'raw','BGRA')
def pixels(arr):
    r,g,b=np.asarray(arr,dtype=np.uint16)[:,:,:3].transpose(2,0,1)
    return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
def inspect():
    a=Image.new('RGB',(800,480))
    for i,k in enumerate(['desert_sand2_3x3_1k_albedo.png','new_new_sand_albedo.png','asphalt4_2x2_1k_albedo.png','muddy_gravel_3x3_1k_albedo.png','clouds_alpha.png','loading_screen1.jpg','car01kmh_off.jpg','car01kmhOn.jpg','dashboardcar01.png','newmenubutton2.png','settings_wood.png','hpicon.png']):
        im=image(k);print(k,im.size);im.thumbnail((200,160));a.paste(im,(200*(i%4),160*(i//4)),im)
    a.save(tmp/'textures.png')

def matrix(t=None):
    a=np.eye(4)
    if t is not None:a[:3,:3]=np.array(t[:9]).reshape(3,3);a[:3,3]=t[9:]
    return a
def translation(x,y,z):
    a=np.eye(4);a[:3,3]=x,y,z;return a
def meshdata(s):
    n=s['vertex_count'];v=s['vertex_data']
    if s['format']&(1<<29):
        bounds=np.array(s['aabb']).reshape(2,3)
        xyz=bounds[0]+np.frombuffer(v,'<u2',4*n).reshape(n,4)[:,:3]*bounds[1]/65535
    else:xyz=np.frombuffer(v,'<f',3*n).reshape(n,3)
    faces=np.frombuffer(s['index_data'],'<H' if n<65536 else '<I')if 'index_data'in s else np.arange(n)
    return xyz,faces.astype(np.int32).reshape(-1,3)
@lru_cache(None)
def material(k):
    if not k:return np.array([146,144,140])
    d=resource(k)
    c=np.array(d.get('shader_parameter/albedo_color',d.get('albedo_color',(1,1,1,1))))[:3]
    name=d.get('shader_parameter/albedo_texture',d.get('albedo_texture'))
    if name:
        try:c=c*np.asarray(image(name).convert('RGB').resize((1,1)))[0,0]
        except (ValueError,KeyError):c=c*170
    else:c=c*240
    return np.maximum(c,16)
@lru_cache(40)
def swatch(name):
    try:return np.asarray(image(name).resize((96,96),Image.Resampling.BILINEAR))[:,:,:3].astype(float)
    except (ValueError,KeyError):return None

def albedo(s,k,f):
    # Sample each source face in texture space before collapsing UV seams.
    base=material(k)
    if not k or not s['format']&16 or 'attribute_data' not in s:return base
    d=resource(k)
    name=d.get('shader_parameter/albedo_texture',d.get('albedo_texture'))
    detail=not name
    if detail and d.get('shader_parameter/use_detail_albedo'):name=d.get('shader_parameter/detail_albedo')
    if not isinstance(name,str):return base
    im=swatch(name)
    if im is None:return base
    compressed=bool(s['format']&(1<<29))
    data=s['attribute_data'];stride=len(data)//s['vertex_count']
    uv=np.ndarray((s['vertex_count'],2),'<u2'if compressed else '<f',data,4 if s['format']&8 else 0,
                  (stride,2 if compressed else 4)).astype(float)
    if compressed:
        uv/=65535
        scale=s.get('uv_scale',(0,0))[:2]
        if any(scale):uv=(uv-.5)*scale
    uv=uv[f].mean(1)*d.get('shader_parameter/main_uv_scale',(1,1))+d.get('shader_parameter/main_uv_offset',(0,0))
    u,v=((uv%1)*96).astype(int).T
    c=im[v,u]/np.maximum(im.mean((0,1)),4)
    return base*(1+(.34 if detail else .84)*(c-1))

def piece(s,t,k,tag):
    xyz,f=meshdata(s);xyz=xyz@t[:3,:3].T+t[:3,3]
    if len(f) and np.isfinite(xyz).all():return xyz,f,albedo(s,k,f),tag,k
def model(k,mat=None,include=lambda i,n:True):
    a=scene(k);xf=[];visible=[];result=[]
    for j,(p,n,o,v)in enumerate(a):
        t=(xf[p]if 0<=p<j else mat if mat is not None else np.eye(4))@matrix(v.get('transform'))
        xf.append(t);visible.append(v.get('visible',True) and (p<0 or p>=j or visible[p]))
        if not visible[j]or not include(j,n):continue
        parts=[]
        if o and o.endswith('.glb'):
            glb=one('/'+re.escape(o.split('/')[-1])+r'-.*\.scn$')
            raw=scene(glb);tf=[]
            for h,(parent,name,_,obj)in enumerate(raw):
                over=next((x for pp,nn,oo,x in a if pp==j and nn==name),{})
                tr=(tf[parent]if parent>=0 else t)@matrix(over.get('transform',obj.get('transform')))
                tf.append(tr)
                if 'mesh'in obj and over.get('visible',True):parts.append((obj['mesh'],tr,over,name))
        if isinstance(v.get('mesh'),str):parts.append((resource(v['mesh']),t,v,n))
        if isinstance(v.get('mesh'),dict):parts.append((v['mesh'],t,v,n))
        for mesh,tr,over,name in parts:
            if isinstance(mesh,str):mesh=resource(mesh)
            for h,s in enumerate(mesh.get('_surfaces',[])):
                m=over.get('surface_material_override/'+str(h),'')
                if not isinstance(m,str):m=''
                if re.search('glass|uveg|invisible|shadow_only',m,re.I):continue
                chunk=piece(s,tr,m,str(j)+'/'+name)
                if chunk:result.append(chunk)
    return result
def obj(key,*args):return model(one('/'+key+'/'+key+r'\.tscn.remap$'),*args)
def car():
    parts=script('car01_parts')
    body=obj('car01',None,lambda j,n:j not in [351,360,369,378,491,492,495,496,497])
    out={'body':body}
    for i in [28,31,34,37,40,43,46,49,52,64,78,81,84]:
        h=re.findall(r'Vector3 \( (.*?) \)',parts[i]);t=matrix([float(s) for l in h for s in l.split(' , ')]if len(h)==4 else None)
        t[:3,:3]=t[:3,:3].T
        if len(h)==1:
            t[:3,3]=[float(s) for s in h[0].split(' , ')]
            if i==64:t[:3,:3]=[[0,0,1],[0,1,0],[-1,0,0]]
        if i==78:k=one('/car01_car01kmh.tscn.remap$')
        else:
            k=parts[i-1].split("'")[1].removeprefix('res://')
            if not k.startswith(('addons','assets')):k='assets/items/pickupable/parts/'+k
        name={28:'driver',40:'hood',43:'lid',52:'engine',64:'battery'}.get(i,'body')
        out.setdefault(name,[]).extend(model(k,t))
    out['wheel']=obj('tire_gumi')+obj('tire_felni')
    return out
def house():
    k='addons/tld_items/haz02_clean.tscn'
    a=scene(k)
    h=model(k,None,lambda j,n:j in [235,147])
    for i,(p,n,o,v)in enumerate(a):
        if o and ('/asztal.' in o or '/csap.' in o):
            h+=model(o,matrix(v.get('transform')))
    return {'house':h,'garage':model(k,None,lambda j,n:j==79)}
def info(label,m):
    if not len(m):print(label,'EMPTY');return
    v=np.concatenate([x[0]for x in m]);print(label,sum(len(x[1])for x in m),v.min(0).round(2),v.max(0).round(2))
def report():
    for k,m in (car()|house()).items():
        info(k,m)
        if k in ('house','body'):
            for x in m:
                if len(x[1])>60:info(x[3]+' '+x[4].split('/')[-1], [x])
    for k in ['cacti','ko01','halott_fa','villanyoszlop','benzinkut01','benzineskanna','oil_can','kolbasz','zsemle','kiflike','barrel','beer','post','kut','buszmegallo','oldpetrolstation','old_house','viztorony']:
        info(k,obj(k))
if __name__=='__main__':globals()[sys.argv[1]]()
