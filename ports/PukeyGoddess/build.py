"""Build a standalone three-letter BinDeck game using the shared ADV runtime."""
import runpy
from pathlib import Path
root=Path(__file__).resolve().parent
runpy.run_path(str(root.parent/'GoldDeck/build.py'),
               init_globals=dict(app_root=root,app_id='PGS',app_stem='PUKEY',
                                 shared_includes=[root.parent/'SideEffects/lcd.inc']))
