"""Decode the 32-bit particle definitions bundled with build 3190."""
from assets import *
import math,random

effects=sorted(k.split('/')[-1].split('.')[0] for k in obb.namelist() if k.startswith('compiled32/particles/') and k.endswith('.xml.compiled'))
def emitters(name):
    b=zlib.decompress(obb.read('compiled32/particles/'+name+'.xml.compiled')[8:])
    count,size=struct.unpack_from('<II',b,8)
    assert size==356
    p=16+count*size
    def integer():
        nonlocal p
        p+=4
        return struct.unpack_from('<i',b,p-4)[0]
    def text():
        nonlocal p
        n=integer();p+=n
        return b[p-n:p].decode('ascii')
    def curve(expected):
        nonlocal p
        n=integer()
        assert n==expected,(name,i,k,p,n,expected)
        p+=20*n
        return list(struct.iter_unpack('<fffii',b[p-20*n:p]))
    for i in range(count):
        a=np.frombuffer(b,'<i4',89,16+i*size)
        num=integer();label=text();tracks={};fields=[]
        for k in [*range(9,31,2),35,31,33,37,*range(43,53,2),39,41,*range(53,89,2)]:
            if k in (53,55):
                assert integer()==20
                data=np.frombuffer(b,'<i4',5*a[k+1],p).reshape(-1,5)
                p+=20*a[k+1]
                for row in data:fields.append((int(row[0]),curve(row[2]),curve(row[4])))
            else:
                tracks[k]=curve(a[k+1])
                if k==9:tracks['end']=text()
        yield num,label,a,tracks,fields
    assert p==len(b),(name,p,len(b))
def value(track,t,r,base=0):
    if not track:return base
    last=track[0]
    for point in track:
        if point[0]>=t:
            f=max(0,min(1,(t-last[0])/max(.0001,point[0]-last[0])))
            if last[3]==0:f=0
            elif last[3]==2:f*=f
            elif last[3]==3:f=1-(1-f)**2
            return (1-f)*(last[1]+(last[2]-last[1])*r)+f*(point[1]+(point[2]-point[1])*r)
        last=point
    return last[1]+(last[2]-last[1])*r

