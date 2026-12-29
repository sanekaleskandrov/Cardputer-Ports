"""Regenerate the Cardputer data from the attached, unmodified APK. Never run its code."""
import argparse
from pathlib import Path
import hashlib
import io
import plistlib
import re
import zipfile

import miniaudio
from PIL import Image, ImageChops
from elftools.elf.elffile import ELFFile
from inspect_game import classic_frames, level, normal_motion

ROOT = Path(__file__).resolve().parents[1]
GEN = ROOT / 'main' / 'generated'
SD = ROOT / 'SD' / 'GDADV'
SHA = '38aaddee19729e64f49b30e2c5fb7ce2846bd00b941f1acc79886372e262524b'
NAMES = ['Stereo Madness', 'Back On Track', 'Polargeist', 'Dry Out', 'Base After Base',
         "Can't Let Go", 'Jumper', 'Time Machine', 'Cycles', 'xStep']
DIFFICULTY = [1, 1, 2, 2, 3, 3, 4, 4, 4, 5]
STARS = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
R = Image.Resampling.LANCZOS


def array(out, what, items, cols=24):
    out.write(what + ' = {\n')
    for i in range(0, len(items), cols):
        out.write('  ' + ','.join(map(str, items[i:i+cols])) + ',\n')
    out.write('};\n')


def rgb(r, g, b):
    return int(r) << 16 | int(g) << 8 | int(b)


def world(apk, elf):
    ids, total = set(), 0
    with (GEN/'world.inc').open('w', encoding='ascii') as out:
        j, g, dx = normal_motion(elf)
        out.write(f'const float jumpSpeed={j}f, gravity={g}f, baseSpeed={dx}f;\n')
        levels = []
        for i, title in enumerate(NAMES, 1):
            header, raw = level(apk, i)
            items, colors = [], [[], []]
            for idx, channel in enumerate(colors):
                fields = header[f'kS{idx+29}'].split('_')
                channel.append((0, 0, rgb(fields[1], fields[3], fields[5])))
            for ob in raw:
                obj = int(ob['1'])
                x, y = round(float(ob['2'])), round(float(ob['3']))
                if obj in (29, 30):
                    ticks = round(float(ob.get('10', 0))*240)
                    colors[obj-29].append((x, ticks, rgb(*(ob.get(str(k), 255) for k in (7,8,9)))))
                    continue
                # Entry effects / ghost trail switches are visual editor triggers.
                if 22 <= obj <= 28 or obj in (32, 33, 58, 59):
                    continue
                flags = round(float(ob.get('6', '0')) / 90) % 4
                flags |= 4 * int(ob.get('4', 0)) + 8 * int(ob.get('5', 0))
                if obj == 142:
                    flags |= 16 * (int(ob['12'])-1)
                assert 0 < obj <= 142 and -32768 <= y <= 32767 and 0 <= x < 32768
                items.append((x, y, obj, flags))
                ids.add(obj)
            items.sort(key=lambda t: t[0])
            assert sorted(o[3] >> 4 for o in items if o[2] == 142) == [0, 1, 2]
            array(out, f'static const Object objects{i}[]',
                  ['{%d,%d,%d,%d}' % o for o in items], 6)
            for channel, label in zip(colors, ['sky','ground']):
                array(out, f'static const Tint {label}{i}[]',
                      ['{%d,%d,0x%06x}' % o for o in sorted(channel)], 5)
            finish = max(round(float(o['2'])) for o in raw) + 115
            levels.append(f'{{"{title}",objects{i},sky{i},ground{i},{len(items)},'
                          f'{len(colors[0])},{len(colors[1])},{finish},{DIFFICULTY[i-1]},{STARS[i-1]}}}')
            total += len(items)
            print(f'{title:17s} {len(items):4d} objects, finish {finish}, {(finish-15)/(dx*54):.2f}s')
        array(out, 'const Level levels[Count]', levels, 1)
    print('Total:', total, 'records,', len(ids), 'sprite IDs')
    return ids


