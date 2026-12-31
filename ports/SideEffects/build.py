"""Use the same ESP32-S3 standalone board support as GoldDeck."""
import runpy
from pathlib import Path

root=Path(__file__).resolve().parent
runpy.run_path(str(root.parent/'GoldDeck/build.py'),
               init_globals=dict(app_root=root,app_id='SFX',app_stem='SIDEFX'))
