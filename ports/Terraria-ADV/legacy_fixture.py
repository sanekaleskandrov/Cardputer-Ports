"""Use the released 0.1.0 serializer to build a small cross-version test case."""
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
import os,subprocess
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
with TemporaryDirectory(dir=tmp) as name:
    path=Path(name)
    with ZipFile(root/'Release/Terraria-ADV-0.1.0-Source.zip') as src:
        for n in src.namelist():
            if n.endswith(('.inc','game.cpp','game.h')):
                (path/Path(n).name).write_bytes(src.read(n))
    (path/'test.inc').write_text(r'''
int main(int argc,char** argv){
    file=tmpfile();inWorld=true;resetCache();
    p.x=1094.5f;p.y=246;s.seed=96321;s.hp=143;s.maxhp=320;s.mp=s.maxmp=40;
    s.qty[ManaFlower]=1;s.qty[Wood]=503;s.town=1;s.houseX[0]=910;s.houseY[0]=220;
    s.looted[21]=17;s.seen[883]=53;s.bosses=63;s.skin=94.5f;
    s.boxes[17].id[11]=IronMail;s.boxes[17].qty[11]=4;
    change(1039,251,Torch);assert(saveGame());
    auto fp=fopen(argv[1],"wb");assert(fp);
    for(auto& q:mock)assert(fwrite(&q.second,512,1,fp)==1);
    fclose(fp);fclose(file);
}''','ascii')
    subprocess.run([tmp/'cru-zig/ziglang/zig.exe','c++','-std=c++17','-O1','game.cpp','-o','legacy.exe'],cwd=path,check=True)
    subprocess.run([path/'legacy.exe',root/'legacy.dat'],cwd=path,check=True)
