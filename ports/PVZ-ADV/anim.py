"""REANIM transform tracks shared by the timeline and particle exporters."""
from assets import *

names='peashootersingle sunflower cherrybomb wallnut potatomine snowpea chomper peashooter puffshroom sunshroom fumeshroom gravebuster hypnoshroom scaredyshroom iceshroom doomshroom lilypad squash threepeater tanglekelp jalapeno caltrop torchwood tallnut seashroom plantern cactus blover splitpea starfruit pumpkin magnetshroom cabbagepult pot cornpult coffeebean garlic umbrellaleaf marigold melonpult gatlingpea twinsunflower gloomshroom cattail wintermelon goldmagnet spikerock cobcannon imitater'.split()
names+=['zombie'+('_'+n if n!='basic' else '') for n in 'basic basic basic polevaulter basic paper basic football disco backup basic snorkle zamboni bobsled dolphinrider jackbox balloon digger pogo yeti bungi ladder catapult gargantuar imp boss'.split()]
resources=list(regions)
assert resources[521+200]=='IMAGE_REANIM_PEASHOOTER_BACKLEAF'

@lru_cache(None)
def decode(anim):
    b=zlib.decompress(obb.read('compiled32/reanim/'+anim+'.reanim.compiled')[8:])
    n=struct.unpack_from('<I',b,8)[0];p=24+n*16
    result=[]
    for i in range(n):
        length=struct.unpack_from('<I',b,p)[0]
        name=b[p+4:p+4+length].decode().lower()
        p+=length+8
        count=struct.unpack_from('<I',b,24+16*i+12)[0]
        a=np.frombuffer(b,'<f4',count*11,p).reshape(-1,11)[:,:8].copy()
        p+=44*count
        ids=np.empty(count,dtype=int)
        for j in range(count):
            ids[j],length=struct.unpack_from('<iI',b,p);p+=8+length
            length=struct.unpack_from('<I',b,p)[0];p+=4+length
        # -10000 and -1 are inherited transform and image fields.
        prev=np.array([0,0,0,0,1,1,0,1])
        for j in range(count):
            missing=a[j]==-10000
            a[j,missing]=prev[missing];prev=a[j]
            if j and ids[j]<0:ids[j]=ids[j-1]
        result.append((name,a,ids))
    return result
