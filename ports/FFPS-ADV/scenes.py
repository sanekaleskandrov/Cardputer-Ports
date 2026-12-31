"""Bake Fusion layers at their logical resolution, then sample once for the LCD."""
from source import *

def resize(im,size):
    return im.resize(size,Image.Resampling.LANCZOS)

def screen(color='black'):
    return Image.new('RGBA',(1920,1080),color)

def put(im,i,x,y,anchor=True,size=None):
    art=pic(i)
    if anchor:
        x-=images[i][2];y-=images[i][3]
    im.alpha_composite(resize(art,size) if size else art,(x,y))

def tiles(im,i,x,y,w,h):
    tile=pic(i)
    for v in range(y,min(im.height,y+h),tile.height):
        for u in range(x,min(im.width,x+w),tile.width):
            im.alpha_composite(tile,(u,v),(0,0,min(tile.width,x+w-u),min(tile.height,y+h-v)))

def scene(j,include=(),skip=(),base=True):
    im=screen()
    for _,k,x,y,*_ in frames[j][1]:
        name,t,_,v=objects[k]
        if k in skip:continue
        if t==0 and base:
            w,h=unpack('ii',v,8)
            if u16(v,24)==3:tiles(im,u16(v,26),x,y,w,h)
            else:im.paste(tuple(v[26:29]),(x,y,x+w,y+h))
        if t==1 and base:put(im,u16(v,len(v)-2),x,y,False)
        if t==2 and k in include:put(im,ids(k)[0],x,y)
    return im

@lru_cache(None)
def face(px):
    return ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf',px)

def write(im,x,y,s,px=54,anchor='mm',color='white',limit=1800):
    while px>20 and face(px).getlength(s)>limit:px-=1
    ImageDraw.Draw(im).text((x,y),s,font=face(px),fill=color,anchor=anchor)

def caption(k):
    return text(objects[k][3][144:])

def mazeImage():
    maze=Image.new('RGBA',(1440,1350))
    for i,x,y in [(400,0,0),(786,1024,0),(834,0,1024),(851,1024,1024)]:
        put(maze,i,x,y,False)
    return maze

def catalog(cat):
    im=scene(4,skip=[752,754,764,766])
    put(im,1090,0,0,False,im.size)
    pane=pic(ids(761)[cat])
    for j in range(4):
        im.alpha_composite(pane,(1225-371*(j in (0,1)),515-371*(j in (0,3))))
        pane=pane.transpose(Image.Transpose.ROTATE_90)
    pane=pic(ids(762)[cat])
    im.alpha_composite(pane,(63,607))
    im.alpha_composite(pane.transpose(Image.Transpose.ROTATE_180),(433,607))
    for _,k,x,y,*_ in frames[4][1]:
        _,typ,_,v=objects[k]
        if typ==0 and k!=767:tiles(im,u16(v,26),x,y,*unpack('ii',v,8))
        if typ==1:put(im,u16(v,len(v)-2),x,y,False)
        if k in [686,687,680,681,689,695,691,700,743]:
            put(im,ids(k)[0],x+80*(k==[686,687,680,681][cat]),y)
    put(im,684,0,38,False,(1920,70))
    return im

def hall(level):
    n=min(level,2)
    im=Image.new('RGBA',(3840,2160),'black')
    tiles(im,155,0,0,*im.size)
    for i in ids(1000+level):put(im,i,1874,1239)
    for i in ids(1012+n):put(im,i,[956,768,468][n],[731,540,486][n])
    for _,k,x,y,*_ in frames[5][1]:
        if k==[798,792,793][n]:
            put(im,[238,235,239][n],x,y)
    # Keep both halves resident; the keyboard camera follows the selected prop.
    width=[1920,2400,3072][n]
    left=1874-width//2
    return resize(im.crop((left,0,left+width,2160)),(240,270))

