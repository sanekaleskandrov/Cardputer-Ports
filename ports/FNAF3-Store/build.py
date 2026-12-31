"""Use the existing FN3 game with the store's FAT32 first-launch runtime."""
from pathlib import Path
import runpy

root=Path(__file__).resolve().parent
base=root.parent
runpy.run_path(str(base/'UCN-Store/build.py'),init_globals=dict(
    app_root=base/'FNAF3-ADV',app_id='FN3',app_stem='FNAF3',output_root=root,
    shared_includes=[base/'SideEffects/lcd.inc',base/'UCN-ADV/media.inc']))
