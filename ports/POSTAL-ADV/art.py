"""Repack the local CHAN files. Vertices stay in 3D until rasterization on the S3."""
from postal import *
from PIL import ImageDraw, ImageFont, ImageOps, ImageEnhance
import wave,re
from scipy.signal import resample_poly

def channel(name,ext):
    b=models[f'3d/{name}.{ext}']
    assert b[:4]==b'CHAN' and b[6] in (1,2)
    n=struct.unpack_from('<I',b,22)[0]
    o=26 if b[6]==1 else 30
    if ext=='mesh':
        return np.frombuffer(b,'<u2',3*struct.unpack_from('<H',b,o)[0],o+2).reshape(-1,3)
    if ext=='tex':
        assert b[o+2]&1
        return np.frombuffer(b,'u1',struct.unpack_from('<H',b,o)[0],o+4)
    if ext=='trans':
        assert b[6]==1
        return np.frombuffer(b,'<f4',n*16,o).reshape(n,4,4)
    assert b[6]==1
    nv=struct.unpack_from('<I',b,o)[0]
    return np.frombuffer(b,'<f4',n*(nv*4+1),o).reshape(n,-1)[:,1:].reshape(n,nv,4)[:,:,:3]

people=['main','cop','gnr','rockt','grnd','swat','mi','man','woman','kid']
props=['machinegun','shotgun','spraygun','launcher','flmthrower','napalmer','pistol',
       'barrel_still','health','kevlarvest','shotshells','grenadeicon','fuel','missileicon','minecrate','backpackicon']
extra=['miner','protestor','gramps']
skins=('grnd0 rockt0 gnr0 cop0 miner0 swat0 kid0 protestor0 cop1 mi0 con0 man0 woman0 con1 con1 '
       'grnd2 grnd0 rockt0 rockt1 gnr0 gnr0 cop0 cop2 miner0 miner1 swat0 swat0 cop1 man1 woman1 cop1 '
       'emp20 emp21 emp22 emp23 emp24 emp25 emp26 emp27 emp28 emp29 emp210 emp211 man0 '
       'gramps gramps2 gramps3 gramps4 gramps5 emp24 emp25 emp27 emp28 emp29 emp210 man2 man3 man4 '
       'woman2 woman3 woman4 emp212 emp213 cop3 cop3 gramps6 gramps7 gramps8 gramps9 emp215').split()
def skin_id(kind):
    s=skins[kind]
    for prefix,name in [('con','miner'),('emp2','man')]:
        if s.startswith(prefix):return (people+props+extra).index(name)
    return (people+props+extra).index(s.rstrip('0123456789'))

def simplify(mesh,xyz):
    # Keep one-byte indices even on the two 268-point workman models.
    # Weld the shortest connected edges in the rest pose.
    mesh=mesh.copy()
    while np.unique(mesh).size>255:
        edges=np.stack((mesh,np.roll(mesh,1,1)),axis=-1).reshape(-1,2)
        edges=edges[edges[:,0]!=edges[:,1]]
        pairs=xyz[edges]
        a,b=edges[np.argmin(((pairs[:,0]-pairs[:,1])**2).sum(1))]
        mesh[mesh==a]=b
    order,remap=np.unique(mesh.ravel(),return_inverse=True)
    return order,remap.reshape(-1,3)

