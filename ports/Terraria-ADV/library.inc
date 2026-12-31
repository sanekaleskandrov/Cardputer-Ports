// SD item records use canonical Terraria IDs. Only the inventory's live
// bindings occupy slots in the save, so even late-game IDs fit on this board.
struct Definition{
    u16 id,attack,armor;
    i16 tile;
    u16 wall,shot;
    u32 price;
    u16 buff,restore;
    u8 flags,part,mana,speed,health,pick,axe,hammer,crit,fish,bait,rarity;
    char name[2][64];
    u16 image[144];u8 traits,pad;u16 gear;u8 reserved[60];
};
struct Ingredient{u16 id,n;};
struct Formula{i16 station;u16 bench,n,condition;Ingredient result,in[13];};
static_assert(sizeof(Definition)==512&&sizeof(Formula)==64);
constexpr int ItemCacheSize=42;
Definition itemCache[ItemCacheSize];
u32 lastItem[ItemCacheSize],itemStamp;
int formulaCount;
Definition& definition(int key){
    int oldest=0;
    for(int i=0;i<ItemCacheSize;i++){
        if(itemCache[i].id==key){lastItem[i]=++itemStamp;return itemCache[i];}
        if(lastItem[i]<lastItem[oldest])oldest=i;
    }
    auto& a=itemCache[oldest];
    if(key<=0||key>LastItem||!readAt(library,512*key,&a,512)||a.id!=key){
        a={};a.tile=-1;if(key)fault=true;
    }
    a.name[0][63]=a.name[1][63]=0;lastItem[oldest]=++itemStamp;return a;
}
int sourceID(int id){return id<ItemCount?canonical[id]:s.extra[id-ItemCount];}
int slotOf(int key,bool alloc=false){
    if(key<1||key>LastItem)return 0;
    for(int i=1;i<Capacity;i++)if(sourceID(i)==key)return i;
    if(!alloc)return 0;
    for(int i=ItemCount;i<Capacity;i++)if(!s.qty[i]){
        bool stored=false;for(auto& b:s.boxes)for(auto q:b.id)if(q==i)stored=true;
        if(!stored){s.extra[i-ItemCount]=key;return i;}
    }
    say(tr("Рюкзак полон","PACK FULL"));return 0;
}
int owned(int key){return s.qty[slotOf(key)];}
const char* label(int id){return id<ItemCount?labels[id][s.en]:definition(sourceID(id)).name[s.en];}
void grant(int,int=1);
bool give(int key,int n=1){
    if(key>=71&&key<=74){
        constexpr int rates[]={1,100,10000,1000000};s.coins+=n*rates[key-71];return true;
    }
    int id=slotOf(key,true);if(!id)return false;
    grant(id,n);return true;
}
Fixture* objectAt(int x,int y){
    for(auto& f:s.fixtures)if(f.item&&f.x==x&&f.y==y)return &f;
    return nullptr;
}
bool putObject(int x,int y,int key,bool block){
    if(objectAt(x,y))return false;
    for(auto& f:s.fixtures)if(!f.item){
        f={u16(x),u16(y),u16(key)};change(x,y,block?CorruptGlass:Drop);return true;
    }
    say(tr("Нет места для мебели","FURNITURE LIMIT"));return false;
}
bool hasBoss(int n){return s.progress&(1u<<n);}
bool mechanical(){return hasBoss(6)&&hasBoss(8)&&hasBoss(9);}
int advancedOre(int x,int y,int t){
    if(!hasBoss(5)||y<350||y>1010)return 0;
    u32 v=hash32(s.seed+u32(x/4)+u32(y/3)*2687);
    if(mechanical()&&(t==Mud||t==Jungle)&&x>2700&&x<3390&&v%12==1)return 947;
    if(t!=Rock&&t!=Ice&&t!=Mud&&t!=Sandstone)return 0;
    if(v%24==0&&s.altarCount)return 364+(v/24)%min(3,int(s.altarCount));
    return 0;
}
