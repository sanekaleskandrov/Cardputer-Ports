"""Extract vehicle data for the supplied Android 1.69/94 build only.

The APK hash pins the locations of the lists in Car.Init and the per-model
cases in Car.FixedUpdate's lift and drive helpers. Read constants only.
"""
import hashlib,json,re,struct,sys,zipfile
from unity import apk,sha,base,root,work
from scene import Scene,objects,np
sys.path.insert(0,str(base/'wc-arm-reader'))
import capstone

def drive_tables():
    if hashlib.sha256(apk.read_bytes()).hexdigest()!=sha:
        raise ValueError('Expected Wheelie Challenge 1.69 build 94')
    with zipfile.ZipFile(apk) as z:
        data=z.read('lib/arm64-v8a/libil2cpp.so')
        metadata=z.read('assets/bin/Data/Managed/Metadata/global-metadata.dat')
    arm=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_ARM)
    def block(start,end):
        return {p:(op,args) for p,_,op,args in arm.disasm_lite(data[start:end],start)}
    def scalar(pos):
        return round(struct.unpack_from('<f',data,pos)[0],6)
    def literal(op,args,g,f):
        if op=='adrp':
            reg,value=args.split(', #')
            g[reg]=int(value,0)
        if op=='ldr' and (m:=re.fullmatch(r's(\d+), \[(x\d+), #(0x[0-9a-f]+)\]',args)):
            if m[2] in g:f[int(m[1])]=scalar(g[m[2]]+int(m[3],0))
        if op=='fmov' and (m:=re.fullmatch(r's(\d+), (?:#(.+)|wzr)',args)):
            f[int(m[1])]=float(m[2] or 0)
        if op=='mov' and (m:=re.fullmatch(r'v(\d+).16b, v(\d+).16b',args)):
            f[int(m[1])]=f[int(m[2])]
    def floats(start,end):
        g={};f={};values=[]
        for op,args in block(start,end).values():
            literal(op,args,g,f)
            if op=='bl' and args=='#0x7b05a4':values.append(f.pop(0))
        assert len(values)==82,len(values)
        return values
    rpm=floats(0xf96f60,0xf9752c)
    limit=floats(0xf975d0,0xf97b54)
    centers=floats(0xf941b4,0xf9471c)
    # CarTail.Awake's first RuntimeHelpers.InitializeArray: hasTail, including
    # models with an unused collider left in the prefab.
    tails=struct.unpack_from('<82i',metadata,0x1e172c)
    assert set(tails)=={0,1} and sum(tails)==49
    # Car.NOKDAMEPBHJ: switch for an intact rear tyre after 0.45 s on the
    # brake and 0.5 s with the front grounded. Each path calls AddTorque
    # with ForceMode2D.Impulse and a factor based on the local quaternion z.
    brake={0xf93754:-125,0xf934a4:-125*4,0xf937ac:-125*3,
           0xf93814:-125*-2,0xf933dc:-125*5,0xf938cc:-125*-3,
           0xf93874:-125*2,0xf9392c:125,0xf939d8:-125*6,0xf93984:-125*5}
    brakeCases=[0x10d5ff0+x for x in struct.unpack_from('<81i',data,0x10d5ff0)]+[0xf93984]
    assert set(brakeCases)==brake.keys()
    boosts=[scalar(0x10d6530+4*i) for i in range(81)]+[2.75]
    limits=[]
    for op,args in block(0xd31864,0xd32d60).values():
        if op=='mov' and args.startswith('w1, '):
            number=int(args[5:],0) if args[4]=='#' else 0
        if op=='bl' and args=='#0x3f8e00':limits.append(number)
    assert len(limits)==328
    cases=block(0xf90194,0xf911b4)
    def lift(i):
        # Track the inputs to Clamp(offset - rotation.z, min, max)
        # and the subsequent addition of the speed-dependent torque.
        pc=0x10d5c58+struct.unpack_from('<i',data,0x10d5c58+i*4)[0] if i<81 else 0xf90194
        g={};f={};curve=None
        for _ in range(60):
            op,args=cases[pc]
            literal(op,args,g,f)
            if op=='fsub' and args.endswith(', s2'):f[0]=f[int(args.split(', ')[1][1:])]
            if op=='bl' and args=='#0x494d28':
                curve=(f[0],f[1],f[2])
            if op=='ldr' and curve and args.startswith(('s2, [x8','s3, [x8')):
                gain=f[int(args[1])]
                if gain>=20000:return (*curve,gain)
            pc=int(args[1:],0) if op=='b' else pc+4
        raise ValueError(i)
    spec=[]
    for i in range(82):
        bias,low,high,gain=lift(i)
        assert low<=high and .5<=bias<=1.2 and 1000<=rpm[i]<=4000 and .009<=limit[i]<.02
        spec.append(dict(motorSpeed=rpm[i],maxVelFactor=limit[i],centerX=centers[i],launch=boosts[i],
                         liftBias=bias,liftMin=low,liftMax=high,liftGain=gain,
                         hasTail=bool(tails[i]),brakeImpulse=brake[brakeCases[i]],suspensionSteps=limits[i::82]))
    return spec

