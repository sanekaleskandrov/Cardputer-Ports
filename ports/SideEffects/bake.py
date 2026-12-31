"""Convert Unity textures, gameplay tables and sound effects. Geometry: meshes.py."""
import io,struct
import numpy as np
from PIL import Image
from source import assets,dest,data,UnityPy
import fmod_toolkit
import soundfile as sf
from scipy.signal import resample_poly

def encode(im):
    a=np.asarray(im.convert('RGBA'),dtype=np.uint16)
    c=(a[:,:,0]>>3)<<11|(a[:,:,1]>>2)<<5|(a[:,:,2]>>3)
    return np.where(a[:,:,3]<100,0,np.maximum(c,1)).astype('>u2').tobytes()

sounds=['Intro Console Button Hover-01','UI Button Press','Coin Flip A','Item Tray Open','Item grab',
        'pill dispense down','Pickup Pill','Swallow Pill A','Lose Heart PLAYER','Lose Heart ENEMY',
        'Gain Heart PLAYER','Gain Heart ENEMY','Tolerance gain PLAYER','Tolerance lose PLAYER',
        'Death v2','Intro console welcome tone','heartbeat C','pill quest correct pill-05',
        'item centrifuge v2','swap destroy v2-01','item amplifier (R)','item drug test v2',
        'Eye Spider Extract Enemy','item force feed ENEMY','Item Hammer Impact','item health vaccine (R)',
        'Item Labotomy PLAYER','Pliers remove tooth ENEMY','pill drop impact tonal','item shock therapy PLAYER',
        'item skip turn','swap life lost (R)','Item Vaccine','reroll lever DOWN','screen turn on',
        'side effects - title music v3','ambience loop clean (R)','Win screen music','Lose screen music']

def audio():
    out=bytearray(512)
    for i,name in enumerate(sounds):
        clip=bank['AudioClip'][name].read();r=clip.m_Resource
        with open(data/r.m_Source,'rb') as f:
            f.seek(r.m_Offset);raw=f.read(r.m_Size)
        wav=next(iter(fmod_toolkit.raw_to_wav(raw,name,clip.m_Channels,clip.m_Frequency).values()))
        a,hz=sf.read(io.BytesIO(wav),always_2d=True)
        a=resample_poly(a.mean(1),8000,hz)
        peak=max(abs(a));assert peak>.0001
        audible=np.flatnonzero(abs(a)>peak*.014)
        if i<35:a=a[max(0,audible[0]-80):audible[-1]+160][:24000]
        a[-120:]*=np.linspace(1,0,min(len(a),120))
        samples=np.clip(a*115/peak,-127,127).astype(np.int8).tobytes()
        out+=bytes(-len(out)%512)
        struct.pack_into('<II',out,i*8,len(out),len(samples));out+=samples
    (dest/'audio.bin').write_bytes(out)
    print(len(sounds),'clips',len(out))

