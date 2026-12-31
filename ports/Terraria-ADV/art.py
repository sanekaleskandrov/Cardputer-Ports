from source import *
from content import *
from PIL import ImageOps
import json

index=[];buf=bytearray();symbols=[]
def add(name,im,size=None,smooth=False):
    im=im.convert('RGBA')
    if size:im=im.resize(size,Image.Resampling.LANCZOS if smooth else Image.Resampling.NEAREST)
    if name:symbols.append(f'constexpr int {name}={len(index)};')
    index.append((len(buf)//2,*im.size))
    a=np.asarray(im).astype('u2')
    c=(a[:,:,0]>>3)<<11|(a[:,:,1]>>2)<<5|(a[:,:,2]>>3)
    buf.extend(np.where(a[:,:,3]<93,0,np.maximum(c,1)).astype('>u2').tobytes())
def tint(im,rgb):
    a=np.array(im).astype('u2')
    a[:,:,:3]=(a[:,:,:3]*np.array(rgb)/255).clip(0,255)
    return Image.fromarray(a.astype('u1'))
def frame(im,n,count):
    h=im.height//count
    return im.crop((0,n*h,im.width,(n+1)*h))
def tile(n):return sprite('tiles','tiles_'+str(n))
def icon(n):return sprite('item','item_'+str(n))
def rect(im,x,y,w,h):return im.crop((x,y,x+w,y+h))
for i,(_,id,en,ru) in enumerate(items):
    im=icon(id) if id else Image.new('RGBA',(12,12))
    if id==75:im=frame(im,0,8)
    if id==520:im=frame(im,0,4)
    im.thumbnail((12,12),Image.Resampling.LANCZOS)
    add('icons' if not i else '',im)
def blocks():
    for k,n in enumerate([0,1,2,7,6,9,8,53,147,161,59,60,23,25,57,58,43,30,40,189,56,226,396,70,25,80]):
        im=tile(n)
        for i,(x,y) in enumerate([(18,18),(36,18),(54,18),(18,0),(36,0),(54,0),(0,18),(72,18),(36,36)]):
            part=rect(im,x,y,16,16)
            if n==80:part=rect(im,0,0,16,16)
            add('blockPics' if k+i==0 else '',part,(8,8))
blocks()
for i in range(10):add('plants' if not i else '',rect(tile(3),18*i,0,16,20),(8,10))
for i in range(4):add('bark' if not i else '',rect(tile(5),0,22*i,20,20),(10,10))
for i in [0,1,12,2,7]:
    im=sprite('trees','tree_tops_'+str(i))
    add('tops' if not i else '',rect(im,0,0,im.width//3,im.height),(39,37),True)
for i in range(2):add('branches' if not i else '',rect(sprite('trees','tree_branches_0'),42*i,0,40,40),(20,20),True)
for name,n,w,h in [('chestPic',21,36,36),('potPic',28,36,36),('heartPic',12,36,36),('benchPic',18,36,20),
                   ('anvilPic',16,36,20),('furnacePic',17,54,38),('platformPic',19,16,16),
                   ('doorPic',10,18,54),('chairPic',15,18,40),('tablePic',14,54,38),('torchPic',4,20,20),
                   ('bedPic',79,72,38),('altarPic',26,54,38),('orbPic',31,36,36),('campPic',215,54,38),
                   ('gravePic',85,36,38),('crystalPic',178,18,18),('webPic',51,18,18),('cactusPic',80,18,18)]:
    add(name,rect(tile(n),0,0,w,h),(w//2,h//2))
for i in range(4):add('cloudPics' if not i else '',sprite('clouds','cloud_'+str(i)),(44-i*5,16-i*2),True)
add('sunPic',obj('images/sun').image,(29,29),True)
add('moonPic',frame(obj('images/moon_0').image,0,8),(20,20),True)
for name,key in [('redHeart','heart'),('blueStar','mana')]:add(name,sprite('ui',key),(9,9),True)
layers={j:sprite('player',f'player_0_{j}')for j in range(13)}
def person(look,k):
    skin,hair,shirt,pants=[[(248,184,147),(191,81,39),(83,163,216),(55,68,124)],[(222,148,107),(56,36,61),(217,90,100),(71,54,71)],[(141,88,64),(254,208,110),(75,182,131),(80,65,57)]][look]
    im=Image.new('RGBA',(40,56))
    step=[0,5,7,9,11,13,15,17,19,3,2,1][k]
    def layer(j,col,x=0,y=0):
        im.alpha_composite(tint(rect(layers[j],40*x,56*y,40,56),col))
    layer(10,skin,0,step);layer(11,pants,0,step);layer(12,(109,70,53),0,step)
    layer(3,skin);layer(6,shirt)
    layer(0,skin);layer(1,(255,255,255));layer(2,(46,84,110))
    im.alpha_composite(tint(rect(sprite('player','player_hair_'+str([1,4,10][look])),0,0,40,56),hair))
    arm=[2,2,3,4][k-8] if k>=9 else 2
    for j,c in [(4,skin),(5,skin),(8,shirt)]:layer(j,c,arm,0)
    return im.crop((2,4,38,56))
for j in range(3):
    for k in range(12):add('heroPics' if not j+k else '',person(j,k),(18,26))
enemies=[(1,2,15,12),(3,3,17,23),(2,2,19,12),(49,4,19,15),(21,15,18,25),(6,2,19,31),
         (42,3,20,17),(48,6,30,23),(59,2,15,12),(61,3,26,30),(65,4,39,16),(5,2,11,15),(75,4,22,17),
         (7,1,16,23),(8,1,16,23),(9,1,16,23),
         (305,6,17,26),(338,15,19,21),(158,4,22,18),(552,14,24,21),(388,2,27,15),
         (412,1,17,22),(427,9,20,19),(420,6,19,22),(405,4,20,20),(27,16,18,24),(216,20,23,26)]
for j,(n,count,w,h) in enumerate(enemies):
    im=sprite('npc',f'npc_{n}')
    for k in range(2):
        part=frame(im,k%count,count)
        if n==1:part=tint(part,(89,167,255))
        add('mobPics' if not j+k else '',part,(w,h),True)
for k,key in enumerate(['guide','merchant','nurse','oldman','armsdealer','demolitionist','dryad','mechanic','goblintinkerer','wizard','steampunker','pirate','witchdoctor','truffle']):
    im=sprite('npc','townnpcs/'+key+'_default')
    add('townPics' if not k else '',rect(im,0,0,im.width,56),(20,28))
def palette(a,limit):
    a=a.flatten()
    colors,ids=np.unique(a,return_inverse=True)
    if len(colors)>limit:
        rgb=np.stack([(a>>11)*255//31,((a>>5)&63)*255//63,(a&31)*255//31],axis=1)
        q=Image.fromarray(rgb.astype('u1').reshape(1,-1,3)).quantize(limit-1,dither=Image.Dither.NONE)
        p=np.array(q.getpalette(),dtype='u2').reshape(-1,3)
        c=(p[:,0]>>3)<<11|(p[:,1]>>2)<<5|(p[:,2]>>3)
        ids=np.where(a==0,0,np.asarray(q).flatten().astype('u2')+1)
        colors=np.r_[0,np.maximum(c,1)][:limit]
    return colors.astype('>u2').tobytes(),ids.astype('u1')
packed=bytearray()
for i,(off,w,h) in enumerate(index):
    a=np.frombuffer(buf,dtype='>u2',count=w*h,offset=off*2)
    colors,ids=palette(a,16)
    if len(ids)%2:ids=np.pad(ids,(0,1))
    index[i]=(len(packed)//2,w,h)
    packed+=struct.pack('<H',len(colors)//2)+colors+(ids[::2]|(ids[1::2]<<4)).tobytes()
    packed+=bytes(len(packed)%2)
buf=packed
resident=len(buf)//2
print('Resident',resident*2)
for i in range(2):add('logoPic' if not i else '',sprite('ui','logo'+('2' if i else '')),(187,55),True)
for j,(n,num,w,h) in enumerate([(50,6,67,48),(4,6,49,65),(7,1,24,36),(222,12,63,54),(35,3,54,42),(113,2,60,54),(125,6,45,62),(126,6,45,62),(36,2,27,34),(114,2,55,49)]):
    im=sprite('npc','npc_'+str(n))
    for k in range(4):
        add('bossPics' if not j+k else '',frame(im,[0,1,num//2,num-1][k]%num,num),(w,h),True)
late=[(134,1,1,23,39),(127,6,1,51,54),(262,8,1,48,57),(245,7,1,65,56),(439,16,1,24,34),
      (517,1,1,39,75),(422,1,1,39,75),(507,1,1,39,75),(493,1,1,39,75),
      (396,3,3,52,64),(266,8,1,55,48),(668,5,5,65,64),(657,16,2,63,46),(370,8,1,64,49),
      (636,2,1,53,56),(327,12,1,39,58),(345,6,1,64,54),(392,4,1,64,47),(551,11,1,63,51),
      (397,4,1,29,35),(398,5,1,24,33),(246,6,1,34,37),(135,2,1,15,20),(128,1,1,15,22)]
for j,(n,num,cols,w,h) in enumerate(late):
    im=sprite('npc',f'npc_{n}')
    for k in range(4):
        f=[0,1,num//2,num-1][k]%num
        if n==396:f=k//2
        a=rect(im,0,im.height*f//num,im.width//cols,im.height//num)
        add('latePics' if not j+k else '',a,(w,h),True)
for i,n in enumerate([7,52,98,95,22,20,8,55,41,44,28,111,86,87,117,89,174,175,93,94]):
    im=sprite('background','background_'+str(n))
    add('backPics' if not i else '',im,(208,72),True)
    off=index[-1][0]*2
    pal,ids=palette(np.frombuffer(buf[off:],dtype='>u2'),256)
    buf[off:]=pal.ljust(512,b'\0')+ids.tobytes()
(dest/'art.bin').write_bytes(buf)
code='enum Tile {'+','.join(tiles)+'};\nenum Item {'+','.join(v[0]for v in items)+',ItemCount};\n'
code+='constexpr const char* labels[][2]={\n'+''.join('{"'+ru+'","'+en+'"},\n' for _,_,en,ru in items)+'};\n'
code+='struct Pic{u32 off;u16 w,h;};\nconstexpr Pic pics[]={\n'+''.join('{%d,%d,%d},\n'%r for r in index)+'};\n'
code+='constexpr int resident='+str(resident)+';\n'+'\n'.join(symbols)+'\n'
code+='enum Sound{'+','.join('s'+str(j) for j in music)+','+','.join('s'+s for s in sounds)+'};\n'
code+='constexpr u16 canonical[]={'+','.join(str(i)for k,i,en,ru in items)+'};\n'
(root/'art.inc').write_text(code,'utf8')
(root/'catalog.json').write_text(json.dumps(dict(items=items,tiles=tiles,sounds=sounds,music=music,images=index),ensure_ascii=False),'utf8')
print('Sprites',len(index),'bytes',len(buf))
