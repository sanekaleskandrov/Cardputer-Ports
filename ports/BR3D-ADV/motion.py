"""Sample the local PackedScene's transform curves, one SD sector per pose.
No scene scripts or game executables are run during conversion.
"""
import struct
import gzip,json
import numpy as np
from scipy.spatial.transform import Rotation
from assets import dest,pack,root,work
from scene import Scene

s=Scene(pack)
nodes=s.nodes
children={(p,n[0]):i for i,(p,n) in enumerate(zip(s.parents,nodes))}
libraries={v:(s.parents[i],k) for i,_,lib in s.animations() for k,v in lib.items()}
def pivot(obj,k):
    a=np.fromfile(work/(obj+'.pivot'),'<f4').reshape(-1,4,3)[k]
    m=np.eye(4);m[:3,:3]=a[1:].T;m[:3,3]=a[0]
    return np.linalg.inv(m)
fps=30
frames=bytearray(512)
header=['// Generated from main.scn by motion.py', 'namespace motion {',
        'struct Clip {unsigned first, count; float duration;};']
used={130:'revival bind pose',131:'revive player (skeleton)',1245:'smoker bind pose',1246:'idle smoking (skeleton)'}
# Keep even unused PC tracks (including event paths, reset poses and material
# animation) available to the converter without putting them in device RAM.
library={idx:s.resource(idx) for idx in libraries}
with gzip.open(root/'animation-library.json.gz','wt',encoding='utf8') as f:
    json.dump(library,f,default=lambda x:x.tolist(),ensure_ascii=False)

def track(a,prefix,t):
    keys=a[prefix+'keys']
    keys=dict(zip(keys[::2],keys[1::2]))
    x=np.array(keys['times'])
    if not len(x):return None
    y=np.array(keys['values'])
    if len(x)==1:return np.tile(y[0],(len(t),1))
    i=np.clip(np.searchsorted(x,t,side='right')-1,0,len(x)-2)
    u=np.clip((t-x[i])/np.maximum(x[i+1]-x[i],1e-8),0,1)[:,None]
    b,c=y[i],y[i+1]
    kind=a[prefix+'interp']
    if kind==0:return y[np.minimum(i+(u[:,0]>=1),len(x)-1)]
    if kind!=2:return b+u*(c-b)
    # Godot Variant::cubic_interpolate, clamped ends for non-looping tracks.
    prev,nxt=y[np.maximum(i-1,0)],y[np.minimum(i+2,len(x)-1)]
    return b+.5*u*((c-prev)+u*((2*prev-5*b+4*c-nxt)+u*(3*(b-c)+nxt-prev)))

