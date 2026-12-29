"""Build DeckDuo's live catalogue from RAM games and their PNG artwork."""
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageOps
from pack import digest, manifest, verify
from mirror import parse_manifest

ROOT = Path(__file__).resolve().parent / 'v2'
RESERVED = {'DECKDUO','BINDECK','BD-EN','BRUCE','GD-ADV','GD-SD','GD-EXT',
            'GDADV','FIRMWARE','SA2','VC','P1','B3','ART','CON','AUX','PRN','NUL'}
HEADER = struct.Struct('<4s29s20s40sB2x')
GOLD = {'CS16': ('CS1', 25), 'HALFLIFE': ('HL1', 61)}
NATIVE_LIMIT = 128 * 1024**2
OFFICIAL_LIMIT = 2_000_000_000  # DeckDuo's decimal catalogue parser


def large_files(root, stem, previous, app, parts, data):
    """V format: existing clients fetch ID.BIN, ID.TXT and ID/NAME at v2/."""
    directory = root/stem
    index = root/(stem+'.TXT')
    binary = root/(stem+'.BIN')
    if stem in GOLD or stem in {'LIVE','GAMES','INDEX','PLUS','ADV','NATIVE','SOURCES','FORKS','GITHUB','LOCAL'}:
        raise ValueError(f'{stem}: reserved large-package path')
    if any(p.is_symlink() for p in (binary,index,directory)):
        raise ValueError(f'{stem}: unsafe output path')
    prior = {}
    if previous and previous[10]=='V':
        prior[binary] = previous[4]
        prior[index] = previous[7]
        if index.exists() and digest(index.read_bytes())==previous[7]:
            for entry in parse_manifest(index.read_text('ascii')):
                prior[directory/entry['name']] = entry['sha256']
    targets = {binary:app, index:parts, **{directory/name:path for name,path in data.items()}}
    # Refuse collisions with manually maintained files, including old asset banks.
    for path,source in targets.items():
        if path.is_symlink():
            raise ValueError(f'Unsafe output: {path}')
        if path.exists():
            current = digest(path.read_bytes())
            expected = digest(source.read_bytes() if isinstance(source,Path) else source)
            if current==expected:
                targets[path] = None  # already present, still eligible for staging
                continue
            if current!=prior.get(path):
                raise ValueError(f'Refusing to overwrite unmanaged file: {path}')
    return targets


def gold_data(stem, parts):
    folder, maps = GOLD[stem]
    names = {f'MAP{i}.BIN' for i in range(maps)}
    names.update(('ACTORS.BIN', 'AUDIO.BIN', 'GUNS.BIN', 'HUD.BIN', 'PROPS.BIN', 'TITLE.BIN'))
    records = parse_manifest(parts.decode('ascii'))
    seed = b''.join(bytes(496)+f'GOLD-{folder}-SAVE01'.encode()+bytes([i]) for i in range(2))
    expected_save = dict(name='STATE.SAV', size=len(seed), sha256=digest(seed), mode='S')
    if ({p['name'] for p in records if p['mode']=='L' and p['size']<=64*1024**2} != names
            or len(records)!=len(names)+1 or expected_save not in records):
        raise ValueError(f'{stem}: invalid GoldDeck manifest')
    total = sum(p['size'] for p in records)
    if total>256*1024**2 or len(parts)>8192:
        raise ValueError(f'{stem}: GoldDeck data exceeds the store limit')
    return folder,total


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


