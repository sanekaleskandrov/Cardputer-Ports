"""GoldSrc Studio v10 skeleton/triangle decoder, viewmodel and NPC baker."""
from world import *
from arsenal import sequences,cs_names,cs_sounds,hl_sounds,cs_skins
from scipy.spatial.transform import Rotation
from scipy.spatial import cKDTree
from scipy.io.wavfile import read
from scipy.signal import resample_poly
import fast_simplification as fs
import subprocess,ctypes

class Model:
    def __init__(self,path):
        self.d=d=path.read_bytes()
        assert d[:4]==b'IDST' and get('<i',d,4)[0]==10
        n,i=get('<ii',d,140)
        self.names=[name(d[i+j*112:i+j*112+32]) for j in range(n)]
        self.bones=[get('<i28x12f',d,i+j*112+32) for j in range(n)]
        n,i=get('<ii',d,164)
        self.path=path
        self.seq=[get('<i64xi28xi',d,i+j*176+56) for j in range(n)]
        td=d if get('<i',d,180)[0] else path.with_name(path.stem+'t.mdl').read_bytes()
        n,i=get('<ii',td,180)
        self.images=[];self.chrome=[]
        for j in range(n):
            w,h,k=get('<iii',td,i+80*j+68)
            self.chrome.append(get('<i',td,i+80*j+64)[0]&2)
            self.images.append(np.frombuffer(td,np.uint8,768,k+w*h).reshape(-1,3)[np.frombuffer(td,np.uint8,w*h,k).reshape(h,w)])
        skin=get('<i',td,200)[0]
        n,i=get('<ii',d,204)
        self.tri=[];self.tex=[];self.uv=[];self.xyz=[];self.bone=[]
        for j in range(n):
            p=get('<i',d,i+j*76+72)[0]
            nm,mo,nv,bi,vi=get('<5i',d,p+72)
            offset=len(self.xyz)
            self.xyz.extend(np.frombuffer(d,'<f4',nv*3,vi).reshape(nv,3))
            self.bone.extend(d[bi:bi+nv])
            for h in range(nm):
                _,k,t=get('<iii',d,mo+h*20)
                mat=get('<H',td,skin+t*2)[0]
                while True:
                    num=get('<h',d,k)[0];k+=2
                    if not num:break
                    batch=[get('<hhhh',d,k+j*8) for j in range(abs(num))]
                    k+=8*abs(num)
                    for j in range(2,len(batch)):
                        face=[batch[j-2 if num>0 else 0],batch[j-1],batch[j]]
                        if num>0 and j%2:face.reverse()
                        self.tri.append([offset+v[0] for v in face])
                        self.uv.append([v[2:] for v in face]);self.tex.append(mat)
        self.xyz=np.column_stack((self.xyz,np.ones(len(self.xyz))))
        self.tri=np.array(self.tri,np.int32);self.uv=np.array(self.uv,np.float32)
        self.tex=np.array(self.tex)
    def pose(self,seq,t,parent=None,center=False):
        frames,offset,group=self.seq[seq]
        if center:
            # CS aiming sequences have a 3x3 pitch/yaw grid; index zero aims up.
            blends=get('<i',self.d,get('<i',self.d,168)[0]+176*seq+120)[0]
            if blends==9:offset+=4*12*len(self.bones)
        data=self.path.with_name(f'{self.path.stem}{group:02}.mdl').read_bytes() if group else self.d
        frame=round(t*(frames-1))
        mats=[]
        for i,b in enumerate(self.bones):
            if parent and self.names[i] in parent:
                mats.append(parent[self.names[i]])
                continue
            loc=np.array(b[1:7])
            for j,off in enumerate(get('<6H',data,offset+i*12)):
                if not off:continue
                p=offset+i*12+off;k=frame
                while True:
                    valid,total=data[p:p+2]
                    assert total
                    if k<total:break
                    p+=2+valid*2;k-=total
                loc[j]+=b[7+j]*get('<h',data,p+2*min(k+1,valid))[0]
            m=np.eye(4);m[:3,:3]=Rotation.from_euler('xyz',loc[3:]).as_matrix();m[:3,3]=loc[:3]
            mats.append(m if b[0]<0 else mats[b[0]]@m)
        self.transforms=dict(zip(self.names,mats))
        return np.einsum('ijk,ik->ij',np.array(mats)[self.bone],self.xyz)[:,:3]
    def npc(self,seq,attack,prop=False):
        player=self.path.stem in cs_skins+['vip']
        attach=None
        if self.path.stem in cs_skins:
            attach='p_ak47' if self.path.stem in cs_skins[:4] else 'p_m4a1'
        if attach:
            weapon=Model(steam/'cstrike/models'/(attach+'.mdl'))
            self.tri=np.concatenate([self.tri,weapon.tri+len(self.xyz)])
            self.uv=np.concatenate([self.uv,weapon.uv])
            self.tex=np.concatenate([self.tex,weapon.tex+len(self.images)])
            self.images+=weapon.images
        poses=[]
        frames=[(seq,0),(seq,.25),(seq,.5),(seq,.75),(attack,.48)]
        if player:frames.append((101,1))
        for s,t in frames:
            pose=self.pose(s,t,center=player and s==attack)
            if attach:pose=np.vstack([pose,weapon.pose(0,0,self.transforms)])
            poses.append(pose)
        poses=np.array(poses)
        poses[:,:,2]-=poses[0,:,2].min()
        # Match reduced vertices and triangle colours against the reference pose.
        original=poses[0]
        target=150 if prop else 300
        v,tri=fs.simplify(original.copy(),self.tri.copy(),target_count=target) if len(self.tri)>target else (original,self.tri)
        if len(v)>240:v,tri=fs.simplify(original.copy(),self.tri.copy(),target_count=205)
        assert len(v)<=255 and len(tri)<=390
        closest=cKDTree(original).query(v)[1]
        reduced=poses[:,closest]+(v-original[closest])
        indices=cKDTree(original[self.tri].mean(1)).query(v[tri].mean(1))[1]
        colors=[]
        for k in indices:
            im=self.images[self.tex[k]];x,y=self.uv[k].mean(0).astype(int)
            colors.append(im[y%len(im),x%im.shape[1]])
        scale={'garg':.5,'big_mom':.5,'nihilanth':.08}.get(self.path.stem,1.5)
        coords=np.clip(np.rint(reduced*scale),-128,127).astype(np.int8)
        if prop:coords=coords[:1]
        return pack('<HH',len(v),len(tri))+coords.tobytes()+tri.astype('u1').tobytes()+rgb565(np.clip(np.array(colors)*1.17,0,255))
    def frame(self,seq,t,cs):
        v=self.pose(seq,t)
        frame=np.zeros((90,160,4),'u1')
        depth=np.zeros((90,160),'f')
        for i,im in enumerate(self.images):
            mask=self.tex==i
            data=np.ascontiguousarray(np.concatenate([v[self.tri[mask]],self.uv[mask]],axis=2),dtype='f')
            if self.chrome[i]:
                a=data[:,:,:3]
                normals=np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0])
                normals/=np.maximum(.001,np.linalg.norm(normals,axis=1,keepdims=True))
                data[:,:,3:]=((.5+.43*normals[:,1:])*im.shape[1::-1])[:,None]
            raster(len(data),im.shape[1],im.shape[0],int(cs),*[ctypes.c_void_p(a.ctypes.data) for a in (data,im,frame,depth)])
        return frame

