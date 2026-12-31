import runpy
from pathlib import Path
root=Path(__file__).resolve().parent
runpy.run_path(str(root.parent/'GoldDeck/build.py'),
               init_globals=dict(app_root=root,app_id='GRN',app_stem='GRANNY',
                                 shared_includes=[root.parent/'SideEffects/lcd.inc']))
