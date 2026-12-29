"""Build an ESP-IDF pure-RAM variant from GD-ADV. The original source stays intact."""
import re, shutil, struct, sys, zlib
from pathlib import Path

here = Path(__file__).resolve().parent
source = here.parents[1] / "GD-ADV" / "main"
target = Path(sys.argv[1])
main = target / "main"
sd = here.parent / "SD/GDADV"
for path in (main / "generated", sd):
    path.mkdir(parents=True, exist_ok=True)
shutil.copyfile(here / "sdkconfig.defaults", target / "sdkconfig.defaults")
(target / "CMakeLists.txt").write_text("""cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(GD_RAM)
""")
src = {p.name: p.read_text(encoding="utf-8") for p in source.iterdir() if p.is_file()}
src["CMakeLists.txt"] += """
target_compile_definitions(${COMPONENT_LIB} PRIVATE GD_SD_GARAGE=1 GD_DECK=1)
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=_printf_float,--wrap=_scanf_float")
"""
if sys.argv[2] == "test":
    src["CMakeLists.txt"] += "target_compile_definitions(${COMPONENT_LIB} PRIVATE BINDECK_TEST=1)\n"
src["CMakeLists.txt"] = src["CMakeLists.txt"].replace("fatfs sdmmc)", "fatfs sdmmc hal esp_rom)")

def change(file, old, new):
    if src[file].count(old) != 1:
        raise ValueError(f"{file}: expected one occurrence of {old!r}")
    src[file] = src[file].replace(old, new)

# Index the supplied arrays on the SD card. Store byte offsets, never host pointers.
pack = bytearray(b"GDRA\x01\0\0\0")
def store(data):
    pack.extend(b"\0" * (-len(pack) % 4))
    offset = len(pack)
    pack.extend(data)
    return offset

def externalize(match):
    kind, name, values = match.groups()
    nums = [int(x) for x in re.findall(r"-?\d+", values)]
    data = struct.pack("<" + str(len(nums)) + ("b" if kind == "int8_t" else "H"), *nums)
    return f"static constexpr uint32_t {name}={store(data)};"

for f in ("art", "interface", "fx", "world", "garage", "routes"):
    data = (source / "generated" / (f+".inc")).read_text()
    data = re.sub(r"static const (uint16_t|int8_t) ((?:p_|img_|fx_)\w+)\[\] = \{([^}]*)\};",
                  externalize, data)
    if f == "art":
        # A lossless 4x4 dictionary keeps the scrolling sky in RAM.
        sky = re.search(r"const uint8_t skyTile\[\] = \{([^}]*)\};", data)
        raw = bytes(map(int, re.findall(r"\d+", sky[1])))
        assert len(raw) == 192*192
        index, tiles = [], {}
        for y in range(0, 192, 4):
            for x in range(0, 192, 4):
                tile = b"".join(raw[i:i+4] for i in range(y*192+x, (y+4)*192+x, 192))
                index.append(tiles.setdefault(tile, len(tiles)))
        data = data.replace(sky[0],
            "const uint8_t skyPatterns[]={" + ",".join(map(str, b"".join(tiles))) + "};\n"
            "const uint16_t skyIndex[]={" + ",".join(map(str, index)) + "};")
    if f == "world":
        maps = []
        def world(m):
            objects = re.findall(r"\{(-?\d+),(-?\d+),(\d+),(\d+)\}", m[2])
            assert len(objects) == m[2].count("{") and len(objects) <= 4526
            raw = b"".join(struct.pack("<hhBB", *map(int, obj)) for obj in objects)
            maps.append((store(raw), len(raw), zlib.crc32(raw)))
            return ""
        data = re.sub(r"static const Object objects(\d+)\[\] = \{(.*?)\};", world, data, flags=re.S)
        assert len(maps)==10 and sum(m[1] for m in maps)==25247*6
        data = re.sub(r"\bobjects\d+\b", "nullptr", data)
        data = data.replace("const Level levels[Count]", "Level levels[Count]")
        data += "\nstatic const uint32_t stageFiles[][3]={"+",".join(
            "{%du,%du,%du}" % m for m in maps)+"};\n"
    (main / "generated" / (f+".inc")).write_text(data)