guns={g:list(sequences(g))for g in maps}
npcs={'HL1':[('zombie',10,8),('headcrab',4,10),('islave',6,12),('hgrunt',1,18),('scientist',0,13),('barney',4,0),
             ('houndeye',3,10),('bullsquid',1,10),('agrunt',3,19),('controller',9,5),('hassassin',3,5),
             ('sentry',2,1),('garg',4,6),('big_mom',2,5),('nihilanth',0,1),('gman',0,7)],
      'CS1':[(f'player/{skin}/{skin}',4,33) for skin in cs_skins]+[('hostage',0,13),('player/vip/vip',4,19)]}
sounds={'HL1':'weapons/pl_gun3 weapons/cbar_miss1 weapons/hks1 weapons/sbarrel1 weapons/reload1 player/pl_pain2 weapons/cbar_hitbod1 items/gunpickup2 headcrab/hc_attack1 zombie/zo_attack1 player/pl_step1 weapons/electro4',
        'CS1':'weapons/glock18-1 weapons/ak47-1 weapons/usp_unsil-1 weapons/m4a1_unsil-1 weapons/ak47_clipin player/bhit_flesh-1 player/headshot1 radio/letsgo radio/terwin radio/ctwin player/pl_step1 radio/bombpl radio/bombdef weapons/c4_beep1 weapons/c4_explode1'}