def mesh_bank():
    """Legacy ACTORS.BIN for first-generation firmware only; current builds use director.cast."""
    data=bytearray()
    pal=Sak('hoods/homer.sak').image('hoods/homer/homer.bmp').getpalette()
    # Lighting ramps shared by all levels in the PC palette.
    rgb=np.array(pal).reshape(-1,3).astype(float)
    for i in range(6):
        shades=rgb.copy()
        for k in range(106,202):shades[k]=rgb[min(k+5,k+(7-(k-106)%8),k+i)]
        data+=rgb565(Image.fromarray(shades.astype('u1')[None]))
    blocks=[];count=0
    for idx,base in enumerate(people+props+extra):
        actions=[('',1)]
        if idx==0:actions=[('idle',4),('runshoot',10),('shoot',4),('die',8),('duck',4),('grenade',7)]
        elif idx<10 or idx>=26:
            armed=idx<=6 or idx==26
            actions=[('stand',1),('run',6),('shoot' if armed else 'stand',3 if armed else 1),('die',5)]
        frames=[];lengths=[]
        for action,take in actions:
            name=base+'_'+action if action else base
            coords=channel(name,'sop')
            mesh=channel(name,'mesh')
            if not frames:
                triangles=mesh
                colors=channel('main_color0' if idx==0 else name,'tex')
                assert len(mesh)==len(colors) and mesh.max()<len(coords[0])
                order,reduced=simplify(mesh,coords[0])
            assert np.array_equal(mesh,triangles)
            gun=name+'_gun'
            trans=channel(gun,'trans') if ('3d/'+gun+'.trans') in models.table else None
            picks=np.linspace(0,len(coords)-1,min(len(coords),take)).round().astype(int)
            lengths.append(len(picks))
            for f in picks:
                points=np.rint(coords[f,order]*10).clip(-127,127).astype('i1')
                xf=np.eye(4) if trans is None else trans[min(f,len(trans)-1)]
                mount=np.rint(xf[:3]*[60,60,60,10]).clip(-127,127).astype('i1')
                frames.append(mount.tobytes()+points.tobytes())
        block=struct.pack('<HH6B',len(points),len(triangles),*(lengths+[0]*(6-len(lengths))))
        faces=reduced if idx in range(1,10) or idx>=26 else np.column_stack([reduced,colors])
        block+=faces.astype('u1').tobytes()+b''.join(frames)
        blocks.append(block)
        count+=len(frames)
    # Only the cast used in this hood needs to be resident on the S3.
    index=[];peak=0
    with (dest/'ACTORS.BIN').open('wb') as out:
        out.write(bytes(512))
        for level in levels:
            kinds=set()
            for diff in ('Easy','Medium','Hard'):
                b=(game/level['Realm'+diff]).read_bytes()
                kinds.update(b[m.start()-7] for m in re.finditer(rb'res/logics/',b))
            needed={0,*range(10,26),*(skin_id(i) for i in kinds)}
            pack=data+struct.pack('<I',sum(1<<i for i in needed))
            for i in sorted(needed):pack+=blocks[i]
            seen={}
            for kind in sorted(kinds):
                tex=channel(skins[kind],'tex')
                model=skin_id(kind)
                size=struct.unpack_from('<H',blocks[model],2)[0]
                if model==28 and len(tex)==232:tex=np.concatenate([tex,channel('gramps','tex')[232:]])
                assert len(tex)==size
                if skins[kind] in seen:pack+=bytes([kind,128+seen[skins[kind]]])
                else:
                    pack+=bytes([kind,model])+tex.tobytes()
                    seen[skins[kind]]=kind
            index.append((out.tell(),len(pack)))
            peak=max(peak,len(pack))
            out.write(pack);out.write(bytes(-out.tell()%512))
        out.seek(0)
        for entry in index:out.write(struct.pack('<II',*entry))
    print(peak,'bytes peak mesh data,',count,'poses')
    assert peak<=128000

effects=['click','m16 single shot2','shotgun','38 single shot2','greexpl','grenade1','rktfire','rktexpl',
         'flamethrower3','napalm shot1','firebomb2','pickedupweapon','body impact2','bullet ricochet1',
         'barrelcrash','billfreezepolice','billdropweapons','billthisisthepolice','demon/postal 1-head',
         'demon/good 1-head','demon/laugh 1-head','demon/thathurt 1-head','demon/gone 1-head','grenade bounce',
         'ambient/policesiren2','ambient/crow','ambient/dogbark1','ambient/birds2','ambient/ambradio1',
         'ambient/trainbells','ambient/diesel','ambient/cavedrop','ambient/wildlife','ambient/alarm1',
         'ambient/factorybuzzer','ambient/earthquake 2','ambient/ez-mart1','ambient/stream','ambient/harboramb']
def samples():
    tracks=['music/intro&loop.wav']+[l['Music'].lower() for l in levels]+['music/endingaudio.wav']
    sounds=[x+'.wav' for x in effects]+tracks+[s+'.wav' for s in (
        'grunt3','writhing2','writhing3','scream_woman2','scream_woman3','demon/burn 1-head',
        'demon/blowup 1-head','demon/die 1-head','demon/thathurt 2-head','demon/bleed 1-head',
        'billdieyounutcase','kazuki-o1','noboru-o1','kazuki-d2','tomiko-d1','noboru-d2')]
    indices=[];seen={}
    with (dest/'SOUND.PCM').open('wb') as out:
        out.write(bytes(1024))
        for name in sounds:
            if name not in seen:
                with wave.open(io.BytesIO(audio[name])) as f:
                    assert f.getsampwidth()==2
                    a=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,f.getnchannels())
                    src=resample_poly(a.mean(1,dtype='f4'),16000,f.getframerate())
                    pcm=np.clip(np.rint(src*110/max(500,np.max(abs(src)))),-127,127).astype('i1')
                    assert pcm.any(),name
                    if name.startswith('music/'):pcm=np.pad(pcm,(0,-len(pcm)%1024))
                    seen[name]=(out.tell(),len(pcm))
                    out.write(pcm.tobytes());out.write(bytes(-out.tell()%512))
            indices.append(seen[name])
        assert len(indices)==80
        out.seek(0)
        for entry in indices:out.write(struct.pack('<II',*entry))
    print('Sound clips:',len(seen))