def simulate(name):
    from timeline import bitmap,resource,compose
    rng=random.Random(name)
    size=64 if name in ('powie','doom','pow','potatomine','jackexplode','zamboniexplosion','bossexplosion','catapultexplosion','gloomcloud') else 38
    if name in ('peasplat','snowpeasplat','starsplat','puffsplat','buttersplat','puffshroomtrail','snowpeatrail','snowpeapuff'):size=16
    unit=.263
    if name.startswith('zombie') and name not in ('zombierise','zombie_boss_fireball'):
        size=56;unit=.235
    frames=[[] for _ in range(60)]
    duration=4
    for num,label,a,t,fields in emitters(name):
        key=resource(num) if num>=0 else {'pinata':'STAR_PARTICLES','zombiefutureglasses':'REANIM_ZOMBIE_DISCO_GLASSES'}.get(name)
        if not key:continue
        pic=bitmap(key)
        rows,cols=regions['IMAGE_'+key][-2:]
        rows=max(1,rows);cols=max(1,cols)
        h,w=pic.shape[0]//rows,pic.shape[1]//cols
        lifetime=max(1,value(t[9],0,rng.random(),value(t[37],0,.5,70)))
        rate=value(t[13],0,.5)
        amount=max([value(t[15],r/10,.6) for r in range(11)]+[rate*lifetime/100,1])
        amount=min(36,max(1,round(min(amount,value(t[19],0,.5,48)))))
        for j in range(amount):
            r=rng.random()
            born=round(j*100/rate) if rate else 0
            life=max(1,round(value(t[37],0,r,lifetime)))
            duration=max(duration,min(60,math.ceil((life+born)/5)))
            angle=math.radians(value(t[41],0,rng.random(),rng.uniform(0,360)))
            speed=value(t[39],0,rng.random())/100
            dx,dy=math.sin(angle)*speed,math.cos(angle)*speed
            radius=value(t[21],0,rng.random());az=rng.random()*math.tau
            x=radius*math.cos(az)+value(t[23],0,r)+value(t[27],0,rng.random())
            y=radius*math.sin(az)+value(t[25],0,r)+value(t[29],0,rng.random())
            if name=='poolsparkly':x=x%120-60;y=y%90-45
            if name=='icesparkle':x=x%128-64;y-=51
            if name=='seedpacketpick':x-=25;y-=80
            rot=rng.random()*360 if a[5]&1 else 0
            column=(int(a[1])+rng.randrange(max(1,int(a[3]))))%cols
            crop=pic[(a[2]%rows)*h:(a[2]%rows+1)*h,column*w:(column+1)*w]
            for tick in range(min(life,300-born)):
                progress=tick/life;st=(tick+born)/lifetime
                ox=oy=0
                for kind,tx,ty in fields:
                    u=value(tx,progress,r);v=value(ty,progress,r)
                    if kind==1:dx*=1-u;dy*=1-v
                    if kind==2:dx+=u*.01;dy+=v*.01
                    if kind==6:ox+=u;oy+=v
                    if kind==8 and y>=v and dy>0:
                        dy*=-value(t[75],progress,r,.3);y=v;dx*=.45
                x+=dx;y+=dy;rot+=value(t[69],progress,r)*.01
                if (tick+born)%5:continue
                scale=value(t[71],progress,r,1)
                stretch=value(t[73],progress,r,1)
                opacity=value(t[49],st,r,1)*value(t[63],progress,r,1)
                if opacity<=.03 or abs(scale)<.001:continue
                m=math.radians(rot);c,s=math.cos(m)*scale,math.sin(m)*scale
                mat=np.array([[c,-s*stretch,x+ox],[s,c*stretch,y+oy]],dtype='f')
                mat[:,2]-=mat[:,:2]@np.array([w/2,h/2])
                color=np.array([value(t[k],progress,r,1)*value(t[k-14],st,r,1) for k in (57,59,61)])
                sprite=crop
                if np.any(color!=1):
                    sprite=crop.copy();sprite[:,:,:3]=np.clip(sprite[:,:,:3]*color,0,255)
                frames[(tick+born)//5].append((sprite,mat,min(1,opacity)))
    rect=np.array([[-1,-1],[1,1]])*size/(2*unit)
    if name=='fumecloud':rect[:,0]+=size/(3*unit)
    return [compose(frame,rect,size,size,True) for frame in frames[:duration]]

def append(bank,header):
    from timeline import writeclip,actors
    # Trail definitions contain width and opacity curves, not emitters.
    b=zlib.decompress(obb.read('compiled32/particles/icetrail.trail.compiled')[8:])
    assert struct.unpack_from('<I',b,60)[0]==2122
    sheet=Image.new('RGB',(640,704),'#495948')
    with header.open('a') as f:
        print('enum ParticleId {',file=f)
        for j,name in enumerate(effects+['icetrail']):
            i=len(actors)+j
            if name=='icetrail':
                from convert import rgb565
                frames=[np.frombuffer(rgb565(image('ICETRAIL').resize((23,17))),'<u2').reshape(17,23)]
            else:frames=simulate(name)
            peak=max(frames,key=np.count_nonzero)
            assert peak.any(),name
            im=Image.frombytes('RGB',peak.shape[::-1],peak.tobytes(),'raw','BGR;16')
            x=j%10*64;y=j//10*64
            sheet.paste(im,(x,y));ImageDraw.Draw(sheet).text((x,y+50),name[:9])
            meta=writeclip(bank,frames,20)
            directory=bytearray(512);directory[:12]=directory[372:384]=meta
            directory[384:416]=name.encode().ljust(32,b'\0');directory[416]=1
            pos=bank.tell();bank.seek((10+i)*512);bank.write(directory);bank.seek(pos)
            print('p_'+name+'='+str(i)+',',file=f)
        print('effectEnd='+str(i+1)+'};',file=f)
    sheet.save(work/'particles.png')
if __name__=='__main__':
    for name in effects:list(emitters(name))
    print(len(effects),'particle systems')