def bake(g):
    dest=folder(g);cs=g=='CS1';game=steam/('cstrike' if cs else 'valve')
    with (dest/'props.bin').open('wb') as f:
        for m in (['w_c4'] if cs else ['w_suit','crystal','w_crowbar','w_medkit','w_battery','w_9mmclip','w_shotgun']):
            data=Model(game/'models'/(m+'.mdl')).npc(0,0,True)
            assert len(data)<=1280
            f.write(data.ljust(1280,b'\0'))
    if '--props' in sys.argv:return
    from gameui import bake_ui
    bake_ui(g)
    if not (dest/'state.sav').exists():
        (dest/'state.sav').write_bytes(b''.join(bytes(496)+f'GOLD-{g}-SAVE01'.encode()+bytes([i]) for i in range(2)))
    bake_actors(g)
    clips=sounds[g].split()
    if cs:
        clips+=['radio/rescued']+['weapons/'+cs_sounds.get(m,m+'-1') for m in cs_names]
        clips+=['radio/hosdown','radio/vip','radio/ct_enemys','radio/go']
        clips+=['weapons/'+s for s in 'usp1 m4a1-1 knife_stab zoom usp_silencer_on usp_silencer_off m4a1_silencer_on m4a1_silencer_off'.split()]
    else:
        clips+='weapons/explode3 fvox/hev_logon weapons/357_reload1 weapons/xbow_reload1'.split()
        clips+=['weapons/'+s for s in hl_sounds]
        clips+=['tride/c0a0_tr_'+s for s in 'gmorn time dest noeat emerg tourn jobs haz arrive exit'.split()]
        clips+='barney/c1a0_ba_desk scientist/c1a0_sci_gm fvox/hev_logon barney/c1a0_ba_hevyes scientist/c1a0_sci_ctrl1a scientist/c1a0_sci_samp scientist/c1a0_sci_crit1a scientist/c1a0_sci_getaway'.split()
        clips+='weapons/glauncher weapons/dbarrel1 houndeye/he_blast1 bullchicken/bc_attack1 agrunt/ag_fire1 controller/con_attack1 weapons/pl_gun3'.split()
        clips+='turret/tu_fire1 garg/gar_attack1 gonarch/gon_attack1 nihilanth/nil_now_die nihilanth/nil_die gman/gman_offer gman/gman_wise gman/gman_noregret'.split()
        clips+='scientist/heal1 scientist/letsgo barney/letsgo items/medcharge4 items/suitcharge1'.split()
    assert len(clips)<=64
    with (dest/'audio.bin').open('wb') as f:
        f.write(bytes(512))
        directory=[]
        for s in clips:
            path=game/'sound'/(s+'.wav')
            if not path.exists():path=steam/'valve/sound'/(s+'.wav')
            rate,wave=read(path)
            a=wave.astype('f')-(128 if wave.dtype==np.uint8 else 0)
            if a.ndim>1:a=a.mean(1)
            a=resample_poly(a,8000,rate)
            a*=105/max(1,np.abs(a).max());a[-64:]*=np.linspace(1,0,64)
            align(f);directory.append(pack('<II',f.tell(),len(a)))
            f.write(a.astype('i1').tobytes())
        f.seek(0);f.write(b''.join(directory))
    sheet=Image.new('RGB',(160*4,90*len(guns[g])),'#569395')
    with (dest/'guns.bin').open('wb') as f:
        for j,(m,idle,fire,reload) in enumerate(guns[g]):
            model=Model(game/'models'/(m+'.mdl'))
            for k,(s,t) in enumerate([(idle,0),(fire,.12),(fire,.32),(fire,.58)]+[(reload,t) for t in (.1,.25,.4,.55,.72,.88)]):
                a=model.frame(s,t,cs)
                if k in (0,1,2,6):sheet.paste(Image.fromarray(a),(160*min(3,k),90*j),Image.fromarray(a[:,:,3]))
                im=Image.fromarray(a[:,:,:3]).quantize(255)
                palette=rgb565(np.array(im.getpalette()).reshape(-1,3))
                f.write((b'\0\0'+palette).ljust(512,b'\0'))
                f.write(np.where(a[:,:,3],np.asarray(im)+1,0).astype('u1').tobytes().ljust(14848,b'\0'))
    sheet.save(root/(g+'-models.png'))
def bake_actors(g):
    cs=g=='CS1'
    game=steam/('cstrike' if cs else 'valve')
    actors=[]
    for m,a,b in npcs[g]:
        actor=Model(game/'models'/(m+'.mdl')).npc(a,b)
        print(m,len(actor))
        assert len(actor)<=(4608 if cs else 4224)
        actors.append(actor.ljust(5632,b'\0'))
    (folder(g)/'actors.bin').write_bytes(b''.join(actors))

def prepare(game):
    import tempfile
    global raster
    with tempfile.TemporaryDirectory() as tmp:
        dll=Path(tmp)/'gold-raster.dll'
        subprocess.run([sys.executable,'-m','ziglang','cc','-shared','-O2',root/'raster.c','-o',dll],check=True,cwd=tmp)
        library=ctypes.CDLL(str(dll))
        raster=library.draw
        raster.restype=None
        try:
            bake(game)
        finally:
            import _ctypes
            raster=None
            _ctypes.FreeLibrary(library._handle)

if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description='Build local GoldDeck microSD data from Steam on Windows')
    parser.add_argument('game',choices=maps)
    game=parser.parse_args().game
    levels=maps[game]
    mod='cstrike' if game=='CS1' else 'valve'
    for level in levels:
        if not (steam/mod/'maps'/(level+'.bsp')).is_file():
            parser.error(f'Check HL_ROOT: missing {mod}/maps/{level}.bsp in {steam}')
    prepare(game)
    for i,level in enumerate(levels):
        print(f'{i+1}/{len(levels)} {level}',flush=True)
        World(game,level).save(folder(game)/mapfile(i))
    print('Ready:',folder(game))
