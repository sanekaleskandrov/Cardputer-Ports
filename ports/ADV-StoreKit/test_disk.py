import os,subprocess,sys
from pathlib import Path
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
zig=tmp/'cru-zig/ziglang/zig.exe'
for game,save in [('Granny','GRN/state.sav'),('PVZ','PVZ/LAWN.SAV'),('UCN','UCN/state.sav'),('FNAF','FNAF/NIGHT.SAV'),('FNAF3','FN3/state.sav'),('Terraria','TER'),('Stardew','SDV'),('LongDrive','TLD'),('FFPS','PIZ')]:
    if sys.argv[1:] and game not in sys.argv[1:]:continue
    print(game,flush=True)
    work=Path(os.environ.get('DECK_STORE_BUILD',str(tmp/'adv-store')))/(game.lower()[:8]+'-s3')
    multi=game in ('Terraria','Stardew','LongDrive','FFPS')
    assert (root/'ffconf.h').read_bytes()==(work/'ffconf.h').read_bytes()
    assert (root/('multi.h' if multi else 'profile.h')).read_bytes()==(work/'profile.h').read_bytes()
    if multi:
        platform=(work/'platform.cpp').read_text('utf8')
        (work/'test-index.inc').write_text(platform[platform.index('struct Extent'):platform.index('uint32_t cached;')],'utf8')
    subprocess.run([zig,'cc','-DSTORE_DISK_TEST','-c','ff.c','-o','ff-test.obj'],cwd=work,check=True)
    subprocess.run([zig,'c++','-O2','-UNDEBUG','-DSTORE_DISK_TEST','-std=c++17','-I.',str(root/'test_disk.cpp'),
                    'ff-test.obj','-o','disk-test.exe'],cwd=work,check=True)
    ref=root.parent/(game+'-ADV')/'BinDeck/Games'/save
    files=sorted(ref.glob('*.sav')) if multi else [ref]
    for p in files:(work/p.name).write_bytes(p.read_bytes())
    subprocess.run([work/'disk-test.exe',*[p.name for p in files]],cwd=work,check=True)
