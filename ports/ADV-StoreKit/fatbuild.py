from pathlib import Path
import shutil

def prepare(root,work,tmp,game,folder=None):
    kit=Path(__file__).parent
    for n in ('ff.c','ff.h','diskio.h'):
        shutil.copyfile(tmp/'gd-sdk/esp-idf-v5.5.4/components/fatfs/src'/n,work/n)
    for n in ('ffconf.h','disk.inc'):
        shutil.copyfile(kit/n,work/n)
    assets=sorted(p for p in (root/'BinDeck/Games'/(folder or game)).iterdir() if p.suffix.lower()=='.bin')
    assert len(assets)=={'GRANNY':26,'PVZ':4,'UCN':4,'FNAF':3,'FNAF3':3,'TERRARIA':4,'STARDEW':5,'LONGDRIV':9,'FFPS':3}[game]
    profiles={'TERRARIA':['WORLD1.SAV','WORLD2.SAV','WORLD3.SAV'],
              'STARDEW':['STATE.SAV','CHAPTER.SAV'],'LONGDRIV':['STATE.SAV'],'FFPS':['STATE.SAV']}
    shutil.copyfile(kit/('multi.h' if game in profiles else 'profile.h'),work/'profile.h')
    with (work/'required.h').open('w',encoding='ascii') as f:
        f.write(f'#pragma once\n#define {game}_STORE 1\n')
        if game in profiles:
            f.write(f'#define BANK_FOLDER "{game}"\n#define SAVE_ROOT "/GAMES/{folder}"\n')
            if game in ('LONGDRIV','FFPS'):
                f.write(f'#define SAVE_TAG "GOLD-{folder}-SAVE01"\n')
            f.write('static const char* const saves[]={'+','.join(f'"{p}"' for p in profiles[game])+'};\n')
            f.write('static const char* const banks[]={'+','.join(f'"{p.name.upper()}"' for p in assets)+'};\n')
        f.write('static const struct { const char* path; unsigned bytes; } requiredFiles[]={\n')
        for p in assets:f.write(f'{{"/GAMES/{game}/{p.name.upper()}",{p.stat().st_size}}},\n')
        f.write('};\n')
