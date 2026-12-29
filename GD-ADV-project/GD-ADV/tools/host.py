"""Rebuild and test the native game core; optional Windows preview with Zig 0.14.1."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--zig',default='zig',help='Path to zig or zig.exe')
parser.add_argument('--solve',action='store_true',help='Recompute all 30-coin routes')
parser.add_argument('--desktop',action='store_true',help='Build the Windows preview')
parser.add_argument('--compact',action='store_true',help='Also check the microSD icon cache against embedded assets')
args=parser.parse_args()
cc=[args.zig,'c++','-std=c++17','-Wall','-Wextra','-ffp-contract=off','-Imain']
basic=['main/data.cpp','main/physics.cpp']
core=basic+['main/game.cpp','main/menus.cpp','main/draw.cpp','main/media.cpp']

def run(cmd, cwd=root, **kwargs):
    subprocess.run(cmd,check=True,cwd=cwd,**kwargs)

with tempfile.TemporaryDirectory() as work:
    temp=Path(work)
    if args.solve:
        solver=temp/'find-path.exe'
        run(cc+['-O2','tests/solve.cpp',*basic,'-o',solver])
        routes=temp/'routes.inc'
        run([solver,'0','2200',routes],env={**os.environ,'GD_COINS':'7'})
        (root/'main/generated/routes.inc').write_bytes(routes.read_bytes())
    check=temp/'check.exe'
    flags=['-O1','-fsanitize=undefined','-fno-sanitize-recover=all','tests/check.cpp',*core]
    run(cc+flags+['-o',check])
    run([check])
    (temp/'SD/GDADV').mkdir(parents=True)
    run([check,'--test-save-in-sandbox'],cwd=temp)
    if args.compact:
        compact=temp/'sd-check.exe'
        frames={p:p.read_bytes() for p in (root/'tests').glob('*.rgb')}
        run(cc+['-DGD_SD_GARAGE=1',*flags,'-o',compact])
        run([compact,'--test-missing-catalog'],cwd=temp)
        (temp/'SD/GDADV/ICONS.DAT').write_bytes(b'truncated')
        run([compact,'--test-missing-catalog'],cwd=temp)
        run([compact])
        assert all(p.read_bytes()==data for p,data in frames.items())
        print('PASS missing and truncated ICONS.DAT; full/compact captures match')
    run([sys.executable,'tools/preview.py','menu','settings','hub','garage','ships','colors',
         'select','customcube','customship','ball'])
    run([sys.executable,'tools/preview.py','--out','Garage.png','gcube','gship','gball','gufo',
         'gwave','grobot','gspider','gswing','gjet','gtrail','gburst','glow'])
    if args.desktop:
        exe=root/'GD-ADV-preview.exe'
        run(cc+['-O2','tests/desktop.cpp',*core,'-lgdi32','-luser32','-lwinmm',
                '-Wl,--subsystem,windows','-s','-o',exe])
        if (root/'SD/GDADV/01.PCM').exists():
            run([exe,'--check'])
            print('PASS preview --check')