def scenes():
    def lcd(im):return resize(im,(240,135))
    im=resize(pic(802),(1920,1080))
    for _,k,x,y,*_ in frames[1][1]:
        if k in [544,545,546,547,556,557]:put(im,ids(k)[0],x,y)
    put(im,775,0,0,False,im.size)
    write(im,48,1036,'v 1.0.8',40,'lm')
    write(im,1880,1036,'© 2017-2025 Scott Cawthon',40,'rm')
    yield 2800,lcd(im)
    im=scene(17,[374])
    for j in range(4):put(im,1603+j,816,384+112*j)
    yield 2801,lcd(im)
    im=screen()
    for j,k in enumerate([1961,1971,1962,1980,1963,1981,1969]):
        write(im,512+896*(j%2),176+224*(j//2),caption(k),61)
    put(im,1520,1664,944)
    yield 2802,lcd(im)
    im=screen()
    write(im,416,84,caption(1959),93,'lm')
    for j,s in enumerate(caption(1952).splitlines()):write(im,416,190+75*j,s,51,'lm',limit=1380)
    for j,k in enumerate([1957,1967,1958]):
        for y,s in enumerate(caption(k).splitlines()):write(im,256+352*j,784+61*y,s,55,limit=335)
    put(im,1520,1664,944)
    yield 2803,lcd(im)
    for j,objs in enumerate([[1622,1623,1621,1620,1609,1608],[1623,1898,1621,1620,1902,1896,1897],[1910,1911,1909,*range(1905,1908),1916,1917,1918],[]]):
        im=scene([30,55,56,31][j],objs,[1615])
        lines=im.copy()
        tiles(lines,1656,0,0,*im.size)
        im=Image.blend(im,lines,.32)
        yield 2804+j,lcd(im)
    im=resize(pic(539),(1920,1080))
    im.paste((40,80,144),(0,306,1920,716))
    for k in range(6):
        day=im.copy()
        if not k:put(day,1375,960,412)
        else:write(day,960,412,'DAY '+str(k+1),159)
        put(day,1376,788,584)
        yield 2808+k,lcd(day)
    for j in range(2):
        im=resize(pic(539),(1920,1080))
        put(im,[2172,772][j],696,537)
        if not j:put(im,543,1307,296)
        put(im,639,1309,1015)
        yield 2814+j,lcd(im)
    im=scene(3,[662,634,644,638,633,636])
    yield 2816,lcd(im)
    yield 2817,lcd(scene(38,[1716]))
    yield 2818,lcd(scene(39,[1720]))
    yield 2819,lcd(scene(43))
    goods=json.loads((root/'catalog.json').read_text('utf8'))['goods']
    for j,(name,icon,price,*stats) in enumerate(goods):
        if j%15==0:base=catalog(j//15)
        im=base.copy()
        put(im,icon,1231,555)
        write(im,879,184,name.title(),48,'lm',limit=562)
        for q,k in enumerate([683,710,711,718,705 if j!=59 else 726]):
            y=644+q*59
            write(im,88,y,caption(k),46,'lm',limit=359)
            val=stats[5 if q==4 and j==59 else q]
            write(im,484,y,str(val),48,'rm')
            for f in range(10):
                color=('#f53737' if q==4 and j!=59 else '#65f87a') if f<val else '#29334a'
                im.paste(color,(507+26*f,y-14,528+26*f,y+14))
        yield 2820+j,lcd(im)
    for j in range(4):
        im=hall(j)
        for h in range(2):yield 2880+j*2+h,im.crop((0,h*135,240,h*135+135))
    im=pic(1437).crop((0,118,1655,1198))
    yield 2888,resize(im,(207,135))
    for j,i in enumerate([789,791,792,2566,1940,1973,1969,1971,1972,1968]):
        yield 2889+j,resize(pic(i),tuple(round(v/8) for v in images[i][:2]))
    im=screen()
    put(im,1543,960,320)
    put(im,1601,896,384);put(im,1608,896,496)
    write(im,960,265,caption(369),63)
    yield 2899,lcd(im)
    for j,i in enumerate([14,13,17,24,25]):
        yield 2900+j,resize(pic(i),(95,121))
    im=screen()
    put(im,314,612,469,False)
    yield 2905,lcd(im)
    for j,i in enumerate([1603,1604,1605,1606,1597,1545,1559,1568,1520,1514,1560,319,316,320,321]):
        yield 2906+j,resize(pic(i),tuple(round(v/8) for v in images[i][:2]))
    for j in range(6):
        yield 2921+j,resize(pic(ids(746)[j]),(round(images[ids(746)[j]][0]/8),8))
    for j,i in enumerate([62,61,60,59,337,708,1463,1464,849,852,853,854,1132,1134,1135,1137,944,940,127,128,1155,2115,2034,1650,1925,1929,1865,1996,2123,2119,1380]):
        yield 2927+j,resize(pic(i),tuple(max(1,round(v/8)) for v in images[i][:2]))
    for j in range(6):
        yield 2958+j,resize(pic(710+j),(38,15))
    for j,i in enumerate(ids(580)):
        yield 2964+j,resize(pic(i),tuple(round(v/8) for v in images[i][:2]))
    for j,i in enumerate([365,366,*range(346,365),392]):
        yield 2979+j,resize(pic(i),(25,25))
    for j,phrase in enumerate(caption(1666).strip().split('\r\n\r\n\r\n')):
        lines=phrase.strip().splitlines()
        if not lines:continue
        im=screen()
        for n,line in enumerate(lines):write(im,960,60+84*n,line,66,color='#c4c4c4',limit=1750)
        yield 3001+j,lcd(im).crop((0,0,240,min(135,12*len(lines)+2)))
    for j,i in enumerate([2177,2174,2175]):
        im=screen((0,0,0,0));put(im,i,972,1080)
        put(im,2428,1404,493);put(im,2217,1404,493)
        yield 3026+j,lcd(im).crop((47,16,210,98))
    sizes=[(58,10)]*4+[(45,9),(43,9),(34,9),(46,6),(96,8),(80,23)]
    for j,i in enumerate([949,950,1136,952,197,846,223,1480,1155,2115]):
        yield 3029+j,resize(pic(i),sizes[j])
    maze=resize(mazeImage(),(240,225))
    yield 3039,maze.crop((0,0,240,135))
    yield 3040,maze.crop((0,135,240,225))
    for j,i in enumerate([*ids(203),1259,1280,1313,1250]):
        yield 3041+j,resize(pic(i),(8,8) if j<18 else (10,12))
    yield 3060,lcd(scene(8,skip=[99,114]))
    for j,i in enumerate([1080,1081,1083,872,1103,1783,2427,1959,2297,2295,2135,1633,2385,1245,2443,1853,2363,784,1832,1014]):
        yield 3061+j,resize(pic(i),tuple(round(v/8) for v in images[i][:2]))

if __name__=='__main__':
    result=dict(scenes())
    print(len(result),max(result),[(i,im.size) for i,im in result.items() if i>=3001])
    out=Image.new('RGB',(960,675))
    for n,i in enumerate([2800,2801,2802,2803,2804,2805,2806,2807,2808,2814,2816,2817,2820,2821,2875,2888,2880,2882,2884,2899]):
        out.paste(result[i],(n%4*240,n//4*135))
    out.resize((1920,1350),Image.Resampling.NEAREST).save(work/'layouts.png')
