"""Bake the counter from the APK's full meshes, before ADV mesh reduction."""
from bake import *
from UnityPy.helpers.MeshHelper import MeshHandler
from scipy.spatial.transform import Rotation
import moderngl as gl

scene=data('scene')
ctx=gl.create_standalone_context()
ctx.enable(gl.DEPTH_TEST)
program=ctx.program(vertex_shader='''
#version 330
in vec3 pos;
in vec2 uv;
out vec2 tex;
out vec3 world;
uniform int layer;
void main(){
    world=pos;
    tex=vec2(uv.x,1.-uv.y);
    if(layer==2) gl_Position=vec4(-pos.x/.253,(pos.y-.05)/.31,-pos.z,1);
    else {
        float z=-.43-pos.z;
        float f=layer==0?163.:131.;
        gl_Position=vec4(-pos.x*f/120.,(pos.y-1.61)*f/67.5,z-.15,z);
    }
}
''',fragment_shader='''
#version 330
in vec2 tex;
in vec3 world;
uniform sampler2D skin;
uniform int kind;
out vec4 color;
void main(){
    vec4 c=texture(skin,tex);
    if(c.a<.32)discard;
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    float l=.48+.53*abs(dot(n,normalize(vec3(.4,.8,.55))));
    vec3 rgb=c.rgb*l*vec3(.62,.42,.55)+vec3(.035,.012,.044);
    if(kind==1)rgb=c.rgb*vec3(.91,.79,.96)+vec3(.09,.015,.05);
    if(kind==2)rgb=c.rgb*.28+vec3(.98,.64,.90);
    if(kind==3)rgb=c.rgb*.55+vec3(.103,.016,.093);
    if(kind==4)rgb=c.rgb;
    if(kind==5)rgb=c.rgb*vec3(.47,.35,.41)+vec3(.02,.01,.025);
    color=vec4(rgb,1.);
}
''')
groups=[{'sm_shelf01','sm_centerbottle01','sm_centerbottle02','sm_centerbottle03','sm_sidebottle01'},
        {'sm_table01','sm_tablemat','sm_candle1','sm_cakestand_object_1','book_wleidix_mid','book_wldobay_mid','sm_dice_1','sm_dices_dnd_d20'},
        {'sm_board01','sm_boardtube01'}]
def load():
    shapes={}
    for e in apk.infolist():
        if len(e.filename.split('/')[-1])!=32:continue
        with apk.open(e) as fp:head=fp.read(150)
        if head[8:12]!=b'\0\0\0\x16' or struct.unpack_from('<I',head,head.index(0,48)+10)[0]!=21:continue
        env=UnityPy.load(apk.read(e))
        for o in env.objects:
            if o.type.name!='Mesh':continue
            name=o.peek_name().lower()
            if not any(name in g for g in groups):continue
            mesh=MeshHandler(o.read());mesh.process()
            xyz=np.asarray(mesh.m_Vertices)
            uv=np.asarray(mesh.m_UV0)[:,:2] if mesh.m_UV0 else np.zeros((len(xyz),2))
            faces=[np.asarray(a,int)+sub.baseVertex for a,sub in zip(mesh.get_triangles(),mesh.src.m_SubMeshes)]
            images=[a.read().image.convert('RGBA') for a in env.objects if a.type.name=='Texture2D' and a.peek_name().lower().endswith(('_c','_basecolor'))]
            shapes[name]=xyz,uv,faces,images or [Image.new('RGBA',(1,1),'#403040')]
    return shapes

def draw(xyz,uv,tri,im,kind):
    if not len(tri):return
    buf=ctx.buffer(np.column_stack((xyz,uv))[tri].astype('f4').tobytes())
    obj=ctx.simple_vertex_array(program,buf,'pos','uv')
    tex=ctx.texture(im.size,4,im.tobytes());tex.use()
    program['kind']=kind
    obj.render()
    obj.release();buf.release();tex.release()