def rules():
    names=['RedPill','BluePill','GreenPill','RedPillDeadly','BluePill Deadly','GreenPill Deadly']
    pills={};rounds={}
    for ob in bank['Mesh']['Fullbody'].assets_file.environment.objects:
        if ob.type.name!='MonoBehaviour':continue
        b=ob.get_raw_data();s=b[32:32+int.from_bytes(b[28:32],'little')].decode('utf8','ignore')
        if s in names:
            off=92+(len(s)+3)//4*4
            n,bad,good,size=struct.unpack_from('<4i',b,off)
            effect=struct.unpack_from('<i',b,off+16+(size+3)//4*4)[0]
            pills[ob.path_id]=(names.index(s),struct.pack('<BBBb',n,bad,good,effect))
        if s.startswith('PillBucket '):
            arr=iter(struct.unpack_from('<%di'%(len(b)//4-11),b,44))
            rounds[s]=[]
            for i in range(next(arr)):
                ids=[]
                for j in range(next(arr)):
                    file,pid,padding=next(arr),next(arr),next(arr)
                    ids.append(pid)
                rounds[s].append(ids)
    assert len(pills)==6 and len(rounds)==3
    out=b''.join(record for _,record in sorted(pills.values()))
    for name in sorted(rounds):
        for row in rounds[name][:6]:
            out+=bytes(pills[pid][0] for pid in row).ljust(3,b'\xff')
    assert len(out)==78
    (dest/'trial.bin').write_bytes(out)
    save=dest/'state.sav'
    if not save.exists():save.write_bytes(b''.join(bytes(496)+b'GOLD-SFX-SAVE01'+bytes([i]) for i in range(2)))

def ui():
    logo=bank['Texture2D']['SideEffectsLogoSquare'].read().image.convert('RGBA')
    out=encode(logo.crop(logo.getbbox()).resize((92,48),Image.Resampling.LANCZOS))
    atlas=bank['Texture2D']['SideEffectsIconsV2'].read().image.convert('RGBA')
    for x in (128,0):
        im=atlas.crop((x,0,x+128,128))
        out+=encode(im.crop(im.getbbox()).resize((9,9),Image.Resampling.LANCZOS))
    for n in ('RedPillIcon','BluePillIcon','GreenPillIcon','RedPillV2Icon','BluePillV2Icon','GreenPillV2Icon'):
        im=bank['Texture2D'][n].read().image.convert('RGBA')
        out+=encode(im.resize((9,9),Image.Resampling.LANCZOS))
    def relief(name,bounds,size):
        layers=[]
        for suffix in ('AlbedoTransparency','Normal'):
            im=bank['Texture2D'][name+'_'+suffix].read().image
            crop=im.crop(tuple(round(a*b) for a,b in zip(bounds,im.size*2)))
            if suffix=='AlbedoTransparency':crop=crop.convert('L')
            else:crop=crop.getchannel('G')
            layers.append(np.asarray(crop.resize(size,Image.Resampling.LANCZOS),dtype=float))
        gray,normal=layers
        return gray-np.median(gray)+.55*(normal-127)
    tile=relief('Plane_T_Tiles',(.05,.05,.45,.45),(64,64))
    out+=np.clip(176+tile,80,224).astype('u1').tobytes()
    cursor=bank['Texture2D']['Cursor_Point'].read().image.convert('RGBA')
    out+=encode(cursor.crop(cursor.getbbox()).resize((11,14),Image.Resampling.LANCZOS))
    scene=UnityPy.load(str(data/'level1'))
    parents=[o.read().m_Component[0].component.read().m_LocalPosition for o in scene.objects
             if o.type.name=='GameObject' and o.peek_name()=='PillParent']
    assert len(parents)==31
    for p in parents:out+=struct.pack('<hhh',round(100*p.x),round(100*p.y),round(100*p.z))
    # Top surface UV island from the Table mesh in level3.
    gray=relief('Table_T_Table',(.256,.015,.586,.47),(80,64))
    out+=np.clip(8+1.9*gray,0,22).astype('u1').tobytes()
    import meshes
    meshes.bank=bank
    for clip,path,channel,axis in [('Item_Tray_Out',765505265,1,0),('Down',2099944781,1,1),
                                  ('Reroll',2554180623,4,2),('TagMove',1002762595,4,0),
                                  ('Item_Tray_In',765505265,1,0),('Up',2099944781,1,1)]:
        values=meshes.track(clip,17)[path,channel][:,axis]
        assert abs(values[0]-values[-1])>.001 or clip=='TagMove'
        out+=((values-values.min())*1000/np.ptp(values)).round().astype('<i2').tobytes()
    for name in ['red pills','blue pills','green pills','deadly red','deadly blue','deadly green']:
        screen=bank['Texture2D'][name].read().image.convert('RGBA')
        out+=encode(screen.crop(screen.getbbox()).resize((128,68),Image.Resampling.LANCZOS))
    (dest/'clinic.bin').write_bytes(out)
    print('textures',len(out))

if __name__=='__main__':
    bank=assets()
    rules()
    ui()
    audio()
