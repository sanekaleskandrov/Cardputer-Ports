"""Low detail roadside pickups, with links back to the full scene index."""
from pack import *

data=(sd/'scenes.bin').read_bytes()
_,count,p=struct.unpack_from('<4sII',data)
names=json.loads((tmp/'scenes.json').read_text('utf8'))
eligible={k.split('/')[-1].split('.')[0]:k for k in find(r'^assets/items/pickupable/.*tscn.remap$')}
table=[];bank=bytearray();shapes=[]
# Masses in kg where the supplied item definitions give a value. Group
# related vehicle parts when the scene leaves its mass to runtime scripts.
mass={'screwdriver':.15,'beer':.5,'cigi':.05,'kiflike':.1,'zsemle':.1,'kolbasz':.4,
      'szalonna':.5,'csoki':.1,'linzer':.05,'szifon':1,'vodor':1.5,'barrel':20,
      'bed':120,'szanko':8,'raklap':15,'box':4,'benzineskanna':3,'oil_can':2,
      'trophy_stark':3,'katana':1.2,'gold':12,'tire_felni':12,'bus01_tire_felni':30,
      'bus_tire_gumi':25,'car07_tire_gumi':8,'bike01_tire':4,'ujtv':10,'palack01':6,
      'deszka':4,'hand':.5,'polip':1,'broom':1,'leszivocso':.5,'music_box':1,
      'clock':.5,'magazin':.2,'legycsapo':.1,'tavcso':.8,'tape_measure_centi':.3,
      'ballfocilabda':.44,'fridge':65,'sulyzo1':5,'szelveny':3,'regizseblampa':.5}
def shape(v,name,kg=None):
    rolling=bool(re.search('tire|wheel|rim|ballfocilabda',name))
    if kg is None:
        kg=mass.get(name,80 if 'engine' in name else 18 if 'door' in name or rolling
                    else 12 if re.search('bumper|hood|trunk|tank|coolant',name) else 2)
    x,y,z=np.clip(np.ptp(v,axis=0)*.5,.04,1.4)
    material=2 if name=='ballfocilabda' else 1 if rolling else 0
    shapes.append((round(kg*100),round(max(x,z)*100),round(y*100),round(z*100),material))
for i,(off,size,_,_,title)in enumerate(struct.iter_unpack('<IIHH36s',data[p:])):
    if names[i]not in eligible:continue
    nv,nf=struct.unpack_from('<HH',data,off)
    xyz=np.frombuffer(data,'<i2',nv*3,off+4).reshape(-1,3)/512
    if abs(np.ptp(xyz,axis=0).max()-1)<.005 and abs(xyz).max()<=.501:
        # Reverse the album's unit-size normalization for small pickups.
        original=model(eligible[names[i]])
        extent=np.ptp(np.concatenate([v for v,*_ in original]),axis=0).max() if original else 0
        if extent<.25:xyz*=extent if extent>.02 else .1
    fs=np.frombuffer(data,'<u2',nf*4,off+4+nv*6).reshape(-1,4)
    c=fs[:,3];rgb=np.column_stack(((c>>11)*8,((c>>5)&63)*4,(c&31)*8)).astype(float)
    v,f,c=geom([(xyz,fs[:,:3],rgb)],120,False)
    v-=(v.max(0)+v.min(0))*.5
    # Reject export helpers and huge scene units in the handheld LOD.
    v*=min(1.,2.8/max(.001,np.ptp(v,axis=0).max()))
    shape(v,names[i])
    b=encode(v,f,c)
    assert len(b)<=2048
    bank.extend(b.ljust(4096,b'\0'));table.append(i)
(sd/'cargo.bin').write_bytes(bank)
defs='constexpr u16 cargoIDs[]={'+','.join(map(str,table))+'};\n'
defs+='struct Hull{u16 grams10;u8 radius,height,length,material;};\nconstexpr Hull hulls[]={\n'
defs+=''.join('    {'+','.join(map(str,row))+'},\n' for row in shapes)+'};\n'
def function(name):
    if re.search(r'(^|_)wheel($|_)|felnitire',name):return 'Spare'
    if 'engine' in name:return 'Motor'
    if 'coolant' in name and 'tank' not in name:return 'Cooler'
    if name in ('csoki','linzer','kiflike','zsemle'):return 'Loaf'
    if name in ('kolbasz','szalonna'):return 'Meat'
    if name=='screwdriver':return 'Tools'
    return 'Count'
defs+='constexpr u8 functions[]={'+','.join(function(names[i]) for i in table)+'};\n'
defs+=f'constexpr int ballID={table.index(names.index("ballfocilabda"))+1};\n'
defs+='struct Chassis{u16 width,front,rear,height,kg;};\nconstexpr Chassis chassis[]={\n'
cars=re.findall(r'scene_(\w+)',(root/'drive.inc').read_text('utf8').split('};')[0])
weights=[780,1020,1080,745,815,1130,1260,840,935,1750,990,970,1510,1470,2030,1510,
         1120,1190,960,925,52,115,98,12500,5700,8900,2450]
for car,kg in zip(cars,weights,strict=True):
    off=struct.unpack_from('<I',data,p+names.index(car)*48)[0]
    nv=struct.unpack_from('<H',data,off)[0]
    xyz=np.frombuffer(data,'<i2',nv*3,off+4).reshape(-1,3)/512
    bounds=[abs(xyz[:,0]).max(),-xyz[:,2].min(),xyz[:,2].max(),np.ptp(xyz[:,1])]
    defs+='    {'+','.join(map(str,[round(a*100) for a in bounds]+[kg]))+'},\n'
defs+='};\n'
(root/'cargo.inc').write_text(defs,'ascii')
print(len(table),'pickups',len(bank),'bytes')
