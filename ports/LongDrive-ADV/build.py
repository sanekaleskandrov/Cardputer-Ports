import runpy
from pathlib import Path
root=Path(__file__).resolve().parent
runpy.run_path(str(root.parent/'GoldDeck/build.py'),init_globals=dict(
    app_root=root,app_id='TLD',app_stem='LONGDRIV',shared_includes=[root.parent/'SideEffects/lcd.inc'],
    platform_tail='\n#include "storage.inc"\n'))
