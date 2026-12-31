from source import *
from content import *
import json
from world import decode

if not (work/'map.npz').exists() or '--decode' in sys.argv:decode()
m=np.load(work/'map.npz');t=m['tiles'];w=m['walls'];a=m['liquid']
W,H=t.shape
lut=np.zeros(1024,dtype='u1')
def tile(name):return tiles.index(name)
for name,ids in {
 'Dirt':[0], 'Rock':[1,38,39,45,46,47,48,54,130,131,162,165+10,179,180,181,182,183,202,203,268,321,367,368,369],
 'Grass':[2,109,477], 'Copper':[7,166], 'Iron':[6,167], 'Silver':[9,168], 'Gold':[8,169],
 'Sand':[53,112,116,123,234], 'Snow':[147], 'Ice':[161,163,164,200], 'Mud':[59], 'Jungle':[60],
 'Purple':[23], 'Evil':[25,117,192,199], 'Ash':[57], 'Hellstone':[58,76],
 'Brick':[41,43,44,75,118,119,120,121,122,140], 'Timber':[30,124,191,383,384], 'Clay':[40],
 'Cloud':[189,196,460], 'Obsidian':[56], 'Temple':[226,225], 'Sandstone':[396,397,404],
 'Mushroom':[70], 'Trunk':[5,72,323], 'Plant':[3,24,61,73,74,110,113], 'Flower':[82,83,84,184],
 'Shroom':[71], 'Torch':[4,33,49,93,100,174], 'Platform':[19,314,380,427,435],
 'Rope':[213,214,353,365,366], 'Web':[51], 'Vine':[52,62,115,205,382],
 'Crystal':[63,64,65,66,67,68,178], 'Cactus':[80], 'Spike':[48,232], 'Sapling':[20]
}.items():lut[ids]=tile(name)
chunk=lut[t];chunk[(a>0)&(chunk==0)]=np.take([0,tile('Water'),tile('Lava'),tile('Honey')],a[(a>0)&(chunk==0)])
tree=chunk==tile('Trunk')
# Side branches are drawn with the trunk and must not drop a second tree.
trunk=tree&(np.roll(tree,1,1)|np.roll(tree,-1,1))
chunk[tree&~trunk]=0
chunk[trunk&~np.roll(trunk,1,1)]=tile('Leaves')
chunk[(t==3)&(np.indices((W,1))[0]%11==3)]=tile('Shroom')
for name,ids,tw,th in [('Life',[12],2,2),('Pot',[28],2,2),('Door',[10,11],1,3),('Bench',[18],2,1),
                      ('Furnace',[17],3,2),('HellForge',[77],3,2),('Anvil',[16],2,1),('Table',[14],3,2),('Chair',[15],1,2),
                     ('Bed',[79],4,2),('Altar',[26],3,2),('Orb',[31],2,2),('Grave',[85],2,2)]:
    for id in ids:
        mask=t==id
        for x,y in zip(*np.where(mask)):
            if mask[x,y]:
                mask[x:x+tw,y:y+th]=False
                chunk[x+tw//2,min(y+th-1,H-1)]=tile(name)
chests=json.loads((work/'chests.json').read_text())
loot=bytearray()
for x,y,stack in chests:
    chunk[x,y+1]=tile('Chest')
    assert len(stack)<=12 and all(0<k<=6195 for k,n in stack)
    entry=struct.pack('<HH',x,y+1)+b''.join(struct.pack('<HH',k,n)for k,n in stack)
    loot+=entry.ljust(52,b'\0')
assert len(chests)==174
chunk|=np.where(w==0,0,np.where(w==4,128,np.where(np.isin(w,[7,8,9,94,95,96,97,98,99]),192,64))).astype('u1')
with (dest/'world.bin').open('wb') as bank:
    bank.write(struct.pack('<4s6H',b'TER2',W,H,2099,224,28,16).ljust(512,b'\0'))
    bank.write(chunk.T.reshape(75,16,150,28).transpose(0,2,1,3).reshape(-1,448).tobytes())
    bank.write(loot)
    print('Tutorial',bank.tell(),'bytes')
# Each world has two copies of its metadata and each 28x16 sector.
for j in range(3):
    p=dest/f'world{j+1}.sav'
    if not p.exists():
        with p.open('xb') as f:
            for i in range((11250+16)*2):f.write(struct.pack('<4sHH',b'TER1',j,i)+bytes(504))
