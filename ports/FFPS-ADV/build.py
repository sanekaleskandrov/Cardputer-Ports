from pathlib import Path
import runpy
root=Path(__file__).resolve().parent
runpy.run_path(str(root.parent/'GoldDeck/build.py'),init_globals=dict(app_root=root,app_id='PIZ',app_stem='FFPS',
    shared_includes=[root.parent/'SideEffects/lcd.inc']))
