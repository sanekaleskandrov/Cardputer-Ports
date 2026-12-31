"""Prepare indexes for the PC SCM, car generators and pickups."""
from assets import *
import scm
from collections import Counter

def build():
    stats=Counter()
    table=[]
    for i in range(-1,scm.count):
        codes=Counter(w&32767 for _,w,_,args in scm.listing(i))
        stats.update(codes)
        name=next((args[0] for _,_,n,args in scm.listing(i) if n=='SCRIPT_NAME'),'?')
        table.append(f'{i}\t{name}\t{sum(codes.values())}\t{len(codes)}')
    (root/'scripts.tsv').write_text('index\tname\tinstructions\tdistinct_opcodes\n'+'\n'.join(table),'utf8')
    print(len(stats),'opcodes in',len(table),'blocks (static scan, includes padding)')
    # Keep real PC addresses, including negative (mission-relative) jumps.
    assert scm.count==135 and scm.offsets[2]==274916 and scm.offsets[11]==455277
    for mission,expect in [(2,{6817:0xbe,7105:0xa5,9996:0x4f}),(11,{6240:0xa1,7234:0xfe,11494:0xfe}),
                           (12,{1519:0xa5,1755:0xa1,12516:0x18a})]:
        for pc,op in expect.items():assert scm.decode(scm.offsets[mission]+pc)[1]&32767==op
    (out/'main.scm').write_bytes(scm.data)
    cars=(out/'cars.bin').read_bytes()
    valid=[i for i in range(400,612) if cars[12288*(i-400):12288*(i-400)+2]==struct.pack('<H',i)]
    randomcars=[400,401,404,411,412,421,429,445,466,467,492,522,560,567,600]
    things=[];heavy=[];expanded=[]
    def add(x,y,z,kind,amount):
        if not (-3024<x<3024 and -3024<y<3024 and -70<z<760):return
        if kind==-1:kind=randomcars[len(things)%len(randomcars)]
        if kind>=400 and kind not in valid:return
        # Keep all older pickup/save bit numbers stable. The six generators
        # added with monster trucks are appended after the previous bank.
        new=kind>=400 and (kind in (585,586) or cars[(kind-400)*12288+2]>=3)
        (expanded if new else heavy if kind in (444,556,406,557,573) else things).append((x,y,z,kind,amount))
    for k,b in world.items():
        if not k.endswith('.ipl') or b[:4]!=b'bnry':continue
        q=struct.unpack_from('<18I',b,4)
        for x,y,z,a,kind,*_ in struct.iter_unpack('<4f8i',b[q[14]:q[14]+48*q[4]]):
            if kind==-1 or 400<=kind<=611:add(x,y,z,kind,round(np.degrees(a))%360)
    print(len(things),'IPL vehicles')
    variables={}
    for i in (0,1):
        for pc,w,n,a in scm.listing(i):
            if n in ('SET_VAR_FLOAT','SET_VAR_INT'):variables[a[0]]=a[1]
            a=[variables.get(x,x) for x in a]
            if n.startswith('CREATE_CAR_GENERATOR') and all(isinstance(v,(float,int)) for v in a[:5]):
                add(*a[:3],a[4],round(a[3])%360)
            if n in ('CREATE_PICKUP_WITH_AMMO','CREATE_PICKUP') and 320<=a[0]<=399:
                pos=a[-4:-1]
                if all(isinstance(v,(float,int)) for v in pos):
                    add(*pos,a[0],a[2] if len(a)==7 else 1)
            if n in ('CREATE_HORSESHOE_PICKUP','CREATE_OYSTER_PICKUP','CREATE_SNAPSHOT_PICKUP'):
                add(*a[:3],{'CREATE_HORSESHOE_PICKUP':301,'CREATE_OYSTER_PICKUP':302,'CREATE_SNAPSHOT_PICKUP':303}[n],1)
    assert len(things)==1443 and len(heavy)==6
    things.extend(heavy)
    things.extend(expanded)
    print(Counter('cars' if r[3]>=400 else 'pickups' for r in things))
    assert len(things)<1800
    # Index fixed 192 m regions. Only a 3x3 neighbourhood is ever looked up.
    groups=[[] for i in range(1024)]
    for index,(x,y,z,kind,amount) in enumerate(things):
        groups[int(y+3072)//192*32+int(x+3072)//192].append(
            struct.pack('<hhhHHH',round(x*8),round(y*8),round(z*8),kind,amount,index))
    with (out/'objects.bin').open('wb') as fp:
        fp.write(np.cumsum([0]+list(map(len,groups))).astype('<u2').tobytes())
        for group in groups:fp.write(b''.join(group))
    args=bytearray([255]*3072)
    for op,row in scm.ops.items():
        if op<len(args):args[op]=row['num_params']
    with (out/'logic.bin').open('wb') as fp:
        fp.write(b'SCM3'+struct.pack('<136I',*scm.offsets)+args)
        for key in [1836,1840,1844,1860,1864,1868,568,572,576,1848,1852,1856]:
            fp.write(struct.pack('<f',variables['$'+str(key)]))
        tags=np.array([p[:3] for i,p in instances() if ide.get(i,[''])[0].startswith('tag_')])
        assert tags.shape==(100,3)
        fp.write(tags.astype('<f4').tobytes())
        garages=[]
        for key in maps:
            if key.endswith('.ipl') and key in files:
                for r in records(key,('grge',)):
                    if r[-2]!='5':continue
                    x,y,z,ax,ay,bx,by=map(float,r[:7])
                    garages.append(((ax+bx)/2,(ay+by)/2,z))
        assert len(garages)==11
        fp.write(np.array(garages,'<f4').tobytes())
    save=out/'state.sav'
    if not save.exists():save.write_bytes(b''.join(bytes(496)+b'SA-STATE-SAVE01'+bytes([s]) for s in (0,1)))
if __name__=='__main__':build()
