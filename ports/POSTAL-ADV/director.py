"""Convert the supplied CHAN, realm, decision table and demo assets."""
from postal import *
import re, wave, math
from scipy.signal import resample_poly

actions='guard advance engage retreat popout run&shoot help hide march panic walk advance-hold'.split()
fields=('get_action is_triggered target_dist my_health dude_health user1 popout_avail '
        'runshoot_avail safety_avail recently_shot helpcall user_global recently_stuck is_panic').split()
values=dict(get_action=actions,target_dist='veryclose close medium far offscreen'.split(),
            my_health=['low','med','high'],dude_health=['dead','low','med','high'],
            user1=['default','active'],user_global=['normal','attack'])

def logic(names):
    # Ordered first-match tests, with wildcards omitted. The first byte in each
    # rule gives its test count, the second packs the action and user outputs.
    code=bytearray(2*len(names));total=0
    for i,name in enumerate(names):
        struct.pack_into('<H',code,i*2,len(code))
        lines=(res/'logics'/(name+'.lgk')).read_text('latin1').splitlines()
        rows=[s.split('//')[0].lower().split() for s in lines if s.split('//')[0].strip()]
        header=rows[0];split=header.index('->')
        for row in rows[1:]:
            assert len(row)+1==len(header)
            tests=bytearray();result=15
            for col,token in zip(header[:split],row[:split]):
                if token=='*':continue
                op='=!<>'.index(token[0]) if token[0] in '=!<>' else 0
                v=values.get(col,['false','true']).index(token.lstrip('=!<>'))
                tests+=bytes([fields.index(col),op*16+v])
            for col,token in zip(header[split+1:],row[split:]):
                if token=='*':continue
                if col=='set_action':result=(result&240)|actions.index(token)
                else:result|=(1+values[col].index(token))<<(4 if col=='user1' else 6)
            code+=bytes([len(tests)//2,result])+tests;total+=1
        code+=b'\xff'
    assert len(code)<=1536
    print(len(names),'decision tables,',total,'rules,',len(code),'bytes')
    return code.ljust(4096,b'\xff')

def pylons(path,b):
    zones={}
    rgn=path.with_suffix('.rgn').read_bytes()
    for m in re.finditer(rb'IM  ',rgn):
        p=m.start()
        rx,ry,uid=struct.unpack_from('<hhH',rgn,p-6)
        assert rgn[p+42:p+52]==b'__FSPR1__\0' and struct.unpack_from('<HH',rgn,p+20)==(300,300)
        n=struct.unpack_from('<I',rgn,p+58)[0]
        data=rgn[p+86:p+86+n]
        i=y=0
        mask=np.zeros((300,300),'u1')
        while i<len(data)-2:
            if data[i]==255:
                if data[i+1]==255:break
                y+=data[i+1];i+=2;continue
            x=0
            while data[i]!=255:
                x+=data[i];length=data[i+1];i+=2
                mask[y,x:x+length]=1;x+=length
            i+=1;y+=1
        assert data[i:]==b'\xff\xff\0'
        bits=np.packbits(mask.reshape(25,12,25,12).max((1,3)),bitorder='little')
        zones[uid]=(rx//2,ry//2,bits.tobytes())
    sine=math.sin(math.radians(struct.unpack_from('<h',b,37)[0]))
    out=bytearray()
    for m in re.finditer(rb'\x23',b):
        p=m.start()
        if p+40>len(b) or b[p+28] not in (11,12,13):continue
        x,y,z=struct.unpack_from('<ddd',b,p+3)
        if not (1<x<3100 and 1<z<3100 and (y==0 or .01<y<510)):continue
        uid=struct.unpack_from('<H',b,p+1)[0]
        rx,ry,mask=zones.get(uid,(0,0,bytes(79)))
        tx,tz=struct.unpack_from('<hh',b,p+36) if b[p+28]!=13 else (x,z)
        out+=struct.pack('<6hB',round(x/2),round(z*sine/2),round(tx/2),round(tz*sine/2),rx,ry,b[p+28])+mask
    assert len(out)<=25*92
    return out

def sentries(b):
    sine=math.sin(math.radians(struct.unpack_from('<h',b,37)[0]))
    out=bytearray()
    for m in re.finditer(rb'\x2a',b):
        p=m.start()
        if p+101>len(b):continue
        x,y,z=struct.unpack_from('<ddd',b,p+3)
        if not (1<x<3100 and 1<z<3100 and (y==0 or .01<y<510)):continue
        # The first member of each base class may include its tuning block.
        candidates=[]
        for offset in (80,120,128,160,168,208):
            if p+offset+21>len(b):continue
            rounds,_,dist,delay,weapon,rate=struct.unpack_from('<hhIIBd',b,p+offset)
            if 0<dist<1000000 and 0<delay<=20000 and 0<rate<500 and weapon==b[p+75]:
                candidates.append(struct.pack('<6HI',round(x/2),round(z*sine/2),rounds,
                                              delay,weapon,round(rate),dist))
        assert len(candidates)==1
        out+=candidates[0]
    assert len(out)<=12*16
    return out

def script():
    realms=[];names=set()
    for level in levels:
        for diff in ['Easy','Medium','Hard']:
            path=game/level['Realm'+diff]
            b=path.read_bytes()
            actors=[];spawners=[]
            for m in re.finditer(rb'res/logics/(\w+)\.lgk',b,re.I):
                name=m[1].decode().lower();names.add(name)
                p=m.start()-164
                if b[p-40]==25 and b[p-29]==31 and b[p-3]==0:
                    count,x,h,z,kind,mode,lo,hi,period,start=struct.unpack_from('<HhhhBHiiii',b,p-37)
                    assert 0<count<128 and mode in (0,2)
                    spawners.append(struct.pack('<4B4I',len(actors),mode,count,0,lo,hi,period,start))
                actors.append(name)
            assert len(actors)==b.count(b'res/logics/') and len(spawners)<=18
            realms.append((actors,spawners,pylons(path,b),sentries(b)))
    names=sorted(names);assert len(names)==17
    replay=(res/'levels/single/index.rdx').read_bytes()
    p=replay.index(0)+3
    assert struct.unpack_from('<I',replay,p)[0]==481 and len(replay[p+4:])==481*4
    credits=[]
    for line in re.findall('`([^`]*)`',(res/'credits.txt').read_text('latin1')):
        line=line.upper().strip()
        while line:
            end=line.rfind(' ',0,37) if len(line)>36 else len(line)
            if end<=0:end=36
            credits.append(line[:end].encode('ascii','replace').ljust(37,b'\0'))
            line=line[end:].strip()
    assert len(credits)*37<8192
    with (dest/'SCRIPT.BIN').open('wb') as f:
        f.write(struct.pack('<4sH',b'DIR3',len(credits)).ljust(512,b'\0'))
        f.write(logic(names))
        f.write(replay[p+4:].ljust(2048,b'\0'))
        f.write(b''.join(credits).ljust(8192,b'\0'))
        for actors,spawners,zones,towers in realms:
            f.write(bytes([len(actors),len(spawners),len(zones)//92,len(towers)//16,*(names.index(i) for i in actors)]).ljust(128,b'\0'))
            f.write(b''.join(spawners).ljust(384,b'\0'))
            f.write(zones.ljust(2304,b'\0'))
            f.write(towers.ljust(256,b'\0'))
        clips=[]
        sounds=['music/finalscene','music/finalscenecredits','spraycannon','mineset','minebeep',
                'bullet ricochet2','step','deathwadlaunch','deathwadexplode','grenade hit2']
        for name in sounds:
            with wave.open(io.BytesIO(audio[name+'.wav'])) as wav:
                a=np.frombuffer(wav.readframes(wav.getnframes()),'<i2').reshape(-1,wav.getnchannels())
                pcm=resample_poly(a.mean(1,dtype='f4'),16000,wav.getframerate())
                pcm=np.clip(np.rint(pcm*110/max(500,np.max(abs(pcm)))),-127,127).astype('i1')
                clips.append((f.tell(),len(pcm)))
                f.write(pcm);f.write(bytes(-f.tell()%512))
        f.seek(8)
        for clip in clips:f.write(struct.pack('<II',*clip))
    print(sum(len(r[1]) for r in realms),'dispensers,',sum(len(r[2])//92 for r in realms),'pylons,',
          sum(len(r[3])//16 for r in realms),'sentries,',len(credits),'credits,',len(replay[p+4:])//4,'demo ticks')

def cast(channel,people,props,extra,skins,skin_id):
    # One shared full-detail mesh for each model, plus sector-aligned poses.
    ids=people+props+extra+['grenade','missile','cocktail','uzi','autorifle','bigpistol',
                            'dynamite','gmissile','napalmcan','con','emp2','sentry','stand']
    assert len(ids)==42
    geometry=bytearray()
    pal=Sak('hoods/homer.sak').image('hoods/homer/homer.bmp').getpalette()
    rgb=np.array(pal).reshape(-1,3)
    for i in range(6):
        shades=rgb.copy()
        for k in range(106,202):shades[k]=rgb[min(k+7-(k-106)%8,k+i)]
        geometry+=rgb565(Image.fromarray(shades.astype('u1')[None]))
    motion=bytearray();sizes=[];count=0;events=bytearray()
    for idx,base in enumerate(ids):
        if idx==0:
            acts='idle runshoot shoot die duck grenade rise runnogun strafe missile onfire blownup getup pickput bobbing multi'.split()
        elif idx<10 or idx in (26,27,28,38,39):
            acts='stand run shoot die crouch shot walk runshoot runbackwr search onfire writhing march runscared'.split()
            if idx==27:acts[11]='blownup'
        elif idx>=40:acts=['still','', 'shoot' if idx==40 else '', 'damaged']
        else:acts=['']
        name=base+'_'+acts[0] if acts[0] else base
        mesh=channel(name,'mesh')
        colors=channel(name,'tex')
        nv=len(channel(name,'sop')[0]);sizes.append(len(mesh))
        assert mesh.max()<nv<=268 and len(colors)==len(mesh)<=524
        # The extra three index bits on miners/workers occupy the fourth byte.
        if nv>255:
            assert idx in (26,38)
            colors=((mesh>>8)*[1,2,4]).sum(1)
        geometry+=struct.pack('<HH',nv,len(mesh))
        geometry+=np.column_stack([mesh&255,colors]).astype('u1').tobytes()
        refs=bytearray(64)
        for action,suffix in enumerate(acts):
            if not suffix and action:continue
            key=base+'_'+suffix if suffix else base
            if '3d/'+key+'.sop' not in models.table:continue
            xyz=channel(key,'sop')
            assert np.array_equal(mesh,channel(key,'mesh')) and xyz.shape[1]==nv
            dt=struct.unpack_from('<I',models['3d/'+key+'.sop'],18)[0]
            if idx==0 and action in (5,9):
                event=models['3d/'+key+'_mainevent.event']
                length,step,n=struct.unpack_from('<III',event,14)
                assert step==dt and n==len(xyz) and length==dt*n
                codes=event[26:26+n]
                events+=struct.pack('<HH',step*codes.index(1),step*codes.index(2))
            gun=channel(key+'_gun','trans') if '3d/'+key+'_gun.trans' in models.table else None
            tip=channel(key+'_guntip','trans') if '3d/'+key+'_guntip.trans' in models.table else None
            struct.pack_into('<HBB',refs,action*4,len(motion)//512,len(xyz),min(255,max(dt,1)))
            for frame,points in enumerate(xyz):
                xf=np.eye(4) if gun is None else gun[min(frame,len(gun)-1)]
                mount=np.rint(xf[:3]*[60,60,60,10]).clip(-127,127).astype('i1')
                end=xf@np.array([2.5,.4,0,1]) if tip is None else tip[min(frame,len(tip)-1),:,3]
                motion+=mount.tobytes()+np.rint(end[:3]*10).clip(-127,127).astype('i1').tobytes()
                motion+=np.rint(points*10).clip(-127,127).astype('i1').tobytes()
                motion+=bytes(-len(motion)%512);count+=1
        geometry+=refs
    for k,s in enumerate(skins):
        idx=38 if s.startswith('con') else 39 if s.startswith('emp2') else skin_id(k)
        tex=channel(s,'tex')
        if idx==28 and len(tex)==232:tex=np.concatenate([tex,channel('gramps','tex')[232:]])
        assert len(tex)==sizes[idx]
        geometry+=bytes([idx])+tex.tobytes()
    print('geometry:',len(geometry),'poses:',count,'animation bank:',len(motion))
    assert len(geometry)<=63000 and len(events)==8
    with (dest/'CAST.BIN').open('wb') as out:
        out.write((struct.pack('<4sII',b'P1C3',len(geometry),len(motion))+events).ljust(512,b'\0'))
        out.write(geometry);out.write(bytes(-out.tell()%512));out.write(motion)
if __name__=='__main__':
    from art import channel,people,props,extra,skins,skin_id
    cast(channel,people,props,extra,skins,skin_id)
    script()
