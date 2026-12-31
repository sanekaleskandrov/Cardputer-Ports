"""Use the original PIZ game with DeckDuo's first-launch save preparation."""
from pathlib import Path
import runpy

root=Path(__file__).resolve().parent
base=root.parent
runpy.run_path(str(base/'UCN-Store/build.py'),init_globals=dict(
    app_root=base/'FFPS-ADV',app_id='PIZ',app_stem='FFPS',output_root=root,
    shared_includes=[base/'SideEffects/lcd.inc']))
