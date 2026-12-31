from pathlib import Path
import runpy
root=Path(__file__).resolve().parent
platform=(root.parent/'GoldDeck/board/platform.cpp').read_text('utf8')
storyStore=platform[platform.index('bool storeSector('):platform.index('void flushDisplay(')]
storyStore=storyStore.replace('storeSector','storeStory').replace('state.sav','chapter.sav').replace('GAME_ID','SDV').replace('SAVE01','BOOK01')
runpy.run_path(str(root.parent/'GoldDeck/build.py'),init_globals=dict(app_root=root,app_id='SDV',app_stem='STARDEW',
    platform_tail='\n'+storyStore,shared_includes=[root.parent/'SideEffects/lcd.inc']))