(sd / "RAMDATA.DAT").write_bytes(pack)
print("RAMDATA.DAT",len(pack),"bytes; levels",len(maps),"objects",sum(m[1] for m in maps)//6)
change("data.h","const uint16_t* pixels;", "uint32_t offset;")
change("data.h","const int8_t* samples;", "uint32_t offset;")
change("gallery.h","uint32_t offset; uint16_t w,h;","uint32_t offset:20, w:6, h:6;")
src["gallery.h"]+="\nstatic_assert(sizeof(gd::ui::Picture)==4);\n"
change("data.h","extern const Level levels", "extern Level levels")
change("data.h","extern const uint8_t skyTile[192*192], groundTile[48*48];", """
extern const uint8_t skyPatterns[],groundTile[48*48];
extern const uint16_t skyIndex[];
const uint16_t* spritePixels(const Sprite& s);
bool loadStage(int n);
void menuCache();
bool readEffect(int8_t* buffer, uint32_t offset, int count);
bool assetError();
""")
src["data.cpp"] = (here / "assets.cpp").read_text().replace("PACK_SIZE", str(len(pack))).replace(
    "PACK_CRC", f"0x{zlib.crc32(pack):08x}u")
src["level.h"]=(here.parent/"online/level.h").read_text()
src["community.inc"]=(here/"community.inc").read_text()
src["data.cpp"]='#include "game.h"\n#include "level.h"\n'+src["data.cpp"]+'\nnamespace gd {\n#include "community.inc"\n}\n'
change("game.h","Guide=1<<21","Guide=1<<21, Internet=1<<22, Digit=1<<23")
change("game.h","WorldMap, Vault, Shop };","WorldMap, Vault, Shop, Community, Search, Catalog };")
change("game.h","struct Game {","""struct WebView {
    const char *name,*idField,*error;
    unsigned id,count,skipped;
    int index,total,slot;
    bool confirm,erase;
};
WebView communityView();
struct Game {
    bool onlineMap=false;
    int webTrack=0;
    void showSearch();
    void onlineResult(bool won);
    void showCommunity(Screen origin);
    void resumeDownload();
    void communityKeys(unsigned keys);""")
change("board.cpp","    return b;","""    if (key(22)) b|=Internet;
    for (int i=1;i<=10;i++) if (key(i)) { b|=Digit|(unsigned(i%10)<<24);break; }
    return b;""")
change("menus.cpp","void Game::navigate(unsigned keys) {","""void Game::navigate(unsigned keys) {
    if (screen==Panel && page==News && (keys&(Accept|Jump))) { communityKeys(keys);return; }
    if (screen==Panel && (page==Community || page==Search || page==Catalog)) { communityKeys(keys);return; }
    if ((screen==Main||screen==Select||screen==Hub)&&(keys&Internet)) {showCommunity(screen);return;}""")
change("game.cpp","    if (custom) { custom=false; setScreen(testing?Garage:Editor); testing=false; }",
"""    if (onlineMap) { custom=onlineMap=false;setScreen(Panel);page=Community;menuCache(); }
    else if (custom) { custom=false; setScreen(testing?Garage:Editor); testing=false; }""")
change("game.cpp","player.mode=Mode(profile.body);","player.mode=onlineMap?Cube:Mode(profile.body);")
change("game.cpp","void Game::collision(Result r) {","void Game::collision(Result r) {\n    if (onlineMap) onlineResult(r==Won);")
change("game.cpp","a.track=profile.selected+1;","a.track=onlineMap?(webTrack?webTrack:-1):profile.selected+1;")
change("game.cpp","    unsigned press=input & ~last;","""    unsigned press=input & ~last;
    if ((input&Digit)&&((input^last)&0x0f000000))press|=Digit;""")
change("draw.cpp","if ((g.profile.coins[g.profile.selected]>>(o.flags>>4))&1)","if (!g.custom && ((g.profile.coins[g.profile.selected]>>(o.flags>>4))&1))")
change("draw.cpp",'g.versus?"P2":"TEST"', 'g.versus?"P2":g.onlineMap?"ONLINE":"TEST"')
change("draw.cpp","            image(g.custom?ui::normalText[0]:names[g.profile.selected],120,49);",
"""            if (g.onlineMap) text(g.built.name,120,45,lime);
            else image(g.custom?ui::normalText[0]:names[g.profile.selected],120,49);""")
change("draw.cpp","if (g.custom) image(ui::titles[g.profile.body],78,67);","if (g.custom&&!g.onlineMap) image(ui::titles[g.profile.body],78,67);")
src["search.inc"]=(here/"search.inc").read_text()
change("screens.inc","    case Options: case Graphics:",'#include "search.inc"\n    case Options: case Graphics:')
change("draw.cpp","        if (base==Settings) base=g.settingsOrigin;","""        if (base==Settings) base=g.settingsOrigin;
        if (g.screen==Panel && g.page==Search && !communityView().confirm) { panel(g);return; }""")
change("menus.cpp","        if (page==Options || page==Graphics) {","""        if (page==Search && !communityView().confirm) {
            row=y<45?0:1+clamp((y-53)/18,0,3)*2+(x>119);return Accept;
        }
        if (page==Options || page==Graphics) {""")
change("game.cpp","    training=practiceMode;", """    if (!custom && !loadStage(profile.selected)) { missingCatalog=true; return; }
    training=practiceMode;""")
change("draw.cpp","        int dx=1,dy=w,origin=0;", """        const auto* pixels=spritePixels(s);
        if (!pixels) return;
        int dx=1,dy=w,origin=0;""")
change("draw.cpp","        int r=(s.w+s.h)/2;", """        const auto* pixels=spritePixels(s);
        if (!pixels) return;
        int r=(s.w+s.h)/2;""")
change("draw.cpp","        const auto& s=ui::panelArt[art];", """        const auto& s=ui::panelArt[art];
        const auto* pixels=spritePixels(s);
        if (!pixels) return;""")
src["draw.cpp"] = src["draw.cpp"].replace("s.pixels[", "pixels[")
change("screens.inc","    const Sprite& streak=ui::streaks[style];", """    const auto* pixels=spritePixels(ui::streaks[style]);
    if (!pixels) return;""")
change("screens.inc","streak.pixels[","pixels[")
change("draw.cpp","            const uint8_t* src=skyTile+mod(y+rise,192)*192;", """            int row=mod(y+rise,192);
            const uint16_t* ids=skyIndex+(row>>2)*48;
            const uint8_t* src=skyPatterns+(row&3)*4;""")
change("draw.cpp","d[x]=tint[src[col]];", "d[x]=tint[src[ids[col>>2]*16+(col&3)]];")
change("draw.cpp","        if (g.missingCatalog) {","        if (g.front()) menuCache();\n        if (g.missingCatalog) {")
change("draw.cpp",'            image(logo,120,23);\n            frame(21,46,198,72);','            text("GD RAM",120,27,lime);')
change("draw.cpp", '"/GDADV/ICONS.DAT"', '"/GDADV  ICONS AND RAMDATA"')
change("draw.cpp","        if (g.front()) menuCache();","""        if (g.age==-1) {
            sky(0x0b54df,0,0);
            box(0,49,W,38,ink,23);
            text("GEOMETRY DASH",120,55,lime);
            text("LOADING FROM MICROSD",120,72,white);
            return;
        }
        if (g.front()) menuCache();""")
change("media.cpp","    for (int i=0;i<Block;++i) {", """    int8_t fx[Block]={};
    int take=clip.length-fxCursor;
    if (take>0) readEffect(fx,clip.offset+fxCursor,take>Block?Block:take);
    for (int i=0;i<Block;++i) {""")
change("media.cpp","clip.samples[fxCursor]","fx[i]")
# One DMA surface. Finish the last transfer before drawing over the same memory.
change("board.cpp", "#include \"game.h\"", "#include \"ram_board.h\"\n#include \"game.h\"")
change("board.cpp", "uint16_t frames[2]", "uint16_t frames[1]")
change("board.cpp", "opts.max_files=4;", "opts.max_files=6;")
change("board.cpp", "    game.draw(frames[0]);\n    present(frames[0]);", """    report("INIT",ready,0,0);
    game.age=-1;
    game.draw(frames[0]);present(frames[0]);flush();
    game.age=0;""")
change("board.cpp", "    game.sd=sdInit();", '    game.sd=sdInit();\n    report("SD",game.sd,0,0);')
change("board.cpp", "        game.music=hasMusic(1);","        game.music=hasMusic(1);\n        if(!game.missingCatalog)game.resumeDownload();")
change("board.cpp", "    uint32_t saved=game.profile.sequence;",'    report("DATA",!game.missingCatalog,game.music,0);\n    uint32_t saved=game.profile.sequence;')
change("board.cpp", "    int64_t last=esp_timer_get_time(), next=last;", """    report("READY",sounds!=nullptr,0,0);
    unsigned framesDone=0;
    int64_t last=esp_timer_get_time(), next=last;""")
change("board.cpp", "        game.advance(steps,input(ready));", """        unsigned keys=input(ready);
        int cmd=readCommand();
        if (cmd=='?') report("VIEW",game.missingCatalog?-1:int(game.screen),game.player.tick,framesDone);
#ifdef BINDECK_TEST
        if (cmd=='I') keys|=Internet;
        if (cmd>='0'&&cmd<='9') keys|=Digit|((cmd-'0')<<24);
        if (cmd=='T') keys|=Demo;
        if (cmd=='G') keys|=Style;
        if (cmd=='B') keys|=Back;
        if (cmd=='E') keys|=Accept;
        if (cmd=='A') keys|=Left;
        if (cmd=='D') keys|=Right;
        if (cmd=='W') keys|=Up;
        if (cmd=='S') keys|=Down;
        if (cmd=='N') keys|=Next;
        if (cmd=='P') keys|=Train;
        if (cmd=='F') keys|=Favorite;
        if (cmd=='H') keys|=Guide;
#endif
        game.advance(steps,keys);""")
change("board.cpp","        front^=1;","        flush();\n        if (assetError()) game.missingCatalog=true;")
change("board.cpp","        present(frames[front]);","""        ++framesDone;
#ifdef BINDECK_TEST
        if (cmd=='!') screenshot(frames[front],sizeof frames[front]);
#endif
        present(frames[front]);""")
change("board.cpp","    displayInit();",'    report("BOOT",0,0,0);\n    displayInit();')
src["ram_board.h"]=(here/"ram_board.h").read_text()
for file, body in src.items():
    (main/file).write_text(body,encoding="utf-8")