def inertia(poly):
    # Polar moment per unit mass of the chassis polygon about its centroid.
    a=np.asarray(poly);b=np.roll(a,-1,axis=0)
    cross=a[:,0]*b[:,1]-a[:,1]*b[:,0]
    c=((a+b)*cross[:,None]).sum(axis=0)/(3*cross.sum())
    j=np.sum(cross[:,None]*(a*a+a*b+b*b))/(6*cross.sum())
    return round(float(j-c@c),5)

def contacts(n):
    s=Scene(f'sharedassets{n+20}.assets')
    name=f'Car{n}'
    ids={p:j for j,p in s.path.items()}
    inv=np.linalg.inv(s.mat[ids[name]])
    def xy(j,x=0,y=0):
        return [round(float(v),3) for v in (inv@s.mat[j]@[x,y,0,1])[:2]]
    def ref(path):return ids[name+'/'+path]
    rear=ref('CollRear')
    rd=s.part(rear,'CircleCollider2D')
    assert rd['m_Enabled'] and not rd['m_IsTrigger'] and s.db[rear].read_typetree()['m_IsActive']
    result=dict(rear=xy(rear,*rd['m_Offset'].values()),r=round(rd['m_Radius'],3))
    result['forkEnd']=xy(ref('ShockFrontEndPoint'))
    hinges={}
    for o in s.db.values():
        if o.type.name!='HingeJoint2D':continue
        j=struct.unpack_from('<q',o.get_raw_data(),4)[0]
        if s.name[j]!='ShockRear':continue
        joint=o.read_typetree()
        rb=s.db[joint['m_ConnectedRigidBody']['m_PathID']].read_typetree()
        obj=rb['m_GameObject']['m_PathID']
        assert joint['m_Enabled'] and not joint['m_UseLimits']
        hinges[s.name[obj]]=xy(obj,*joint['m_ConnectedAnchor'].values())
    assert set(hinges)=={name,'WheelRear'}
    result['pivot']=hinges[name]
    result['hub']=hinges['WheelRear']
    assert result['hub']==xy(ref('WheelRear'))
    for part in ('Tail','Carrier'):
        result[part+'Spark']=xy(ref(part+'/'+part+'SparkleSpot'))
    for o in s.db.values():
        if o.type.name!='PolygonCollider2D':continue
        raw=o.get_raw_data()
        j=struct.unpack_from('<q',raw,4)[0]
        path=s.path[j][len(name)+1:]
        part=path.split('/')[0]
        if j!=ids[name] and part not in ('Tail','Carrier') and path!='DriverTrick0/Body':continue
        d=o.read_typetree()
        x,y=d['m_Offset'].values()
        pts=[(p['x']+x,p['y']+y) for chain in d['m_Points']['m_Paths'] for p in chain]
        if j==ids[name]:
            path=max(d['m_Points']['m_Paths'],key=len)
            result['inertiaPerKg']=inertia([(p['x'],p['y']) for p in path])
        elif path=='DriverTrick0/Body':
            result['back']=[[round(u,3),round(v,3)] for u,v in pts if u<-.05]
        else:
            result[part+'Active']=bool(d['m_Enabled'] and not d['m_IsTrigger'] and
                s.db[j].read_typetree()['m_IsActive'] and s.db[ref(part)].read_typetree()['m_IsActive'])
            pts=[xy(j,u,v) for u,v in pts]
            # Support vertices on the exposed lower and upper edges of each tip.
            result[part]=[min(pts,key=lambda p:p[0]+slope*p[1]) for slope in (.4,-.48)]
    return result