def bake(name,duration,clips,bindings):
    count=int(np.ceil(duration*fps))+1
    t=np.linspace(0,duration,count)
    channels={}
    for spec in clips:
        idx,offset=spec if isinstance(spec,tuple) else (spec,0)
        parent,title=libraries[idx]
        if idx in (1185,1186):parent=s.parents[parent]
        a=s.resource(idx)
        used[idx]=title
        for key,path in a.items():
            if not key.endswith('/path') or ':' not in path:continue
            prefix=key[:-4]
            where,prop=path.rsplit(':',1)
            if prop not in ('position','rotation','scale') or not a[prefix+'enabled']:continue
            obj=parent
            for part in where.split('/'):
                if part=='..':obj=s.parents[obj]
                elif part!='.':obj=children.get((obj,part),-1)
                if obj<0:break
            if obj<0:continue
            values=track(a,prefix,t-offset)
            if values is None:continue
            if (obj,prop) in channels and offset:
                values[t<offset]=channels[obj,prop][t<offset]
            channels[obj,prop]=values
    cache={}
    def world(i):
        if i not in cache:
            local=nodes[i][2].get('transform',np.eye(4))
            m=np.tile(local,(count,1,1))
            if (i,'position') in channels:m[:,:3,3]=channels[i,'position']
            if (i,'rotation') in channels:
                scale=np.linalg.norm(local[:3,:3],axis=0)
                angles=channels[i,'rotation'][:,[1,0,2]]
                m[:,:3,:3]=Rotation.from_euler('YXZ',angles).as_matrix()*scale
            if (i,'scale') in channels:
                m[:,:3,:3]*=channels[i,'scale'][:,None,:]/np.maximum(1e-6,np.linalg.norm(m[:,:3,:3],axis=1))[:,None,:]
            cache[i]=world(s.parents[i])@m if s.parents[i]>=0 else m
        return cache[i]
    buf=np.zeros((count,128),'<f4')
    if name=='pan':
        buf[:,120]=track(s.resource(77),'tracks/2/',t)[:,0]
    for slot,binding in bindings.items():
        i,mode=binding if isinstance(binding,tuple) else (binding,'abs')
        m=world(i).copy()
        if isinstance(mode,tuple):m=m@pivot(*mode)
        elif mode=='delta':m=m@np.linalg.inv(nodes[i][1])
        elif mode=='gun':m=m@np.linalg.inv(nodes[i][1])@translation(*nodes[695][1][:3,3])
        elif mode=='camera' and (60,'position') not in channels:m[:,:3,3]=s.cameras()['home'][:3]
        elif mode=='case':m=m@np.linalg.inv(nodes[i][1])@translation(*nodes[1486][1][:3,3])
        elif mode=='paper':m=m@pivot('paper',0)
        elif mode=='head':
            m=m@np.linalg.inv(nodes[766][1])@nodes[763][1]
        elif mode=='tray':
            open_pose=nodes[528][1]@translation(*nodes[575][2]['transform'][:3,3])
            m=m@np.linalg.inv(open_pose)
        if name in ('waiver','putAway') and slot>=6:
            # Bring the machine close enough to read its four columns on the
            # ADV. Move the lid and the print head with the same baseplate.
            base=world(1544)@pivot('sign',28)
            pickup=name=='waiver'
            blend=np.clip((t-1.10)/1.28 if pickup else 1-t/.7,0,1)
            blend=(blend**2*(3-2*blend))[:,None,None]
            close=world(60)@np.array([[.002,0,-.253,-.98],[-.194,.01,-.001,-.105],
                                      [.01,.20,0,-3.56],[0,0,0,1]])
            plate=base+(close-base)*blend
            if slot==6:
                # The loose page switches to the page held by the clamps.
                joined=plate@np.diag([.795,1,.97,1])
                joined[:,:3,3]+=plate[:,:3,0]*(-1.24)-plate[:,:3,1]*.45
                held=t>=1.1 if pickup else t<.7
                m[held]=joined[held]
            else:m=plate@np.linalg.inv(base)@m
        buf[:,slot*12:slot*12+12]=m[:,:3,[3,0,1,2]].transpose(0,2,1).reshape(count,12)
    assert np.isfinite(buf).all()
    header.append(f'constexpr Clip {name}={{{len(frames)//512},{count},{float(duration)}f}};')
    frames.extend(buf.tobytes())

def translation(x,y,z):
    a=np.eye(4);a[:3,3]=[x,y,z];return a

cam={0:(60,'camera')}
head={1:(766,'head')}
hands={**head,2:(801,'delta'),3:(854,'delta')}
gun={4:(695,'gun'),5:(706,'gun')}
walk={**cam,1:(368,'delta'),2:(362,'delta'),3:373,4:1437}
bake('bath',10,[156],walk)
bake('exitBath',4.32,[155],walk)
bake('enterClub',5.5,[154],walk)
bake('pills',2.1,[153],walk)
bake('crt',3.14,[152],walk)
bake('revive',3.47,[157],walk)
bake('car',5,[1469,1466],{**cam,1:1478})
bake('pan',10.7,[77],cam)
bake('spin',3,[417],gun)
bake('spinOther',3,[418],gun)
bake('bloodForm',1.65,[1756,(1757,1.05)],{6:(1749,'paper')})
machineParts={**cam,7:(1544,('sign',28)),8:(1732,('lid',0)),9:(1724,('writer',1))}
bake('waiver',2.77,[80],{**machineParts,6:(1539,'paper')})
bake('seat',1,[115],cam)
bake('orange',1,[497],{**hands,6:809})
bake('resetPack',.01,[705],{6:903})
# The closing clip inherits the camera and open hinges from the pickup.
bake('putAway',1.55,[(80,-2.77),81],{**machineParts,6:(1532,'paper')})
bake('removePads',.8,[487],{0:(772,('paddles',0)),1:(773,('paddles',2))})
bake('selfDrop',.15,[405],gun)
bake('hideDealer',1,[469],head)
bake('idle',2,[472],hands)
bake('lookLeft',.8,[477,(475,.4)],hands)
bake('lookRight',.8,[478,(476,.4)],hands)
bake('hit',2.3,[467,(468,.3)],head)
bake('trayShow',.3,[257],{7:(575,'tray')})
bake('trayHide',.4,[256],{7:(575,'tray')})
for ammo in range(1,9):
    delay=.45+.21*ammo
    seq=[408]+[(368,.45+.21*j) for j in range(ammo)]+[(404,delay),(403,delay+.9)]
    bake('load'+str(ammo),round(delay+1.4,2),seq,{**gun,6:701,8:(700,'gun')})
