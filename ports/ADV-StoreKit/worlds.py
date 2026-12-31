"""Build a standalone store variant without rewriting the original release."""
from pathlib import Path
import runpy,sys

root=Path(__file__).resolve().parents[1]
game=sys.argv[1]
folder={'Terraria':'TER','Stardew':'SDV','LongDrive':'TLD'}[game]
stem='LONGDRIV' if folder=='TLD' else game.upper()
if game in ('Terraria','LongDrive'):
    tail='\n#include "storage.inc"\n'
else:
    platform=(root/'GoldDeck/board/platform.cpp').read_text('utf8')
    writer=platform[platform.index('bool storeSector('):platform.index('void flushDisplay(')]
    tail='\n'+writer.replace('storeSector','storeStory').replace('state.sav','chapter.sav').replace(
        'GAME_ID','SDV').replace('SAVE01','BOOK01')
dest=root/(game+'-Store')
dest.mkdir(exist_ok=True)
runpy.run_path(str(root/'UCN-Store/build.py'),init_globals=dict(
    app_root=root/(game+'-ADV'),app_id=folder,app_stem=stem,output_root=dest,
    shared_includes=[root/'SideEffects/lcd.inc'],platform_tail=tail))
