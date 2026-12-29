"""Rebuild the offline garage, exact RGB palette and menu artwork for the supplied APK."""
import io
import plistlib
import re
import struct
import sys
import zipfile
from pathlib import Path

import capstone
from elftools.elf.elffile import ELFFile
from PIL import Image, ImageChops, ImageFilter, ImageOps
from convert import Assets, array, R, resize, tint, GEN, SHA, SD
import hashlib


def colors(elf):
    """Decode the 107 constant cases of GameManager::colorForIdx, without executing ARM."""
    data=elf.stream.getbuffer()
    fn=elf.get_section_by_name('.dynsym').get_symbol_by_name('_ZN11GameManager11colorForIdxEi')[0]
    assert fn.entry.st_value==0x714dbc
    table=struct.unpack_from('<107H',data,next(elf.address_offsets(0x1121ed0)))
    cs=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_ARM)
    for delta in table:
        pc=0x714e14+4*delta
        pos=next(elf.address_offsets(pc))
        regs={'wzr':0}
        rgb=[None]*3
        for _,_,opcode,args in cs.disasm_lite(bytes(data[pos:pos+36]),pc):
            if opcode=='b':
                break
            reg,value=args.split(', ',1)
            if opcode=='mov':
                regs[reg]=int(value[1:],0)&255
            elif opcode=='strb':
                rgb[int(value.split('#')[1][:-1],0)-8]=regs[reg]
        assert None not in rgb
        yield (rgb[0]<<16)|(rgb[1]<<8)|rgb[2]


def pair(s):
    return tuple(map(float,s.strip('{}').split(',')))


def add_sheet(art,stem):
    frames=plistlib.loads(art.apk.read('assets/'+stem+'-hd.plist').strip())['frames']
    art.frames.update({k:(stem,v) for k,v in frames.items()})
    return frames


def mask(art,key,poses):
    # Channels hold the contribution of the primary, secondary and fixed white layers.
    # A black outline carries alpha but zero contribution from all three channels.
    stem='icons/'+key
    frames=add_sheet(art,stem)
    def part(prefix):
        layer=Image.new('RGBA',(192,192))
        for suffix,color in [('_2',(0,255,0)),('',(255,0,0)),('_3',(0,0,255)),('_extra',(0,0,255))]:
            name=prefix+suffix+'_001.png'
            if name not in frames:
                continue
            dx,dy=pair(frames[name]['spriteOffset'])
            pic=tint(art.frame(name),color)
            layer.alpha_composite(pic,(round(96+dx-pic.width/2),round(96-dy-pic.height/2)))
        return layer
    family=key.split('_')[0]
    if family in poses:
        result=Image.new('RGBA',(256,256))
        for piece in poses[family]:
            num=piece['texture'].split('_')[2]
            item=part(key+'_'+num)
            sx,sy=pair(piece['scale'])
            fx,fy=pair(piece['flipped'])
            x,y=pair(piece['position'])
            if fx: item=ImageOps.mirror(item)
            if fy: item=ImageOps.flip(item)
            item=item.resize((round(sx*192),round(sy*192)),R)
            item=item.rotate(-float(piece['rotation']),Image.Resampling.BICUBIC)
            if int(piece['tag'])<2: item=ImageChops.multiply(item,Image.new('RGBA',item.size,(166,166,166,255)))
            result.alpha_composite(item,(round(128+2*x-item.width/2),round(128-2*y-item.height/2)))
    else:
        result=part(key)
    art.sheets.pop(stem)
    assert result.getbbox(),key
    result=result.crop(result.getbbox())
    return resize(result,(24 if family in ('ship','bird','jetpack') else 20)/max(result.size))


