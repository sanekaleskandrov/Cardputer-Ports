import os,subprocess
from pathlib import Path
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'commute-store-build'
zig=tmp/'cru-zig/ziglang/zig.exe'
for n in ('ffconf.h','trip_file.h'):
    assert (root/n).read_bytes()==(work/n).read_bytes()
subprocess.run([zig,'cc','-DSTORE_DISK_TEST','-c','ff.c','-o','ff-test.obj'],cwd=work,check=True)
subprocess.run([zig,'c++','-DSTORE_DISK_TEST','-std=c++17','-I.',str(root/'test_disk.cpp'),
                'ff-test.obj','-o','disk-test.exe'],cwd=work,check=True)
subprocess.run([work/'disk-test.exe',root/'BinDeck/Games/COMMUTE/TRIPS.SAV'],cwd=work,check=True)