header.append('constexpr Clip loads[]={'+','.join('load'+str(i) for i in range(1,9))+'};')
boxes={0:648,1:(650,('case',5)),2:643,3:(645,('case',5))}
bake('supply',2,[282],boxes)
bake('closeBoxes',1.7,[281],boxes)
bake('greeting',2.7,[495],hands)
bake('cuffed',2.7,[496],{**hands,6:805})
bake('medicineDeath',.6,[492],hands)
bake('breakAI',1.1,[491,(490,.45)],{**hands,6:805})
bake('breakHuman',1.5,[693,(694,.66)],{6:882})
blades={0:(1230,'delta'),1:(1236,'delta'),2:(1233,'delta'),3:(1239,'delta')}
bake('defib',5.3,[1185,(1186,3),(1208,4.7),(1220,4.7),(1207,5),(1219,5)],blades)
machine={0:1752,1:(1753,('double',1)),2:(1755,('double',3)),3:(1760,('double',4))}
bake('offer',1.15,[1781],machine)
bake('accept',1.35,[1770,(1780,.2)],machine)
bake('decline',1.35,[1776,(1780,.2)],machine)
for who,grab,aim1,aim2,eject1,eject2,down in [
    ('player',413,415,416,412,411,414),('dealer',409,406,407,401,402,403)]:
    dealer=who=='dealer'
    for side,aim,eject in [('Other',aim1,eject1),('Self',aim2,eject2)]:
        start=.45 if dealer else .6
        length=start+((.8 if dealer else 1.7) if side=='Self' else (.6 if dealer else 1.5))
        bake(who+side,length,([494] if dealer else [])+[grab,(aim,start)],{**hands,**gun})
        rack=2 if eject==411 else 1.6
        shell=1.6 if eject==411 else 1.06
        bake(who+side+'Return',rack+.62,[eject,(down,rack),(450 if dealer else 441,shell)],
             {**gun,7:758 if dealer else 754})

for who,ids,objects in [
    ('use',[711,713,707,709,493,710,708,706,712],[890,892,907,903,796,912,943,951,921]),
    ('ai',[504,506,499,501,503,502,500,498,505],[866,869,812,820,862,824,877,852,831])]:
    for item,(idx,obj) in enumerate(zip(ids,objects),1):
        a=s.resource(idx)
        duration=max(a.get('length',(1,))[0],3.05 if idx==493 else 0)
        actors=hands if who=='ai' or item==5 else (cam if item!=4 else {})
        extra={7:754 if who=='use' else 758} if item==3 else {}
        clips=[idx]+([(441,4.2) if who=='use' else (451,1.45)] if item==3 else [])
        if item==1:extra[8]=(891 if who=='use' else 867,('saw',3))
        if item==4 and who=='use':extra[8]=895
        if item==5 and who=='use':extra[8]=805
        bake(who+str(item),round(duration,3),clips,{**actors,**gun,6:obj,**extra})
    header.append('constexpr Clip '+who+'Items[]={'+','.join(who+str(i) for i in range(1,10))+'};')