def card(im):
    return ImageOps.fit(im.convert('RGB'),(240,135),Image.Resampling.LANCZOS)
def animations():
    # AAN stores pairs of pitch-aligned RImages (colour, opacity).
    rgb=np.asarray(Sak('hoods/homer.sak').image('hoods/homer/homer.bmp').getpalette(),'u1').reshape(256,3)
    with (dest/'FX.BIN').open('wb') as out:
        for name,w,h,n in [('explo',32,36,10),('smallfire',14,24,7),('muzzleflare',10,10,2),('bloodpool',16,8,5)]:
            data=models['2d/side/'+name+'.aan']
            length=struct.unpack_from('<I',data,12)[0]
            starts=[m.start() for m in re.finditer(rb'IM  ',data)]
            assert length*2==len(starts)
            frames=[]
            for idx in np.linspace(0,length-1,n).round().astype(int):
                def plane(p):
                    x,y=struct.unpack_from('<HH',data,p+20)
                    pitch=struct.unpack_from('<I',data,p+32)[0]
                    return np.frombuffer(data,'u1',pitch*y,p+42).reshape(y,pitch)[:,:x]
                color,alpha=[plane(starts[idx*2+i]) for i in range(2)]
                im=Image.fromarray(np.dstack((rgb[color],alpha)))
                if name=='explo':
                    frame=Image.new('RGBA',(112,126))
                    x,y=struct.unpack_from('<hh',data,starts[idx*2]-4)
                    frame.paste(im,(x+56,y+119));im=frame
                frames.append(np.asarray(im.resize((w,h),Image.Resampling.LANCZOS)))
            pixels=np.vstack(frames)
            # Include transparency in the indexed palette to stay below 8 KB.
            im=Image.fromarray(pixels).quantize(16,method=Image.Quantize.FASTOCTREE)
            decoded=np.asarray(im.convert('RGBA')).reshape(-1,4)
            indices=np.asarray(im).ravel()
            pal=np.zeros((16,4),'u1')
            pal[indices]=decoded
            out.write(rgb565(Image.fromarray(pal[None,:,:3])))
            out.write(pal[:,3].tobytes())
            out.write((indices[::2]|(indices[1::2]<<4)).tobytes())
    assert (dest/'FX.BIN').stat().st_size==7548
def screens():
    title=card(shell.image('title/postal.bmp'))
    bg=card(shell.image('menu/menu_lg.bmp'))
    with (dest/'ART.BIN').open('wb') as f:
        def save(im):
            f.write(rgb565(im));f.write(bytes(-f.tell()%512))
        save(title)
        save(bg)
        for level in levels:
            im=card(Image.open(game/level['Bg']))
            im=ImageEnhance.Brightness(im).enhance(.58)
            d=ImageDraw.Draw(im)
            line='';y=43
            font=ImageFont.truetype('courbd.ttf',10)
            for w in level['Text'].split()+[' '*50]:
                if len(line)+len(w)>36:
                    d.text((12,y),line,font=font,fill='#f7ead1',stroke_width=1,stroke_fill='#190d09')
                    y+=11;line=''
                line+=w+' '
            save(im)
        save(card(shell.image('credits/pile640.bmp')))
        save(card(shell.image('title/fdoor.bmp')))
        hood=Sak('hoods/homer.sak')
        bars=Image.new('RGB',(240,60))
        for i,key in enumerate(['emptybar','fullbar','fullbarselected']):
            src=hood.image('hoods/homer/homer.'+key+'.bmp').convert('RGB')
            bars.paste(src.resize((240,16),Image.Resampling.LANCZOS),(0,i*16))
        bars.paste(hood.image('hoods/homer/homer.topbar.bmp').convert('RGB').resize((240,12)),(0,48))
        bars=bars.quantize(256)
        f.write(rgb565(Image.frombytes('RGB',(256,1),bytes(bars.getpalette()))))
        f.write(bars.tobytes())
        f.write(bytes(-f.tell()%512))
        for key in ['corridor','jacketbg','torture2']:
            save(card(shell.image('title/'+key+'.bmp')))
    titles=[l['Title'].upper() for l in levels]
    (root/'levels.h').write_text('constexpr const char* names[]={\n'+',\n'.join('"'+x+'"' for x in titles)+'};\n')
if __name__=='__main__':
    from director import cast,script
    cast(channel,people,props,extra,skins,skin_id)
    script()
    samples()
    screens()
    animations()
