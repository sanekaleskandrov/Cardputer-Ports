// Included inside gd, in the same TU as the level cache.
namespace {
uint8_t available[gdweb::Slots];
int fileCount,choice;
gdweb::Header selected{};
char digitsID[10];
const char* problem;
bool confirm,eraseFile;
void readChoice(){
    selected={};
    if(fileCount&&!gdweb::info(available[choice],selected))problem="READ ERROR";
}
void refresh(){
    fileCount=0;choice=0;problem=nullptr;confirm=eraseFile=false;digitsID[0]=0;
    for(unsigned n=0;n<gdweb::Slots;n++){
        gdweb::Header h{};
        if(gdweb::info(n,h))available[fileCount++]=n;
    }
    if(fileCount)choice=fileCount-1;
    readChoice();
}
bool readCommunity(Level& target){
    if(!fileCount||!bank[1].memory)return false;
    char name[48];gdweb::path(name,available[choice]);
    FILE* f=fopen(name,"rb");
    if(!f)return false;
    gdweb::Header h{};
    bank[1].clear();
    auto* objects=(Object*)bank[1].memory;
    bool ok=fread(&h,1,sizeof h,f)==sizeof h&&gdweb::valid(h)&&
        h.id==selected.id&&h.count*sizeof(Object)<=Workspace&&
        fread(objects,6,h.count,f)==h.count&&fgetc(f)==EOF&&gdweb::verify(h,objects);
    fclose(f);
    if(!ok)return false;
    stage=Count;
    selected=h;
    static const Tint sky[]={{0,0,0x1265ed}},ground[]={{0,0,0x0052ba}};
    target={selected.name,objects,sky,ground,int(h.count),1,1,int(h.finish),1,0};
    return true;
}
}
void Game::showCommunity(Screen origin){
    refresh();
    open(Community,origin);
}
void Game::showSearch(){
    refresh();
    open(Search,Hub);
}
void Game::onlineResult(bool won){
    auto& score=profile.online[available[choice]];
    if(score.id!=selected.id) {score={};score.id=selected.id;}
    uint8_t& best=training?score.practice:score.normal;
    int percent=won?100:player.percent(built);
    if(percent>best){
        if(!training)profile.orbs+=percent-best;
        best=percent;
    }
    if(won&&!training)score.coins|=player.coins;
    ++profile.sequence;
}
void Game::resumeDownload(){
    unsigned id=gdweb::readID(gdweb::Resume);
    if(!id)return;
    remove(gdweb::Resume);
    mainFocus=2;tile=1;
    showCommunity(Hub);
    for(int i=0;i<fileCount;i++){
        gdweb::Header h{};
        if(gdweb::info(available[i],h)&&h.id==id){choice=i;selected=h;return;}
    }
    problem="LEVEL NOT FOUND";
}
WebView communityView(){
    return {selected.name, digitsID,problem,selected.id,selected.count,selected.skipped,
            choice+1,fileCount,fileCount?available[choice]:0,confirm,eraseFile};
}
void Game::communityKeys(unsigned keys){
    const bool enter=keys&(Accept|Jump);
    size_t n=strlen(digitsID);
    problem=nullptr;
    if(keys&Back){
        if(confirm||eraseFile)confirm=eraseFile=false;
        else if(n)digitsID[n-1]=0;
        else setScreen(parent);
        return;
    }
    if(page==Catalog || page==News){
        unsigned kind=page==News?unsigned(gdweb::NewsFeed):unsigned(tile);
        if(enter && gdweb::isCatalog(kind)){
            if(gdweb::writeID(gdweb::Browse,kind))quit=true;
            else problem="CANNOT SAVE REQUEST";
        }
        return;
    }
    if(eraseFile){
        if(enter){
            char file[48];gdweb::path(file,available[choice]);
            if(remove(file))problem="CANNOT DELETE";
            else refresh();
            eraseFile=false;
        }
        return;
    }
    if(confirm){
        if(enter){
            if(gdweb::writeID(gdweb::Request,gdweb::number(digitsID)))quit=true;
            else problem="CANNOT SAVE REQUEST";
            confirm=false;
        }
        return;
    }
    if((keys&Digit)&&n<9){
        int d=(last>>24)&15;
        if(d<=9){digitsID[n]=char('0'+d);digitsID[n+1]=0;}
        row=0;
        return;
    }
    if(n){
        if(!enter)return;
        unsigned id=gdweb::number(digitsID);
        if(!id){problem="INVALID ID";return;}
        for(int i=0;i<fileCount;i++){
            gdweb::Header h{};
            if(gdweb::info(available[i],h)&&h.id==id){
                choice=i;selected=h;digitsID[0]=0;page=Community;tile=1;return;
            }
        }
        if(fileCount==int(gdweb::Slots)){problem="FULL  X TO DELETE";return;}
        confirm=true;return;
    }
    if(page==Search){
        if(keys&Up)row=row>2?row-2:row?0:7;
        if(keys&Down)row=row>=7?0:row?row+2:1;
        if(keys&(Left|Right))row=row?((row-1)^1)+1:1;
        if(enter){
            if(row==8){tile=1;showCommunity(Hub);}
            else if(gdweb::writeID(gdweb::Browse,gdweb::ByName+row))quit=true;
            else problem="CANNOT SAVE REQUEST";
        }
        return;
    }
    if(keys&Favorite){tile=1;open(Browser,Hub);return;}
    if(keys&Internet){tile=14;showSearch();return;}
    if(keys&Retry){refresh();return;}
    if(!fileCount)return;
    if(keys&Undo){eraseFile=true;return;}
    int step=!!(keys&(Right|Down|Next))-!!(keys&(Left|Up|Prev));
    if(step){choice=(choice+fileCount+step)%fileCount;readChoice();}
    if(enter||keys&Train){
        if(!readCommunity(built)){problem="INVALID LEVEL FILE";return;}
        custom=onlineMap=true;
        testing=false;webTrack=int(selected.track);
        start(keys&Train);
    }
}