def garage(art,elf,out):
    palette=list(colors(elf))
    array(out,'const uint32_t paint[Paints]', [f'0x{x:06x}' for x in palette])
    anim={}
    for form in ('robot','spider'):
        full=form.capitalize()
        desc=plistlib.loads(art.apk.read('assets/'+full+'_AnimDesc.plist').strip())
        parts=desc['animationContainer'][full+'_idle_001.png']
        anim[form]=sorted(parts.values(),key=lambda part:int(part['zValue']))
    images=[]
    counts=[]
    names=['player','ship','player_ball','bird','dart','robot','spider','swing','jetpack']
    for family in names:
        ids=sorted(int(m[1]) for n in art.apk.namelist()
                   if (m:=re.fullmatch(r'assets/icons/'+family+r'_(\d+)-hd.plist',n)))
        if ids[0]==0: ids=ids[1:]+[0]   # Keep original ID 1 in the first position.
        counts.append(len(ids))
        for idx in ids:
            images.append(mask(art,f'{family}_{idx:02d}',anim))
        print(f'{family}: {counts[-1]}')
    assert len(images)==1207
    for tag,n in [('player_special',7),('explosionIcon',20)]:
        counts.append(n)
        for i in range(1,n+1):
            img=art.frame(f'{tag}_{i:02d}')
            images.append(img.resize((18,18),R))
    array(out,'const uint16_t sizes[Categories]',counts)
    array(out,'const uint16_t starts[Categories]',[sum(counts[:i]) for i in range(len(counts))])
    for effect in range(1,20):
        stem=f'PlayerExplosion_{effect:02d}'
        frames=sorted(add_sheet(art,stem))
        # Six phases per animation keep the memory footprint independent of frame count.
        for i in range(6):
            img=art.frame(frames[round(i*(len(frames)-1)/6)])
            img=tint(img,(0,255,0))
            images.append(resize(img,23/max(img.size)))
        art.sheets.pop(stem)
    # Global 8-bit index per pixel; the firmware tints masks in RAM when drawing.
    raw=bytearray()
    records=[]
    for img in images:
        records.append('{%d,%d,%d}'%(len(raw)//4,img.width,img.height))
        raw.extend(img.tobytes())
    length=len(raw)//4
    raw+=bytes((-len(raw))%2048)
    combined=Image.frombytes('RGBA',(512,len(raw)//2048),bytes(raw))
    indexed=combined.quantize(colors=256,method=Image.Quantize.FASTOCTREE,dither=Image.Dither.NONE)
    pal=bytes(indexed.getpalette('RGBA'))
    assert len(pal)==1024
    array(out,'const uint32_t masks[256]',[f'0x{v:08x}' for v in struct.unpack('>256I',pal)])
    data=indexed.tobytes()[:length]
    check=0
    for byte in data: check=(check*31+byte)&0xffffffff
    SD.mkdir(parents=True,exist_ok=True)
    (SD/'ICONS.DAT').write_bytes(data)
    out.write('#ifdef GD_SD_GARAGE\n')
    out.write(f'constexpr uint32_t catalogSize={length},catalogCheck={check}u;\n#else\n')
    array(out,'const uint8_t pixels[]',data,48)
    out.write('#endif\n')
    array(out,'const Picture pictures[]',records[:sum(counts)],6)
    array(out,'const Picture bursts[19][6]',
          ['{'+','.join(records[k:k+6])+'}' for k in range(sum(counts),len(records),6)],1)
    print('Packed garage:',length,'bytes, palette:',len(palette),'colors')


def interface(art,out):
    def pack(tag,im):
        values=[(a>>4)<<12|(r>>4)<<8|(g>>4)<<4|(b>>4) if a>=14 else 0
                for r,g,b,a in im.get_flattened_data()]
        array(out,'static const uint16_t img_'+tag+'[]',values)
        return f'{{img_{tag},{im.width},{im.height}}}'
    def sprite(tag,im):
        decl=pack(tag,im)
        out.write(f'const Sprite {tag} = {decl};\n')
    def group(tag,images):
        array(out,'const Sprite '+tag+'[]',[pack(tag+str(i),v) for i,v in enumerate(images)],4)
    def fit(key,width,height=0):
        image=art.frame(key)
        scaled=image.resize((width,height),R) if height else resize(image,width/image.width)
        # Restore contrast in the small tab pictograms and the labels inside the 34px buttons.
        if 'Btn' in key or key=='GJ_logo':
            alpha=scaled.getchannel('A')
            scaled=scaled.filter(ImageFilter.UnsharpMask(radius=.8,percent=100,threshold=4))
            scaled.putalpha(alpha)
        return scaled

    group('mainIcons',[fit('GJ_'+key,w) for key,w in [
        ('garageBtn',28),('playBtn',44),('creatorBtn',28),('dailyRewardBtn',20),
        ('achBtn',21),('optionsBtn',21),('statsBtn',21),('ngBtn',21),('newsBtn',27),('closeBtn',14)]])
    group('social',[fit(f'gj_{key}Icon',10) for key in ['fb','tw','yt','twitch','discord']]+
          [fit('robtoplogo_small.png',34)])
    group('tiles',[fit('GJ_'+name+'Btn',34) for name in (
        'create','saved','highscore','challenge','versus','map','daily','weekly','event','gauntlets',
        'featured','lists','paths','mapPacks','search')])
    group('tabs',[fit('gj_'+k+'Btn_'+state,13) for k in [
        'icon','ship','ball','bird','dart','robot','spider','swing','jetpack','streak','explosion']
        for state in ('off','on')])
    group('resources',[fit(t,8) for t in [
        'star_small01','moon_small01','secretCoinUI','usercoin_small01','currencyOrbIcon','diamond_small01','GJ_bigDiamond']])
    group('fire',[fit(f'shipfireIcon_{i:02d}',14) for i in range(1,7)])
    flames=[fit('shipfireIcon_01',8)]*6
    for i in range(2,7):
        frames=sorted(n[7:-4] for n in art.apk.namelist() if re.fullmatch(f'assets/shipfire{i:02d}_...\\.png',n))
        for j in range(6):
            img=art.png(frames[j*len(frames)//6])
            flames.append(resize(img,12/max(img.size)))
    group('flames',flames)
    group('streaks',[art.png(f'streak_{i:02d}_001').resize((9,42),R) for i in range(1,8)])
    group('panelArt',[art.png(f'GJ_square0{i}').resize((32,32),R) for i in (1,2)])
    for tag,key,w,h in [
        ('profileBtn','GJ_profileButton',16,0),('moreGames','GJ_moreGamesBtn',26,0),
        ('info','GJ_infoBtn',13,0),('selectIcon','GJ_select',17,17),('tabLine','GJ_topBar',126,10),
        ('nextPage','GJ_arrow_02',11,0),('side','GJ_table_side',5,24),
        ('back','GJ_arrow_03',14,0),('corner','GJ_sideArt',25,0),('door','secretDoorBtn2_open',16,0),
        ('unlocked','GJ_lock_open',10,0),('shop','shopRope',25,0),('brush','GJ_paintBtn',15,0),
        ('drops','GJ_shardsBtn',14,0),('navOn','gj_navDotBtn_on',6,0),('navOff','gj_navDotBtn_off',6,0),
        ('top','GJ_table_top',176,17),('foot','GJ_table_bottom',176,14),
        ('button','GJ_longBtn01',64,15),('smallButton','GJ_longBtn01',45,15),
        ('checkYes','GJ_checkOn',11,0),('checkNo','GJ_checkOff',11,0),('cog','GJ_sSettingsIcon',12,0),
        ('chain','chain_01',5,17),('tinyLogo','GJ_logo',178,20),('flare','achievementGlow',16,0)]:
        sprite(tag,fit(key,w,h))
    sprite('slider',art.png('sliderthumb').resize((12,12),R))
    for tag,title,h in [('settings','Settings',11),('music','Music',8),('sfx','SFX',8),
                        ('menu','Menu',7),('normal','Normal Mode',9),('practiceMode','Practice Mode',9),
                        ('garageTitle','Garage',10),('profileTitle','Profile',10),('editorTitle','Create',10)]:
        sprite(tag,art.label(title,h))
    group('normalText',[art.label(t,10,148) for t in ['My Level','Stats','Achievements','Colors','Options',
                                                    'Graphics','Help','Songs','How to Play','Scores']])
    art.set_font('goldFont')
    group('settingsText',[art.label(t,9,57 if i<4 else 39)
                         for i,t in enumerate(['Account','How to Play','Options','Graphics','Rate','Songs','Help'])])
    group('letter',[art.label(t,10) for t in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'])
    group('titles',[art.label(t,9) for t in ['Cube','Ship','Ball','UFO','Wave','Robot','Spider','Swing',
                                              'Jetpack','Trail','Explosion']])


def export(apk,elf,destination):
    art=Assets(apk)
    with (destination/'interface.inc').open('w',encoding='ascii') as out:
        interface(art,out)
    with (destination/'garage.inc').open('w',encoding='ascii') as out:
        garage(art,elf,out)


if __name__=='__main__':
    path=Path(sys.argv[1])
    if hashlib.sha256(path.read_bytes()).hexdigest()!=SHA: raise ValueError('Expected the supplied 2.2.145 APK')
    with zipfile.ZipFile(path) as apk:
        export(apk,ELFFile(io.BytesIO(apk.read('lib/arm64-v8a/libcocos2dcpp.so'))),GEN)