def build(root=ROOT, *, stage=False):
    output = root/'live'
    output.mkdir(exist_ok=True)
    old, old_gold = {}, {}
    for filename, previous_rows in [('catalog.txt',old),('catalog-data.txt',old_gold)]:
        if not (output/filename).exists():
            continue
        for line in (output/filename).read_text('ascii').splitlines()[1:]:
            cols = line.split('|')
            previous_rows[cols[0]] = cols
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
    large = {}
    gold_rows = {}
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
        legacy = stem in rows
        if legacy:
            if (folder/'game.bin').exists() or (folder/'data').exists():
                raise ValueError(f'{stem} already has a legacy package')
        else:
            app = (folder/'game.bin').read_bytes()
            verify(app)
            data = {p.name:p for p in (folder/'data').glob('*')}
            total = sum(p.stat().st_size for p in data.values())
            if total>OFFICIAL_LIMIT:
                raise ValueError(f'{stem} exceeds {OFFICIAL_LIMIT} bytes of data')
            parts = manifest(data)
            if parts:
                generated[stem+'.TXT'] = parts
            pack = digest(parts) if parts else '-'
            previous = old.get(stem)
            layout = 'N'
            if total>NATIVE_LIMIT or (previous and previous[10]=='V' and total):
                large.update(large_files(root,stem,previous,app,parts,data))
                layout = 'V'
            changed = previous and (previous[4]!=digest(app) or previous[7]!=pack)
            minimum = int(previous[2])+int(changed) if previous else 1
            revision = meta.get('revision',minimum)
            if type(revision) is not int or not minimum<=revision<=99999999:
                raise ValueError(f'{stem}: revision must be at least {minimum}')
            prior = (previous[4] if changed else previous[8]) if previous else meta.get('previous','-')
            if prior!='-' and (not isinstance(prior,str) or not re.fullmatch('[a-f0-9]{64}',prior)):
                raise ValueError(f'{stem}: invalid previous image SHA-256')
            rows[stem] = [stem,stem,str(revision),str(len(app)),digest(app),stem if parts else '-',
                          str(total),pack,prior,'-',layout]
        row = rows[stem]
        title = meta.get('title',row[1])
        art = artwork(folder,meta,title)
        if len(row)==10:
            row.append('V')
        elif re.fullmatch('[A-Z0-9 ./-]{1,28}',title.upper()):
            row[1] = title.upper()
        row.append(digest(art))
        generated[stem+'.ART'] = art
        if not legacy:
            sd = meta.get('sd','')
            if sd and not re.fullmatch('[A-Z0-9_-]{1,8}',sd):
                raise ValueError(f'{stem}: invalid local data folder')
            shots = [i for i in range(1,4) if (folder/f'{i}.png').is_file()]
            web_games.append(dict(id=stem,title=title,sd=sd,shots=shots,
                                  cover=(folder/'cover.png').is_file(),sha=row[11]))
            mirror_list = folder/'mirror.txt'
            if stem in GOLD and mirror_list.is_file():
                parts = mirror_list.read_bytes()
                target,total = gold_data(stem,parts)
                pack = digest(parts)
                previous = old_gold.get(stem,old.get(stem,row))
                changed = (previous[4],previous[7])!=(row[4],pack)
                revision = max(int(row[2]),int(previous[2])+int(changed))
                prior = previous[4] if previous[4]!=row[4] else previous[8]
                gold_row = row.copy()
                gold_row[2] = str(revision)
                gold_row[5:9] = [target,str(total),pack,prior]
                gold_rows[stem] = gold_row
                generated[stem+'.TXT'] = parts
    for row in rows.values():
        if len(row)==10:
            row.extend(['V','-'])
    if not 1<=len(rows)<=100:
        raise ValueError('Expected 1–100 games')
    generated['catalog.txt'] = ('DECK3\n'+''.join('|'.join(row)+'\n' for row in rows.values())).encode('ascii')
    generated['catalog-data.txt'] = ('DECK3\n'+''.join(
        '|'.join(gold_rows.get(stem,row))+'\n' for stem,row in rows.items())).encode('ascii')
    generated['games.json'] = (json.dumps(web_games,ensure_ascii=False,indent=2)+'\n').encode('utf8')
    for path,source in large.items():
        if source is None:
            continue
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(source.read_bytes() if isinstance(source,Path) else source)
    for name,data in generated.items():
        if (output/name).is_symlink():
            raise ValueError(name)
        (output/name).write_bytes(data)
    if stage:
        # Stage only the exact validated outputs. Root-level BINs are ignored by default.
        paths = [*(output/name for name in generated), *large]
        subprocess.run(['git','add','-f','--',*(str(p.relative_to(root)) for p in paths)],
                       cwd=root,check=True)
    return rows


if __name__=='__main__':
    print('Published games:',', '.join(build(stage='--stage' in sys.argv)))
