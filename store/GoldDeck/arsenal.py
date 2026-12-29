"""Weapon slot order shared by the animation, sound and rules compilers."""
cs_skins='terror leet arctic guerilla urban gsg9 sas gign'.split()
cs_names='glock18 ak47 usp m4a1 deagle awp mp5 m3 scout p90 aug sg552 galil famas m249 p228 fiveseven elite xm1014 mac10 tmp ump45 sg550 g3sg1 knife hegrenade flashbang smokegrenade'.split()
cs_sounds={'usp':'usp_unsil-1','m4a1':'m4a1_unsil-1','awp':'awp1','elite':'elite_fire',
           'scout':'scout_fire-1','knife':'knife_slash1','smokegrenade':'he_bounce-1'}
hl_names='9mmhandgun crowbar 9mmAR shotgun 357 crossbow rpg gauss egon grenade'.split()
hl_sounds='pl_gun3 cbar_miss1 hks1 sbarrel1 357_shot1 xbow_fire1 rocketfire1 gauss2 egon_run3 g_bounce1'.split()
def sequences(g):
    cs=g=='CS1'
    for m in cs_names if cs else hl_names:
        if not cs:
            yield ('v_'+m,*[(0,3,5),(0,4,1),(1,5,3),(0,1,3),(0,2,3),(0,4,7),(0,3,2),(0,5,7),(0,6,9),(0,3,2)][hl_names.index(m)])
        else:
            idle,fire,reload={'usp':(8,9,13),'m4a1':(7,8,11),'glock18':(0,3,7),'elite':(0,2,14),
                'knife':(0,1,3)}.get(m,(0,3,1) if m in 'ak47 mp5 p90 aug sg552 galil famas mac10 tmp ump45'.split()
                else (0,1,4) if m in 'awp deagle fiveseven p228'.split() else (0,2,1) if m.endswith('grenade') or m=='flashbang' else (0,1,3))
            yield ('v_'+m,idle,fire,reload)
    # Extra slots are animation banks for a secondary attack, never inventory items.
    if cs:
        yield from [('v_usp',0,1,5),('v_m4a1',0,1,4),('v_knife',0,4,3)]
    else:
        yield from [('v_9mmAR',1,2,3),('v_shotgun',0,2,3)]