def render(shapes,k):
    size=(60,72) if k==2 else (240,135)
    target=ctx.simple_framebuffer(tuple(n*5 for n in size),components=4)
    target.use();target.clear(0,0,0,0)
    program['layer']=k
    if k==0:
        draw([[x,y,-4.47] for x in (-1.68,1.68) for y in (0,3.54)],np.zeros((4,2)),[[0,1,2],[2,1,3]],Image.new('RGBA',(1,1),'#facffa'),2)
        for side in (-1,1):
            draw([[x*side,y,-4.04] for x in (1.03,1.62) for y in (0,3.3)],np.zeros((4,2)),[[0,1,2],[2,1,3]],Image.new('RGBA',(1,1),'#e368cd'),2)
    for m in scene['meshes']:
        name=m['m']
        if name not in groups[k]:continue
        xyz,uv,faces,images=shapes[name]
        pts=Rotation.from_quat(m['q']).apply(xyz*m['s'])+m['p']
        if k==2:pts=Rotation.from_euler('y',-35,degrees=True).apply(pts-[-.71,1.7,-1.71])
        for i,tri in enumerate(faces):
            im=images[min(i,len(images)-1)]
            kind=5 if k==2 else 0
            if m['t']:im=texture(m['t']);kind=1
            if name=='sm_shelf01' and i:kind=3
            if name=='sm_tablemat':
                im=Image.new('RGBA',(512,256),'#120e1c')
                im.alpha_composite(resize(texture('frame'),512,256));kind=4
            draw(pts,uv,tri,im,kind)
    image=Image.frombytes('RGBA',target.size,target.read(components=4)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    target.release()
    if k==2:return resize(image,*size)
    if k==0:
        wood=resize(texture('t_woodwall01_c'),*image.size)
        bg=Image.new('RGBA',image.size,'#100d19')
        bg=Image.blend(bg,wood,.33)
        bg.alpha_composite(image);image=bg
    rgb=np.array(image,dtype=float)
    y,x=np.mgrid[:675,:1200]/5
    if k==0:
        light=np.maximum(rgb[:,:,0]-128,0)
        glow=cv2.GaussianBlur(light,(0,0),17)
        rgb[:,:,:3]+=glow[:,:,None]*[1.65,.45,1.22]
        rgb[:,:,:3]+=(np.exp(-((x-120)/94)**2-((y-68)/80)**2))[:,:,None]*[24,5,16]
    rgb[:,:,:3]*=np.clip(1.1-.79*((x-120)/120)**4-.46*((y-63)/72)**6,.16,1)[:,:,None]
    return resize(Image.fromarray(np.uint8(np.clip(rgb,0,255))),*size)

def scenery():
    shapes=load()
    back,table,board=[render(shapes,k) for k in range(3)]
    back.alpha_composite(table)
    return back,board

def build():
    back,board=scenery()
    pc=Path(sys.argv[2] if len(sys.argv)>2 else 'D:/Games/PUKEY GODDESS SHOT TRICK/DIGITAL ARTWORKS')/'Illust'
    buf=bytearray(512)
    entries=[]
    def put(key,frames,fps=0):
        if isinstance(frames,Image.Image):frames=[frames]
        w,h=frames[0].size
        assert all(im.size==(w,h) for im in frames)
        buf.extend(bytes(-len(buf)%512))
        struct.pack_into('<I4H',buf,len(entries)*12,len(buf),w,h,len(frames),fps)
        for im in frames:buf.extend(encode(im))
        entries.append(key)
    put('Bar',back)
    put('Board',board)
    frame=resize(texture('frame'),240,135)
    logo=fit(texture('logo_en'),99,51)
    frame.alpha_composite(logo,((240-logo.width)//2,15))
    put('Frame',frame)
    put('Panel',resize(texture('box'),184,48))
    for key in ('hand_l','hand_r_on','obi_pink','obi_green','banner','btn_line'):
        put(key,resize(texture(key),*( (62,16) if key.startswith('hand') else (60,12) if key=='btn_line' else (100,10))))
    for key,count,w,h in [('wait',4,48,71),('cheer',7,80,104),('drink',12,116,49),('yes',5,52,57),('no',6,49,58)]:
        put(key,[resize(texture(f'{key}_{i}'),w,h) for i in range(count)],12)
    for e in scene['effects'][:3]:
        # A fixed pivot preserves the squash, splash and bounce of the glass.
        put(e['id'],[resize(texture(f['t']).crop((270,110,754,900)),18,29) for f in e['frames']],24)
    anims=data('anims')
    for book in anims['books'][:9]:
        images=[resize(texture(book['name']+'_'+str(i)),106,75) for i in range(11)]
        put(book['key'],[images[i] for i in book['frames'][::2]],12)
    put('Flame',[resize(crop(texture(f['t'])),5,16) for f in scene['sprites'][0]['frames']],24)
    mouths=[];frames=[]
    from media import names
    for m in anims['mouths']:
        start=len(frames)
        for field in ('small','large'):
            a=m[field]
            for tex in a['tex']:
                im=Image.new('RGBA',(20,16))
                im.alpha_composite(resize(texture(tex),round(a['w']/16),round(a['h']/16)),(round((a['x']-1920)/16)+10,round(a['ys'][0]/16)-46))
                frames.append(im)
        mouths.append((names.index('movie_'+m['movie']),start,len(a['tex'])))
    put('Mouth',frames,1)
    put('Host',[resize(crop(Image.open(pc/f'Other/FemmeSoule_Stand0{i}.png')),84,196) for i in [1,2]],1)
    for key in ('Demonliver','Baddrunk'):
        put(key,resize(crop(Image.open(pc/f'Item/Item_Card_{key}.png')),32,56))
    for key in ('Silver','Gold','Goddess'):
        put(key,fit(Image.open(pc/f'Item/Item_Key_{key}.png'),20,36))
    assert len(entries)*12<=504
    buf[504:512]=b'PGS03ART'
    (dest/'art.bin').write_bytes(buf)
    with (root/'stage.inc').open('w',encoding='utf8') as f:
        f.write('namespace Stage {enum { '+', '.join(entries)+', Count };\n')
        f.write('constexpr int16_t mouths[][3]={'+','.join('{%d,%d,%d}'%m for m in mouths)+'};\n')
        f.write('constexpr int8_t cutins[]={'+','.join(str({'Bottle':0,'Rule':1,'Card':2}.get(a['cutIn'],1)) for a in data('rules')['famSkills'])+'};\n')
        f.write('constexpr int8_t glasses[]={'+','.join(str(round(131*m['p'][0]/(.43+m['p'][2]))) for m in reversed(scene['glasses']))+'};\n}\n')
    print(len(entries),'stage assets',len(buf),'bytes')

if __name__=='__main__':build()