class Assets:
    def __init__(self, apk):
        self.apk = apk
        self.frames = {}
        self.sheets = {}
        for name in ['GJ_LaunchSheet', 'GJ_GameSheet', 'GJ_GameSheet02', 'GJ_GameSheet03', 'GJ_GameSheet04',
                     'icons/ship_01', 'icons/player_ball_01'] + [f'icons/player_{i:02d}' for i in range(1,7)]:
            data = plistlib.loads(apk.read('assets/'+name+'-hd.plist'))
            for key, frame in data['frames'].items():
                self.frames[key] = (name, frame)
        self.set_font('bigFont')

    def set_font(self, font):
        self.font = self.png(font+'-hd')
        self.glyph = {}
        for line in self.apk.read('assets/'+font+'-hd.fnt').decode().splitlines():
            if line.startswith('char '):
                record = {k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)', line)}
                self.glyph[chr(record['id'])] = record

    def png(self, name):
        return Image.open(io.BytesIO(self.apk.read(f'assets/{name}.png'))).convert('RGBA')

    def frame(self, key):
        name, f = self.frames[key if key.endswith('.png') else key+'_001.png']
        if name not in self.sheets:
            self.sheets[name] = self.png(name+'-hd')
        x,y,w,h = map(int, re.findall(r'\d+', f['textureRect']))
        rotate = f['textureRotated']
        im = self.sheets[name].crop((x, y, x+(h if rotate else w), y+(w if rotate else h)))
        return im.transpose(Image.Transpose.ROTATE_90) if rotate else im

    def label(self, text, height, limit=230):
        layer = Image.new('RGBA', (1200, 130))
        at = 16
        for char in text:
            g = self.glyph[char]
            x,y = g['x'], g['y']
            if g['width']:
                piece = self.font.crop((x,y,x+g['width'],y+g['height']))
                layer.alpha_composite(piece, (at+g['xoffset'], g['yoffset']+16))
            at += g['xadvance']
        layer = layer.crop(layer.getbbox())
        return resize(layer, min(height/layer.height, limit/layer.width))


def resize(image, factor):
    return image.resize((max(1,round(factor*image.width)), max(1,round(factor*image.height))), R)


def tint(image, color):
    return ImageChops.multiply(image, Image.new('RGBA',image.size,(*color,255)))