case={slot:(node,'case') for slot,node in enumerate([1488,1489,1490,1492])}
bake('arrive',4.5,[1535],case)
bake('openCase',5.9,[1535,(1488,4.5),(1493,4.5),(1496,5.5)],case)
def curve(name,idx,channel=-1,number=0):
    a=library[idx]
    key='tracks/%d/'%number
    data=a[key+'keys']
    if a[key+'type']=='position_3d':
        points=np.array(data).reshape(-1,5)
        length=points[-1,0]
        sampled=np.interp(np.linspace(0,length,17),points[:,0],points[:,2])
    else:
        length=data[1][-1]
        sampled=track(a,key,np.linspace(0,length,17))[:,channel]
    low,high=sampled.min(),sampled.max()
    assert low<high,(idx,low,high)
    encoded=','.join(map(str,np.round(255*(sampled-low)/(high-low)).astype(int)))
    header.append(f'constexpr Curve {name}={{{float(length)}f,{{{encoded}}}}};')
    used[idx]=libraries[idx][1]

header.append('struct Curve {float length; unsigned char sample[17];};')
for name,idx in [('endFade',72),('endLight',73),('boost',85),('startLight',86),('darken',87),
                 ('reviveLight',88),('shakeText',93),('shakeMoney',96),('prompt',99),('interact',102),
                 ('pillText',106),('blood',119),('digitA',239),('digitB',242),('roundBlink',246),
                 ('flash',384),('contrast',421),('cutLight',424),('roomOn',425),('roomOff',426),
                 ('targetOut',429),('targetIn',430),('fadePlayer',444),('fadeEnemy',454),
                 ('impact',873),('grid',1235),('terminal',1307),('bottle',1381),('street',1397)]:
    curve(name,idx)
for name,idx in [('clearItems',276),('lower',277),('lift',278)]:curve(name,idx,1,4)
for name,idx in [('pillOut',105),('exitFade',109),('unlocked',112),('revert',160),('crtOut',1308)]:curve(name,idx)
curve('flesh',1294,1)
for name,idx,value in [('snap',74,library[74]['tracks/0/keys'][5][0][3]),
                       ('handsHidden',507,1-library[507]['tracks/0/keys'][5][0]),
                       ('streetStart',1396,library[1396]['tracks/0/keys'][2])]:
    used[idx]=libraries[idx][1]
    header.append(f'constexpr float {name}={float(value)}f;')
(root/'clips.txt').write_text('\n'.join(f'{k} {v}' for k,v in sorted(used.items())),'utf8')
(root/'unmapped.txt').write_text('\n'.join(f'{k} {v}' for k,(_,v) in sorted(libraries.items()) if k not in used and v!='RESET'),'utf8')
menu=Scene(pack,'menu')
fall=menu.resource(35)['tracks/0/keys']
header.append(f'constexpr float fallPeriod={fall[5]}f,fallDistance={fall[8]}f,recordPeriod={menu.resource(10)["length"][0]}f;')
for slot,i in enumerate((19,281,288)):
    mat=menu.nodes[i][1]
    header.append('constexpr float menuMatrix%d[12]={'%slot+','.join(f'{float(v)}f' for v in mat[:3,[3,0,1,2]].T.flatten())+'};')
header.append(f'constexpr float menuFocal={67.5/np.tan(np.deg2rad(menu.nodes[19][2]["fov"][0]/2))}f;')
del menu
s=Scene(pack,'heaven')
nodes=s.nodes
children={(p,n[0]):i for i,(p,n) in enumerate(zip(s.parents,nodes))}
libraries={v:(s.parents[i],k) for i,_,lib in s.animations() for k,v in lib.items()}
used={}
bindings={0:19,1:(74,('gates',0)),2:(75,('gates',1)),3:90,4:91,5:99}
header.append('constexpr float birds[9][12]={')
for i in range(9):
    xf=np.linalg.inv(nodes[99][1])@nodes[101+i*9][1]
    header.append('{'+','.join(f'{float(v)}f' for v in xf[:3,[3,0,1,2]].T.flatten())+'},')
header.append('};')
bake('skyPan',10.8,[10,15],bindings)
bake('skyIdle',28.6,[9],bindings)
bake('skyFly',18.7,[12],bindings)
header+=['}', '']
frames[:4]=b'BRC1'
frames[4:8]=struct.pack('<I',len(frames))
(dest/'MOTION.BIN').write_bytes(frames)
(root/'clips.h').write_text('\n'.join(header),'utf8')
print(len(frames)//512-1,'transform frames')
