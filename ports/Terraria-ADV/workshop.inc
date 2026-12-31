// Stream formulae in eight-sector runs when the list/filter changes.
constexpr int FormulaBase=512*(LastItem+1);
Formula formulaBuffer[64],selectedFormula;
u16 matches[MaxRecipes],stock[LastItem+1];
bool benches[754];
bool waterNear,honeyNear;
struct Portrait{char name[2][64];u16 pixels[400];u8 reserved[96];} portrait;
static_assert(sizeof(Portrait)==1024);
char description[8][32];
int creature=1,bookID=1;
#include "quick.inc"
constexpr int recipeTotal=sizeof fastIndex/sizeof *fastIndex;
Formula recipes[recipeTotal];
u8 order[recipeTotal];
bool formulaValid(const Formula& r){
    if(!r.n||r.n>12||!r.result.id||r.result.id>LastItem||r.station>=754||!r.result.n||r.bench>LastItem)return false;
    for(int k=0;k<r.n;k++)if(!r.in[k].id||r.in[k].id>LastItem||!r.in[k].n)return false;
    return true;
}
int notesBase(){return (FormulaBase+64*formulaCount+511)&~511;}
void readNotes(){
    if(!readAt(library,notesBase()+512*(bookID-1)+256*s.en,description,256))fault=true;
    for(auto& line:description)line[31]=0;
}
void bestiary(int key){
    creature=clamp(key,1,696);
    if(!readAt(library,notesBase()+512*LastItem+1024*(creature-1),&portrait,1024))fault=true;
    portrait.name[s.en][63]=0;
}
int matchCount,filterKey,formulaMode,ingredient;
float digitTimer;
void readFormula(){
    if(!matchCount){selectedFormula={};return;}
    if(!readAt(library,FormulaBase+64*matches[menu],&selectedFormula,64)||!formulaValid(selectedFormula)){
        selectedFormula={};matchCount=0;fault=true;
    }
    ingredient=0;
}
void checkStations(){
    memset(benches,0,sizeof benches);memset(stock,0,sizeof stock);waterNear=honeyNear=false;
    for(int id=1;id<Capacity;id++)if(s.qty[id])stock[sourceID(id)]=s.qty[id];
    for(int j=ty()-4;j<=ty()+4;j++)for(int i=tx()-5;i<=tx()+5;i++){
        int t=tile(i,j),v=-1;
        waterNear|=t==Water;honeyNear|=t==Honey;
        switch(t){
        case Bench:v=18;break;case Furnace:v=17;break;case HellForge:v=77;break;
        case Anvil:v=16;break;case Bottle:v=13;break;
        case Altar:v=26;break;case Camp:v=215;break;case Table:v=14;break;case Chair:v=15;break;
        case Drop:case CorruptGlass:if(auto a=objectAt(i,j))v=definition(a->item).tile;break;
        }
        if(v>=0&&v<754)benches[v]=true;
    }
    if(benches[134])benches[16]=true;
    if(benches[133])benches[77]=true;
    if(benches[77])benches[17]=true;
}
bool ready(const Formula& r){
    if(r.station>=0&&!benches[r.station])return false;
    if((r.condition==1&&!waterNear)||(r.condition==2&&!honeyNear))return false;
    if(r.result.n+stock[r.result.id]>9999)return false;
    for(int j=0;j<r.n;j++){
        auto a=r.in[j];int n=a.n;
        for(int k=0;k<j;k++)if(r.in[k].id==a.id)n+=r.in[k].n;
        if(stock[a.id]<n)return false;
    }
    return true;
}
void workshop(int mode,int key=0){
    enter(Workshop);matchCount=0;formulaMode=mode;filterKey=key;checkStations();
    for(int i=0;i<formulaCount;i+=64){
        int count=min(64,formulaCount-i);
        if(!readAt(library,FormulaBase+64*i,formulaBuffer,64*count)){fault=true;return;}
        for(int j=0;j<count;j++){
            auto& r=formulaBuffer[j];
            if(!formulaValid(r)){fault=true;return;}
            bool uses=false;
            for(int k=0;k<r.n;k++){
                uses|=r.in[k].id==key;
            }
            if(mode==0?ready(r):mode==1?r.result.id==key:mode==2?uses:true)matches[matchCount++]=i+j;
        }
        if(!(i%512))pump();
    }
    readFormula();
}
void createItem(const Formula& r){
    if(!ready(r)){say(tr("Нужны материалы или станция","MISSING STATION OR MATERIALS"));return;}
    int id=slotOf(r.result.id,true);if(!id)return;
    for(int j=0;j<r.n;j++)consume(slotOf(r.in[j].id),r.in[j].n);
    grant(id,r.result.n);checkStations();play(sGrab);say(label(id),1);
}
void makeSelected(){if(matchCount)createItem(selectedFormula);}
void listRecipes(){
    if(!recipes[recipeTotal-1].n)for(int i=0;i<recipeTotal;i++){
        if(!readAt(library,FormulaBase+64*fastIndex[i],&recipes[i],64)||!formulaValid(recipes[i])){
            memset(recipes,0,sizeof recipes);fault=true;return;
        }
        if(!(i%16))pump();
    }
    checkStations();int n=0;
    for(int i=0;i<recipeTotal;i++)if(ready(recipes[i]))order[n++]=i;
    for(int i=0;i<recipeTotal;i++)if(!ready(recipes[i]))order[n++]=i;
}
void make(){
    int keep=order[menu];createItem(recipes[keep]);listRecipes();
    for(int j=0;j<recipeTotal;j++)if(order[j]==keep)menu=j;
}
void catalogue(int key){
    bookID=clamp(key,1,LastItem);digitTimer=0;enter(Book);
}
void browseItems(unsigned tap,float dt){
    digitTimer-=dt;
    int d=!!(tap&Right)-!!(tap&Left),v=!!(tap&Brake)-!!(tap&Gas);
    int jump=!!(tap&NextWeapon)-!!(tap&PrevWeapon);
    if(page==Bestiary){
        if(tap&(Pause|CameraKey|LibraryKey)){catalogue(bookID);return;}
        if(number>=0){bestiary((digitTimer>0?creature*10:0)+number);digitTimer=1.5f;}
        else if(d||v||jump){bestiary(1+wrap(creature-1+d+v*10+jump*100,696));digitTimer=0;}
    }else if(page==Details){
        if(tap&(Pause|Map|LibraryKey)){catalogue(bookID);return;}
        if(d||v||jump){bookID=1+wrap(bookID-1+d+v*10+jump*100,LastItem);readNotes();}
        if(ok(tap))workshop(1,bookID);
    }else if(page==Book){
        if(tap&(Pause|LibraryKey)){enter(Play);return;}
        if(number>=0){
            int n=(digitTimer>0?bookID*10:0)+number;
            bookID=clamp(n,1,LastItem);digitTimer=1.5f;
        }else if(d||v||jump){bookID=1+wrap(bookID-1+d+v*10+jump*100,LastItem);digitTimer=0;}
        if(tap&Map){enter(Details);readNotes();}
        else if(tap&CameraKey){enter(Bestiary);digitTimer=0;bestiary(creature);}
        else if(ok(tap))workshop(1,bookID);
        else if(tap&Use)workshop(2,bookID);
        else if(tap&Collect)workshop(0);
    }else{
        if(tap&Pause){if(filterKey)catalogue(filterKey);else{enter(Craft);listRecipes();}return;}
        if(tap&LibraryKey){catalogue(matchCount?selectedFormula.result.id:bookID);return;}
        if(tap&Collect){workshop(formulaMode==0?3:0);return;}
        if(!matchCount)return;
        if(d||jump){menu=wrap(menu+d+jump*20,matchCount);readFormula();}
        if(v)ingredient=wrap(ingredient+v,selectedFormula.n);
        if(tap&Use)catalogue(selectedFormula.in[ingredient].id);
        else if(ok(tap))makeSelected();
    }
}