def art(apk, mappings, ids):
    assets = Assets(apk)
    frame = assets.frame
    colors = [(127,255,0),(255,185,10),(0,241,255),(255,45,138),(174,89,255),(255,235,20)]
    with (GEN/'art.inc').open('w', encoding='ascii') as out:
        def pack(tag, im):
            # Quantize only after compositing and resampling the original HD atlas.
            words = [(a>>4)<<12|(r>>4)<<8|(g>>4)<<4|(b>>4) if a>=14 else 0
                     for r,g,b,a in im.get_flattened_data()]
            array(out, 'static const uint16_t p_'+tag+'[]', words)
            return f'{{p_{tag},{im.width},{im.height}}}'

        def sprite(tag, im):
            out.write(f'const Sprite {tag} = '+pack(tag, im)+';\n')

        def fitted(tag, key, width):
            pic = frame(key)
            sprite(tag, resize(pic, width/pic.width))

        def group(tag, pics):
            array(out, 'const Sprite '+tag+'[]', [pack(tag+str(i), im) if im else '{}'
                                                 for i, im in enumerate(pics)], 4)

        objects = [None]*143
        for i in sorted(ids):
            key = mappings[i]
            im = frame(key)
            if '_front_' in key:
                back = frame(key.replace('_front_', '_back_'))
                portal = Image.new('RGBA', (max(im.width,back.width)+30, max(im.height,back.height)))
                portal.alpha_composite(back, (0,(portal.height-back.height)//2))
                portal.alpha_composite(im, (portal.width-im.width,(portal.height-im.height)//2))
                im = portal
            if i in (18,19,20,21,48,49,50,51,53,54):
                im.putalpha(im.getchannel('A').point(lambda x:x*0.42))
            if i in (69,70,71,72,73,74,75,94):
                panel = Image.new('RGBA',(60,60),(0,4,30,155))
                panel.alpha_composite(im, ((60-im.width)//2,(60-im.height)//2))
                im = panel
            pic = resize(im, 11/60)
            if i in (35,67,140):
                pic = im.resize((11,3), R)
            if i == 9 or i == 61:
                pic = im.resize((11,9), R)
            if i == 40:
                pic = im.resize((11,5), R)
            objects[i] = pic
        group('scenery', objects)
        group('names',[assets.label(name,15,134) for name in NAMES])
        group('faces',[resize(frame(f'difficulty_{i:02d}_btn'),0.4167) for i in range(1,6)])
        group('numbers',[assets.label(c,10) for c in '0123456789%'])

        def icon(key, primary, secondary, width):
            top = tint(frame(key),primary)
            layer = Image.new('RGBA',top.size)
            alt = tint(frame(key+'_2'),secondary)
            layer.alpha_composite(alt, ((layer.width-alt.width)//2,(layer.height-alt.height)//2))
            layer.alpha_composite(top)
            return resize(layer,width/layer.width)

        group('skins',[icon(f'player_{i:02d}',c,colors[(i+1)%6],12) for i,c in enumerate(colors,1)])
        ship = icon('ship_01',colors[0],colors[2],17)
        car = Image.new('RGBA',(19,16))
        car.alpha_composite(icon('player_01',colors[0],colors[2],8),(4,1))
        car.alpha_composite(ship,(1,16-ship.height))
        sprite('rocket',car)
        sprite('ball',icon('player_ball_01',colors[0],colors[2],14))
        for tag,key,w in [
                ('logo','GJ_logo',190), ('play','GJ_playBtn2',34), ('arrow','GJ_arrow_01',13),
                ('star','GJ_bigStar',12), ('emptyCoin','secretCoin_b_01',12),
                ('coin','secretCoinUI',12), ('soundOn','GJ_musicOnBtn',16),
                ('soundOff','GJ_musicOffBtn',16), ('restart','GJ_restartCheckBtn',24),
                ('home','GJ_backBtn',24), ('resume','GJ_playBtn2',24), ('checkpoint','GJ_checkpointBtn',16)]:
            fitted(tag,key,w)
        for tag,label,h in [('attempt','Attempt',10), ('paused','Paused',21),
                            ('complete','Level Complete!',19), ('practice','Practice',15)]:
            sprite(tag,assets.label(label,h,201))
        for tile,src,size in [('skyTile','game_bg_01_001',192),('groundTile','groundSquare_01_001',48)]:
            pic = assets.png(src).convert('L').resize((size,size),R)
            array(out, f'const uint8_t {tile}[]',list(pic.get_flattened_data()))


def audio(apk, music):
    def pcm(name):
        return miniaudio.decode(apk.read('assets/'+name), output_format=miniaudio.SampleFormat.SIGNED16,
                                nchannels=1,sample_rate=16000).samples
    with (GEN/'fx.inc').open('w', encoding='ascii') as out:
        clips = ['{}']
        for key, length in [('explode_11',9100),('gold01',5800),('highscoreGet02',14200),('chestClick',2400)]:
            s = pcm(key+'.ogg')[:length]
            peak = max(map(abs,s)) or 1
            samples = [round(x*118/peak*min(1,(len(s)-i)/400)) for i,x in enumerate(s)]
            array(out, f'static const int8_t fx_{key}[]',samples)
            clips.append(f'{{fx_{key},{len(samples)}}}')
        array(out,'const AudioClip effects[5]',clips)
    if music:
        SD.mkdir(parents=True,exist_ok=True)
        for i,name in enumerate(['menuLoop']+NAMES):
            data = pcm(name.replace(' ','').replace("'",'')+'.mp3')
            (SD/f'{i:02}.PCM').write_bytes(data.tobytes())
            print(f'{i:02}.PCM: {len(data)/16000:.2f} s')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('apk',type=Path)
    parser.add_argument('--no-music',action='store_true')
    args = parser.parse_args()
    if hashlib.sha256(args.apk.read_bytes()).hexdigest() != SHA:
        parser.error('This converter expects the attached Android 2.2.145 ARM64 APK.')
    GEN.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(args.apk) as apk:
        elf = ELFFile(io.BytesIO(apk.read('lib/arm64-v8a/libcocos2dcpp.so')))
        ids = world(apk,elf)
        art(apk,classic_frames(elf),ids)
        import garage
        garage.export(apk,elf,GEN)
        audio(apk, not args.no_music)
