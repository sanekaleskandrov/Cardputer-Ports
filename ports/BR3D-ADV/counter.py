"""Fit the original DOTMATRI glyphs and counter graphics into 1-bit masks."""
from PIL import Image, ImageDraw, ImageFont
import numpy as np
from assets import root, work, texture, pack
from scene import Scene

out=['// Generated from the counter assets by counter.py.', 'namespace dial {']
def mask(name,im,w,h,threshold=92,trim=True):
    if trim:im=im.crop(im.getbbox())
    im=im.resize((w,h),Image.Resampling.LANCZOS)
    bits=np.packbits(np.asarray(im)>=threshold,axis=1).ravel()
    out.append('constexpr unsigned char '+name+'[]={'+','.join(map(str,bits))+'};')

font=ImageFont.truetype(str(work/'DOTMATRI.font'),137)
sheet=Image.new('L',(8,36*10))
for i,letter in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'):
    im=Image.new('L',(80,128))
    ImageDraw.Draw(im).text((0,0),letter,font=font,fill=255)
    im=im.crop(im.getbbox())
    w=max(1,round(im.width*7/96))
    dots=im.resize((w,7),Image.Resampling.BOX)
    sheet.paste(dots.resize((min(8,w*2),10),Image.Resampling.NEAREST),(max(0,4-w),i*10))
mask('font',sheet,8,360,95,False)
def icon(path):return texture(path,'RGBA').getchannel('A')
for key,path in [('bolt','defib charge png'),('broken','defib charge broke6')]:
    mask(key,icon(path),8,15,{'bolt':83,'broken':56}[key])
mask('rounds',icon('display rounds.png'),56,34,112)
mask('dot',icon('display round indicator.png'),8,8)
mask('error',icon('health counter corruption'),56,32,126)
console=Image.new('L',(200,50))
small=ImageFont.truetype(str(work/'hydrogen.font'),90)
lines=[node[2]['text'] for node in Scene(pack).nodes[1243:1248]]
for i,line in enumerate(lines):
    for j,ch in enumerate(line):
        if ch==' ':continue
        im=Image.new('L',(96,128))
        ImageDraw.Draw(im).text((0,0),ch,font=font if ch.isalnum() else small,fill=255)
        im=im.crop(im.getbbox())
        w,h=(2,2) if ch=='.' else (4,7)
        console.paste(im.resize((w,h),Image.Resampling.BOX),(5*j,10*i+9-h))
mask('console',console,200,50,92,False)
out.append('}')
(root/'counter.h').write_text('\n'.join(out)+'\n','utf8')
