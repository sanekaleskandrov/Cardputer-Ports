"""Compile all of the supplied 32-bit REANIM timelines to SD-resident film strips.
No temporal subsampling. A directory sector per actor holds independent actions.
"""
from anim import *
import cv2,math,json
cv2.setNumThreads(1)
from convert import rgb565
sourceNames=sorted(n[18:-16] for n in obb.namelist() if n.startswith('compiled32/reanim/') and n.endswith('.compiled'))
actors=names+[n for n in sourceNames if n not in names]
assert set(actors)==set(sourceNames)
def resource(index):
    # Resource numbers count the *logical* groups in the Android executable;
    # each physical atlas inserted into RSB changes the following displacement.
    for low,delta in [(2446,-65),(2438,-49),(2400,-57),(2354,-2324),(2332,-1900),(2173,-13),(2112,-1730),
                      (2100,-1734),(2059,-1796),(2004,-1797),(1949,-1674),
                      (1541,201),(200,200),(190,-72)]:
        if index>=low:return resources[index+delta][6:]
    raise KeyError(index)

@lru_cache(None)
def bitmap(num):
    key=num if isinstance(num,str) else resource(int(num))
    pic=image(key)
    if key.startswith('REANIM_WOODSIGN') and pic.width==2:
        # 3190 includes only 2x2 placeholders for this retired menu.
        pic=image('LEADERBOARD_LEADERBOARD_SIGN').crop((0,0,152,60)).resize((191,38))
    src=np.array(pic,dtype=np.uint16)
    src[:,:,:3]=(src[:,:,:3]*src[:,:,3:]+127)//255
    return src.astype('u1')

@lru_cache(None)
def groups(name):
    return {k[5:]:np.where(a[:,6]>=0)[0] for k,a,ids in decode(name) if k.startswith('anim_') and np.any(a[:,6]>=0)}

def clips(i,name):
    g=groups(name)
    base={4:'armed',52:'run',59:'swim',60:'swim',61:'drive',63:'ride',65:'idle',66:'dig',67:'pogo',69:'drop',70:'ladderwalk',74:'head_idle'}.get(i,'walk' if 49<=i<75 else 'idle')
    if name=='lawnmower':base='normal'
    if name=='poolcleaner':base='water'
    if name=='zombie_boss_driver':base='drive'
    if name in ('portal_circle','portal_square'):base='pulse'
    if name=='stinky':base='crawl'
    if name in ('zombie_boss_fireball','zombie_boss_iceball'):base='role'
    if name=='hammer':base='whack_zombie'
    if name=='zombie_charred':base='crumble'
    if base not in g:base='idle' if 'idle' in g else 'all'
    attack=next((k for k in ('shooting','shoot','eat','explode','attack','grab','bite','blow','attract','block','smash','shooting1','smalltalk','open_pot','head_attack_3') if k in g),base)
    second=next((k for k in ('death','sleep','chew','bigidle','rise','blink_twice','blink','mediumtalk') if k in g),base)
    extra={4:['rise','idle'],9:['bigidle','grow','bigsleep'],13:['scaredidle','scared','grow'],17:['jumpup','jumpdown'],26:['idlehigh','shootinghigh','rise','lower'],
           28:['splitpea_shooting'],31:['nonactive_idle'],47:['unarmed_idle','charge'],
           49:['waterdeath','walk2','death2','swim','dance','superlongdeath'],52:['jump','walk'],54:['walk_nopaper','eat_nopaper','gasp'],
           57:['moonwalk','point','armraise'],59:['waterdeath'],60:['uptoeat','aquarium_swim','aquarium_bite','jumpinpool'],
           63:['dolphinjump','swim','walkdolphin','jumpinpool'],64:['pop'],65:['pop','walk','swing'],66:['walk','landing','drill','dizzy'],
           67:['walk'],69:['raise','hold'],70:['walk','laddereat','placeladder'],72:['throw'],73:['thrown','land'],
           74:['head_enter','head_leave','head_attack_1','head_attack_2','head_attack_3','head_attack_4','head_attack_5','enter','idle','stomp_1','stomp_2','stomp_3','stomp_4','rv_1']}.get(i,[])
    if name=='crazydave':
        attack='smalltalk'
        extra=['enter','leave','crazy','blahblah','grab','idle_handing','talk_handing','mediumtalk']
    if name=='zombie_boss_driver':extra=['laugh','damage','flag_loop']
    if name=='zengarden_wateringcan':base='water'
    if name=='zengarden_sprout':base='sprout'
    items=[base,attack,second]+[k if k in g else base for k in extra]
    for k,a,ids in decode(name):
        if k.startswith('anim_') and k[5:] in g and k[5:] not in items and ids.max()<0:items.append(k[5:])
    assert len(items)<=31,(name,items)
    return items

