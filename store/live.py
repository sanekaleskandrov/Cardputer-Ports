"""Build DeckDuo's live catalogue from RAM games and their PNG artwork."""
import json
import re
import struct
from pathlib import Path

from PIL import Image, ImageOps
from pack import digest, manifest, verify

ROOT = Path(__file__).resolve().parent / 'v2'
RESERVED = {'DECKDUO','BINDECK','BD-EN','BRUCE','GD-ADV','GD-SD','GD-EXT',
            'GDADV','FIRMWARE','SA2','VC','P1','B3','ART','CON','AUX','PRN','NUL'}
HEADER = struct.Struct('<4s29s20s40sB2x')


def field(value, limit):
    if not isinstance(value, str) or not re.fullmatch(r'[ -~А-Яа-яЁё]+', value) or '|' in value:
        raise ValueError(f'Unsupported text: {value!r}')
    encoded = value.encode('utf8')
    if len(encoded) >= limit:
        raise ValueError(f'{value!r} must fit in {limit-1} UTF-8 bytes')
    return encoded


def rgb565(image):
    return b''.join(struct.pack('<H', ((r & 248)<<8) | ((g & 252)<<3) | (b>>3))
                    for r,g,b in image.convert('RGB').getdata())


def picture(path, size):
    with Image.open(path, formats=['PNG']) as im:
        if im.width*im.height > 16777216:
            raise ValueError(f'Oversized PNG: {path}')
        return ImageOps.fit(im.convert('RGB'),size,Image.Resampling.LANCZOS)


def indexed(im):
    pic = im.quantize(256, dither=Image.Dither.NONE)
    palette = Image.frombytes('RGB',(256,1),bytes(pic.getpalette()).ljust(768,b'\0'))
    return rgb565(palette) + pic.tobytes()


def artwork(folder, meta, title):
    shots = [picture(folder/f'{i}.png',(240,135)) for i in range(1,4)
             if (folder/f'{i}.png').is_file()]
    background = (picture(folder/'cover.png',(240,135)) if (folder/'cover.png').exists()
                  else shots[0] if shots else Image.new('RGB',(240,135),'#123244'))
    icon = (picture(folder/'icon.png',(36,36)) if (folder/'icon.png').exists()
            else ImageOps.fit(background,(36,36)))
    genre = meta.get('genre','RAM')
    header = HEADER.pack(b'DDA1',field(title,29),field(genre,20),
                         field(meta.get('genre_ru',genre),40),len(shots))
    frames = shots + [background]*(3-len(shots))
    thumbs = b''.join(rgb565(im.resize((72,41),Image.Resampling.LANCZOS)) for im in frames)
    result = header + rgb565(icon) + thumbs + b''.join(map(indexed,[background,*frames]))
    assert len(result)==152048
    return result


def build(root=ROOT):
    output = root/'live'
    output.mkdir(exist_ok=True)
    old = {}
    if (output/'catalog.txt').exists():
        for line in (output/'catalog.txt').read_text('ascii').splitlines()[1:]:
            cols = line.split('|')
            old[cols[0]] = cols
    rows = {}
    for source in ('index.txt','adv.txt','plus.txt'):
        for line in (root/source).read_text('ascii').splitlines():
            if line=='DECK2' or line.startswith('GD-EXT|'):
                continue
            row = line.split('|')
            if len(row)!=10 or row[0] in rows or not re.fullmatch('[A-Z0-9_-]{1,8}',row[0]):
                raise ValueError(f'Invalid legacy row: {line}')
            rows[row[0]] = row
    generated = {}
    web_games = []
    for folder in sorted((root/'games').iterdir()):
        if not folder.is_dir():
            continue
        stem = folder.name
        if not re.fullmatch('[A-Z0-9][A-Z0-9_-]{0,7}',stem) or stem in RESERVED or re.fullmatch(r'C[A-Z0-9_-]{7}|(?:COM|LPT)[1-9]',stem):
            raise ValueError(f'Invalid or reserved game ID: {stem}')
        if folder.is_symlink() or any(p.is_symlink() for p in folder.rglob('*')):
            raise ValueError(f'Symlink in {stem}')
        config = folder/'game.json'
        meta = json.loads(config.read_text('utf8')) if config.exists() else {}
        if stem in rows:
            if (folder/'game.bin').exists() or (folder/'data').exists():
                raise ValueError(f'{stem} already has a legacy package')
        else:
            app = (folder/'game.bin').read_bytes()
            verify(app)
            data = {p.name:p.read_bytes() for p in (folder/'data').glob('*')}
            total = sum(map(len,data.values()))
            if total>128*1024**2:
                raise ValueError(f'{stem} exceeds 128 MiB of data')
            parts = manifest(data)
            if parts:
                generated[stem+'.TXT'] = parts
            pack = digest(parts) if parts else '-'
            previous = old.get(stem)
            changed = previous and (previous[4]!=digest(app) or previous[7]!=pack)
            minimum = int(previous[2])+int(changed) if previous else 1
            revision = meta.get('revision',minimum)
            if type(revision) is not int or not minimum<=revision<=99999999:
                raise ValueError(f'{stem}: revision must be at least {minimum}')
            prior = (previous[4] if changed else previous[8]) if previous else '-'
            rows[stem] = [stem,stem,str(revision),str(len(app)),digest(app),stem if parts else '-',
                          str(total),pack,prior,'-','N']
        row = rows[stem]
        title = meta.get('title',row[1])
        art = artwork(folder,meta,title)
        if len(row)==10:
            row.append('V')
        elif re.fullmatch('[A-Z0-9 ./-]{1,28}',title.upper()):
            row[1] = title.upper()
        row.append(digest(art))
        generated[stem+'.ART'] = art
        if row[10]=='N':
            sd = meta.get('sd','')
            if sd and not re.fullmatch('[A-Z0-9_-]{1,8}',sd):
                raise ValueError(f'{stem}: invalid local data folder')
            shots = [i for i in range(1,4) if (folder/f'{i}.png').is_file()]
            web_games.append(dict(id=stem,title=title,sd=sd,shots=shots,
                                  cover=(folder/'cover.png').is_file(),sha=row[11]))
    for row in rows.values():
        if len(row)==10:
            row.extend(['V','-'])
    if not 1<=len(rows)<=100:
        raise ValueError('Expected 1–100 games')
    generated['catalog.txt'] = ('DECK3\n'+''.join('|'.join(row)+'\n' for row in rows.values())).encode('ascii')
    generated['games.json'] = (json.dumps(web_games,ensure_ascii=False,indent=2)+'\n').encode('utf8')
    for name,data in generated.items():
        if (output/name).is_symlink():
            raise ValueError(name)
        (output/name).write_bytes(data)
    return rows


if __name__=='__main__':
    print('Published games:',', '.join(build()))
