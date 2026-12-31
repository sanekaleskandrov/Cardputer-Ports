import os,subprocess
from pathlib import Path
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=Path('D:/DeckDuo-Web9-Work/pgs-s3')
zig=tmp/'cru-zig/ziglang/zig.exe'
for n in ('ffconf.h','profile.h'):
    assert (root/n).read_bytes()==(work/n).read_bytes()
subprocess.run([zig,'cc','-DSTORE_DISK_TEST','-c','ff.c','-o','ff-test.obj'],cwd=work,check=True)
subprocess.run([zig,'c++','-O2','-UNDEBUG','-DSTORE_DISK_TEST','-std=c++17','-I.',str(root/'test_disk.cpp'),
                'ff-test.obj','-o','disk-test.exe'],cwd=work,check=True)
(work/'reference.sav').write_bytes((root.parent/'PukeyGoddess/BinDeck/Games/PGS/state.sav').read_bytes())
subprocess.run([work/'disk-test.exe','reference.sav'],cwd=work,check=True)