def layers(i,name,j,action,idx,damage=0):
    g=groups(name)
    for k,a,ids in decode(name):
        q=j
        if name in ('lawnmoweredzombie','textfadeon') and k.startswith('locator'):
            # External images are attached to these transform-only tracks.
            pic=image('CACHED_ZOMBIE_00' if name=='lawnmoweredzombie' else 'PVZ_LOGO')
            src=np.asarray(pic).copy()
            src[:,:,:3]=(src[:,:,:3].astype('u2')*src[:,:,3:]//255).astype('u1')
            x,y,r,_,sx,sy,_,alpha=a[j]
            mat=cv2.getRotationMatrix2D((0,0),-float(r),float(sx)).astype('f')
            mat[:,2]=(x,y)-mat[:,:2]@np.array(pic.size)/2
            yield src,mat,alpha
            continue
        # Stems and heads have independent playback ranges.
        if i in (0,5,7,18,28,40) and action!='all':
            for sub in ('idle','head_idle','splitpea_idle','head_idle1','head_idle2','head_idle3'):
                if ids[q]>=0 and a[q,6]>=0:break
                if sub not in g:continue
                t=g[sub][idx%len(g[sub])]
                if ids[t]>=0 and a[t,6]>=0:q=t
        if ids[q]<0 or a[q,6]<0 or a[q,7]<.01:continue
        if name=='zombie':
            if k in ('zombie_mustache','zombie_santahat','anim_tongue'):continue
            if k=='zombie_flaghand' and i!=50:continue
            if 'screendoor' in k and i!=55:continue
            if k=='anim_cone' and i!=51 or k=='anim_bucket' and i!=53 or k=='zombie_duckytube' and i!=59:continue
        if i==0 and k=='anim_sprout':continue
        if name=='zombie_boss' and k in ('boss_eyeglow_black','boss_eyeglow_red','boss_mouthglow_red','boss_antenna2'):continue
        key=resource(int(ids[q]))
        if damage:
            if key in ('REANIM_WALLNUT_BODY','REANIM_TALLNUT_BODY'):key=key[:-4]+'CRACKED'+str(damage)
            elif key=='REANIM_PUMPKIN_FRONT':key='REANIM_PUMPKIN_DAMAGE'+str(2*damage-1)
            elif key in ('REANIM_GARLIC_BODY1','REANIM_ZOMBIE_CONE1','REANIM_ZOMBIE_BUCKET1','REANIM_ZOMBIE_SCREENDOOR1'):key=key[:-1]+str(damage+1)
            elif key in ('REANIM_ZOMBIE_BOSS_HEAD','REANIM_ZOMBIE_BOSS_JAW','REANIM_ZOMBIE_BOSS_FOOT'):key+='_DAMAGE'+str(damage)
        src=bitmap(key)
        x,y,rx,ry,sx,sy,_,alpha=a[q]
        rx,ry=math.radians(rx),math.radians(ry)
        mat=np.array([[sx*math.cos(rx),-sy*math.sin(ry),x],[sx*math.sin(rx),sy*math.cos(ry),y]],dtype=np.float32)
        yield src,mat,alpha

def bounds(layers):
    pts=[]
    for pic,mat,_ in layers:
        h,w=pic.shape[:2]
        pts.extend(np.array([(0,0,1),(w,0,1),(0,h,1),(w,h,1)])@mat.T)
    if not pts:return None
    return np.array([np.min(pts,0),np.max(pts,0)])

def compose(layers,rect,w,h,particle=False):
    # Supersample premultiplied layers, then shrink to 240x135 pixel density.
    factor=2 if w*h>1500 else 3
    shape=(w*factor,h*factor)
    canvas=np.zeros((shape[1],shape[0],4),'u1')
    ratio=shape/np.maximum(rect[1]-rect[0],1)
    for pic,m,alpha in layers:
        mat=m.copy();mat[:,2]-=rect[0];mat*=ratio[:,None]
        rgba=cv2.warpAffine(pic,mat,shape,flags=cv2.INTER_LINEAR)
        if alpha<1:rgba=cv2.convertScaleAbs(rgba,alpha=float(alpha))
        canvas=(rgba.astype('u2')+(canvas.astype('u2')*(255-rgba[:,:,3:])+127)//255).clip(0,255).astype('u1')
    small=cv2.resize(canvas,(w,h),interpolation=cv2.INTER_AREA).astype('u2')
    color=(small[:,:,:3]*255//np.maximum(small[:,:,3:],1)).clip(0,255).astype('u1')
    rgb=cv2.addWeighted(color,1.35,cv2.GaussianBlur(color,(3,3),.65),-.35,0)
    r,g,b=rgb.astype('u2').transpose(2,0,1)
    threshold=93
    if particle:
        yy,xx=np.indices((h,w))
        threshold=np.array([[7,83],[123,39]])[yy%2,xx%2]
    return np.where(small[:,:,3]<threshold,0,np.maximum(1,((r>>3)<<11)|((g>>2)<<5)|(b>>3))).astype('<u2')

def dimensions(i,name,action,rect,coords):
    if i<74:
        _,w,h=coords[i]
        if action in ('death','death2','waterdeath','superlongdeath','jump','dolphinjump','smash','thrown','throw','land','landing','pop','jumpup','jumpdown'):
            w,h=44,40
        elif action in ('bite','swallow','grab','shooting','shoot','explode','blow','attack'):w,h=max(w,22),max(h,18)
        elif action in ('swim','dig') and i in (60,66):w,h=20,14
        elif i==50:w,h=19,30
        elif i==69:w,h=22,42
        else:return w,h
    else:
        w,h={'crazydave':(91,106),'zombie_boss':(80,96),'zombie_boss_driver':(24,22),'textfadeon':(166,33),'lawnmoweredzombie':(65,40),
            'woodsign':(130,92),'zombieswon':(134,94),'startreadysetplant':(110,46),'finalwave':(180,40),
            'foreground_tombstones':(156,54),'zombie_flagpole':(16,28),'sodroll':(60,40),
            'sun':(19,19),'coin_gold':(13,13),'coin_silver':(13,13),'diamond':(14,14),
            'stinky':(26,22),'zengarden_wateringcan':(32,32),'zengarden_fertilizer':(32,32),
            'zombie_charred_gargantuar':(38,42)}.get(name,(28,30))
    dx,dy=np.maximum(rect[1]-rect[0],1)
    ratio=min(w/dx,h/dy)
    return max(1,round(dx*ratio)),max(1,round(dy*ratio))

def getclip(i,n,action,coords,damage=0):
    g=groups(n)
    indices=range(len(decode(n)[0][1])) if action=='all' else g[action]
    frames=[list(layers(i,n,j,action,k,damage)) for k,j in enumerate(indices)]
    boxes=[bounds(frame) for frame in frames]
    valid=[box for box in boxes if box is not None]
    if not valid:return None
    rect=np.array([np.min(valid,axis=(0,1)),np.max(valid,axis=(0,1))])
    # Keep the feet on the lawn even when the source includes world-space motion.
    if n=='garlic':
        # Rising wisps extend far above the bulb and must not squash its body.
        rect[0,1]=rect[1,1]-43
    elif n=='finalwave':
        rect=np.array([[68.,124.],[348.,196.]])
    elif n in ('zombie_boss','crazydave') or action in ('walk','run','swim','ride','pogo','drop','jump','dig','drive','ladderwalk','walk_nopaper'):
        sizes=np.max([box[1]-box[0] for box in valid],axis=0)
        rect=np.array([np.zeros(2),sizes])
        for box,frame in zip(boxes,frames):
            if box is None:continue
            move=np.array([np.mean(box[:,0])-sizes[0]/2,box[1,1]-sizes[1]])
            for _,m,_ in frame:m[:,2]-=move
    w,h=dimensions(i,n,action,rect,coords)
    return [compose(frame,rect,w,h) for frame in frames]

def writeclip(f,frames,fps):
    h,w=frames[0].shape
    stride=(2*w*h+511)//512
    assert stride<=64 and f.tell()%512==0 and 0<len(frames)<65536
    data=struct.pack('<IHBBBBxx',f.tell()//512,len(frames),w,h,round(fps),stride)
    for frame in frames:
        f.write(frame.tobytes());f.write(bytes(stride*512-frame.nbytes))
    return data

def bake(coords,rgb565):
    stats={}
    sheet=Image.new('RGB',(800,((len(actors)+9)//10)*72),'#6b8f5a')
    with (work/'timeline.tmp').open('wb') as bank:
        fog=image('FOG').crop((0,0,224,101)).resize((96,44),Image.Resampling.LANCZOS)
        bank.write((np.array(fog.getchannel('A'),dtype='uint16')*np.array(fog.convert('L'))//2048).astype('u1').tobytes())
        bank.write(bytes((10+256)*512-bank.tell()))
        for i,n in enumerate(actors):
            tracks=decode(n)
            rate=struct.unpack_from('<f',zlib.decompress(obb.read('compiled32/reanim/'+n+'.reanim.compiled')[8:]),12)[0]
            entries=clips(i,n)
            directory=bytearray(512);cache={}
            directory[384:416]=n.encode().ljust(32,b'\0')
            stats[str(i)]={'file':n,'frames':len(tracks[0][1]),'fps':rate,'actions':{}}
            for slot,action in list(enumerate(entries))+[(31,'all')]:
                if action not in cache:
                    frames=getclip(i,n,action,coords)
                    if not frames:
                        assert slot not in (0,31),(i,n,action)
                        continue
                    cache[action]=writeclip(bank,frames,rate)
                    stats[str(i)]['actions'][action]=len(frames)
                    if not slot:
                        im=frames[len(frames)//2]
                        pic=Image.frombytes('RGB',(im.shape[1],im.shape[0]),im.tobytes(),'raw','BGR;16')
                        pic=pic.resize((pic.width*2,pic.height*2),0);pic.thumbnail((78,55))
                        x=i%10*80;y=i//10*72
                        sheet.paste(pic,(x,y));ImageDraw.Draw(sheet).text((x,y+55),str(i)+' '+n[:8])
                directory[12*slot:12*(slot+1)]=cache[action]
            directory[416]=len(entries)
            if i in (3,23,30,36,51,53,55,74):
                assert len(entries)<=25
                for damage in (1,2):
                    for slot in range(2 if i in (51,53,55) else 1):
                        action=entries[slot]
                        frames=getclip(i,n,action,coords,damage)
                        pos=(25+(damage-1)*2+slot)*12
                        directory[pos:pos+12]=writeclip(bank,frames,rate)
                        stats[str(i)]['actions'][action+'_damage'+str(damage)]=len(frames)
            pos=bank.tell();bank.seek((10+i)*512);bank.write(directory);bank.seek(pos)
            if i%10==0:print(i,n,pos,flush=True)
        print('REANIM:',len(sourceNames),'files',len(actors),'actors',bank.tell(),'bytes')
    sheet.save(work/'fullanim.png')
    (root/'timelines.json').write_text(json.dumps(stats,indent=2))
    with (root/'motion.h').open('w') as f:
        print('enum MotionId {',file=f)
        for n in sourceNames:print('a_'+n+'='+str(actors.index(n))+',',file=f)
        print('motionCount='+str(len(actors))+'};',file=f)
    from particles import append
    with (work/'timeline.tmp').open('r+b') as bank:
        bank.seek(0,2)
        append(bank,root/'motion.h')
        bank.seek(9*512);bank.write(b'PVZTIME2')
    (work/'timeline.tmp').replace(out/'MOTION.BIN')
if __name__=='__main__':
    coords=[tuple(map(int,m)) for m in re.findall(r'^\{(\d+),(\d+),(\d+)\},$',(root/'data.h').read_text(),re.M)]
    assert len(coords)>=151
    bake(coords,rgb565)
