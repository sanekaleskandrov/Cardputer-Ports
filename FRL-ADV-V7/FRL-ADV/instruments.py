"""Repack the original race dashboard icons and bitmap font from level19."""
from PIL import Image,ImageFilter,ImageFont,ImageDraw
import io
import numpy as np
import struct

def instruments(apk,table,out):
    icons=apk.files['63d7edd43ee664302906208f6af3c745'].objects
    resize=Image.Resampling.LANCZOS
    # RGBA4444 leaves a four-bit coverage mask around small shapes.
    def rgba(im):
        r,g,b,a=(np.array(im.convert('RGBA'),dtype=np.uint16).transpose(2,0,1)+8)//17
        return (r<<12)|(g<<8)|(b<<4)|a
    # Resolve actual 16:9 RectTransforms of the Practice scene, including
    # anchors relative to the parent pivot.
    elements={3:'dial',1:'turbo',4:'tire',5:'tread'}
    found=set()
    def walk(r,origin=(0,0),size=(1280,720)):
        g=r.m_GameObject.read()
        if not g.m_IsActive:return
        def xy(p):return np.array([p.x,p.y])
        pivot=xy(r.m_Pivot)
        amin=xy(r.m_AnchorMin)
        span=(xy(r.m_AnchorMax)-amin)*size
        center=origin+amin*size+span*pivot+xy(r.m_AnchoredPosition)
        extent=(span+xy(r.m_SizeDelta))*xy(r.m_LocalScale)
        origin=center-extent*pivot
        for component in g.m_Component:
            if component.component.type.name!='MonoBehaviour':continue
            o=component.component.deref()
            typ=o.read(check_read=False).m_Script.read().m_ClassName
            if typ not in ('Image','Text'):continue
            d=o.get_raw_data()
            fid,i=struct.unpack_from('<iq',d,88)
            if typ=='Text' and g.m_Name in ('KPH','GEAR'):
                print('#define',g.m_Name+'_X',round(center[0]*3/16),file=out)
                print('#define',g.m_Name+'_Y',round((720-center[1])*3/16),file=out)
            if typ!='Image' or not fid or i not in elements:continue
            assert apk.files[o.assets_file.externals[fid-1].path.split('/')[-1]].objects[i]==icons[i]
            name=elements[i]
            w,h=np.rint(extent*3/16).astype(int)
            x,y=round(origin[0]*3/16),round((720-origin[1]-extent[1])*3/16)
            alpha=round(struct.unpack_from('<f',d,56)[0]*32)
            print(name,x,y,w,h,alpha)
            assert 0<=x<=240-w and 0<=y<=135-h
            table('uint16_t',name+'Pixels',rgba(icons[i].read().image.resize((w,h),resize)))
            print('static const Icon %s={%sPixels,%d,%d,%d,%d,%d};'%(name,name,x,y,w,h,alpha),file=out)
            found.add(i)
        for k in r.m_Children:walk(k.read(),origin,extent)
    walk(next(r for r in (o.read() for o in apk.objects('level19','RectTransform'))
              if r.m_GameObject.deref().peek_name()=='Dashboard'))
    assert found==set(elements)
    sheets={o.peek_name():o for f in apk.files.values() for o in f.objects.values()
            if o.type.name=='Sprite' and o.peek_name() in ('TRACK-P1','TRACK-P2','TRACK-P3','TRACK-P4','UI-TRACK-BG1')}
    symbols=['3_25','3_13','3_19','3_26','3_7','2_20','_2','_18','_4','_13','5_10','5_11','5_12','5_3','5_5','5_7','3_8','3_20']
    sprites={o.peek_name():o for f in apk.files.values() for o in f.objects.values()
             if o.type.name=='Sprite' and (o.peek_name() or '').startswith('FR-UI-ICONS')}
    masks=[]
    for symbol in symbols:
        im=sprites['FR-UI-ICONS'+('' if symbol.startswith('_') else '-')+symbol].read().image.convert('RGBA')
        im.thumbnail((15,15),resize)
        mask=Image.new('L',(16,16));mask.paste(im.getchannel('A'),((16-im.width)//2,(16-im.height)//2))
        masks.append(np.packbits(np.array(mask)>100,axis=1,bitorder='little'))
    table('uint8_t','symbols',masks)
    logo=sheets['UI-TRACK-BG1'].read().image.convert('L').resize((120,68),resize)
    table('uint8_t','paper',np.packbits(np.asarray(logo)>90,bitorder='little'))
    assets={o.peek_name():o for f in apk.files.values() for o in f.objects.values()
            if o.type.name=='Texture2D' and (o.peek_name().startswith('TUTORIAL') or
              o.peek_name() in ('garage','garage_tools1','garage_tools2'))}
    def picture(key):return assets[key].read().image.convert('RGB')
    lessons=Image.new('RGB',(112,315))
    for i,k in enumerate([1,2,3,4,5]):
        lessons.paste(picture('TUTORIAL'+str(k)).resize((112,63),resize),(0,63*i))
    r,g,b=np.asarray(lessons.filter(ImageFilter.UnsharpMask(.8,65,3)),dtype=np.uint16).transpose(2,0,1)
    table('uint8_t','guidePixels',(((r>>3)<<11)|((g>>2)<<5)|(b>>3)).astype('<u2').ravel().view('u1'))
    face=next(o.read() for f in apk.files.values() for o in f.objects.values()
              if o.type.name=='Font' and o.peek_name()=='OpenSansSemibold')
    font=ImageFont.truetype(io.BytesIO(bytes(face.m_FontData)),40)
    glyphs=[]
    for ch in [*range(32,96),*range(1040,1072)]:
        im=Image.new('L',(80,64))
        ImageDraw.Draw(im).text((0,0),chr(ch),font=font,fill=255)
        im=im.crop(im.getbbox()).resize((6,8),resize)
        glyphs.append(np.packbits(np.array(im)>85,axis=1,bitorder='little'))
    table('uint8_t','menuFont',glyphs)
    for i,name,w,h in [(6,'needle',16,6),(7,'shadowNeedle',16,6),(2,'boostNeedle',9,4)]:
        spr=icons[i].read()
        assert spr.m_Name.startswith('FR-UI-ICONS-2')
        table('uint16_t',name,rgba(spr.image.resize((w,h),resize)))
    font=apk.files['3ebf00bba02a84caaaac783fe2ea3d88'].objects[1].read()
    assert font.m_Name=='FR_MAIN_FONT_NARROW SHADOW'
    sheet=dict(font.m_DefaultMaterial.read().m_SavedProperties.m_TexEnvs)['_MainTex'].m_Texture.read().image
    info={chr(r.index):r.uv for r in font.m_CharacterRects}
    for name,w,h in [('smallDigit',5,8),('largeDigit',7,11)]:
        digits=[]
        for ch in '0123456789NR':
            uv=info[ch]
            rect=(uv.x,1-uv.y-uv.height,uv.x+uv.width,1-uv.y)
            tile=sheet.crop(tuple(round(a*512) for a in rect))
            # Preserve the cutouts in N, R, 6, 8 and 9 at LCD resolution.
            a=np.array(tile.getchannel('R'),dtype=np.uint16)*np.array(tile.getchannel('A'))//255
            mask=Image.fromarray(a.astype('uint8')).filter(ImageFilter.MinFilter(3))
            a=np.array(mask.resize((w,h),resize),dtype=int)
            digits.append(np.clip((a-58)*15//158,0,15))
        coverage=np.asarray(digits,dtype='u1').ravel()
        table('uint8_t',name,coverage[::2]|(coverage[1::2]<<4))