def suspension(n):
    pedals=n in (29,30,34,46,50,78)
    return dict(baseHz=12 if pedals and n not in (46,50) else 6,
                minHz=5 if n in (25,50) else 3.5,maxHz=9,
                progressive=not pedals or n==46,defaultHeight=-.06,step=.03)

def export():
    tables=drive_tables()
    physics=next(o.read_typetree() for o in objects('globalgamemanagers').objects.values()
                 if o.type.name=='Physics2DSettings')
    materials={m['m_Name']:round(m['friction'],3) for k in (1,7,20)
               for o in objects(f'sharedassets{k}.assets').objects.values() if o.type.name=='PhysicsMaterial2D'
               for m in [o.read_typetree()]}
    print('gravity',physics['m_Gravity'],'speed',min(t['motorSpeed'] for t in tables),max(t['motorSpeed'] for t in tables),flush=True)
    lines=['// Generated from the provided 1.69/94 APK by tools/dynamics.py.',
           'struct Tip {int16_t x,y;};',
           'struct Handling {',
           '    uint16_t speed,ratio,bias; int8_t center; uint8_t launch,low,high,gain;',
           '    int8_t height[4]; Tip rear,tail[2],rack[2],pivot,forkEnd;',
           '    uint16_t inertia; uint8_t hz,minHz2; bool progressive,hasTail; int16_t brakeImpulse;',
           '};','constexpr Handling vehicles[]={']
    def tip(p):return '{%d,%d}'%tuple(round(a*1000) for a in p)
    for i,t in enumerate(tables):
        geo=contacts(i+1)
        t['hasTail'] &= geo['TailActive']
        assert geo['CarrierActive']
        t['geometry']=geo
        spring=t['suspension']=suspension(i+1)
        if not i:first=geo['back']
        assert len(first)==4 and geo['back']==first and geo['r']==.03 and 0<geo['inertiaPerKg']<6
        values=[t['motorSpeed'],1e5*t['maxVelFactor'],1000*t['liftBias'],100*t['centerX'],
                4*t['launch'],100*t['liftMin'],100*t['liftMax'],t['liftGain']/1000]
        text=','.join(str(round(v)) for v in values)+',{'+','.join(map(str,t['suspensionSteps']))+'},'+tip(geo['rear'])
        for key in ('Tail','Carrier'):text+=',{'+','.join(map(tip,geo[key]))+'}'
        text+=','+tip(geo['pivot'])+','+tip(geo['forkEnd'])
        text+=',%d,%d,%d,%d,%d,%d'%(round(10000*geo['inertiaPerKg']),spring['baseHz'],
            2*spring['minHz'],spring['progressive'],t['hasTail'],t['brakeImpulse'])
        lines.append('    {'+text+'},')
        if i%20==0:print(i+1,text,flush=True)
    lines+=['};','constexpr Tip torsoBack[]={'+','.join(map(tip,first))+'};']
    (root/'main/drivetrain.h').write_text('\n'.join(lines)+'\n','ascii')
    (root/'dynamics.json').write_text(json.dumps(dict(apk=sha,gravity=physics['m_Gravity'],friction=materials,
          runtime=dict(chassisMass=750,wheelMass=100,angularDrag=45,linearDrag=.2,motorTorque=5000,
                       liftBase=72500,liftCutoff=75,timeScale=1.05,airRotation=125,brakeFactor=1.75,
                       tyreScaleStep=.012,tyreSteps=[-6,6],throttleLiftClearance=.25,
                       braking=dict(delay=.45,frontContact=.5,minSpeedFraction=.25,impulseInterval=.02,
                                    centerXScale=5,centerYShift=-1,rotationFactor=.65),
                       launchForce=dict(lift=22500,throttle=11500,raised=22500,pedals=7500,
                                        cutoff=.65,height=1.5,rearDown=55000,centerUp=40000)),
          bikes=tables),indent=1))
    print('wrote',len(tables),'records, back contours',len(set(str(t['geometry']['back']) for t in tables)))

if __name__=='__main__':export()
