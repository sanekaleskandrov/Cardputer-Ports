u8 inventory[Capacity];
int countItems;
void listItems(){
    countItems=0;for(int i=1;i<Capacity;i++)if(s.qty[i])inventory[countItems++]=i;
    menu=clamp(menu,0,max(0,countItems-1));
}
int pickPower(int id){
    if(id>=ItemCount)return definition(sourceID(id)).pick;
    switch(id){
    case CopperPick:return 35;case IronPick:return 40;case SilverPick:return 45;case GoldPick:return 55;
    case NightPick:return 65;case MoltenPick:return 100;case Pwn:return 110;default:return 0;
    }
}
int weapon(int id){
    if(id>=ItemCount)return definition(sourceID(id)).attack;
    if(!id||id==Bomb||id==Dynamite||id==Grenade||id==Arrows||id==FireArrows||id==Ammo||id==Stars)return 0;
    return definition(sourceID(id)).attack;
}
bool ranged(int id){return id==WoodBow||id==GoldBow||id==DemonBow||id==MoltenBow||id==Gun||id==Laser||id==Wand||id==BeeGun||id==StarCannon;}
int defense(){
    int d=s.skin>0?8:0;
    for(auto id:s.equipped)if(id)d+=definition(sourceID(id)).armor;
    if(s.equipped[0]==GoldHelm&&s.equipped[1]==GoldMail&&s.equipped[2]==GoldLegs)d+=3;
    if(s.equipped[0]==IronHelm&&s.equipped[1]==IronMail&&s.equipped[2]==IronLegs)d+=2;
    return d;
}
bool equipped(int id){for(auto v:s.equipped)if(v==id)return true;return false;}
bool worn(int key){for(auto id:s.equipped)if(id&&sourceID(id)==key)return true;return false;}
bool flight(){
    for(int j=3;j<8;j++)if(s.equipped[j]&&(definition(sourceID(s.equipped[j])).traits&1))return true;
    return equipped(Wings)||worn(748);
}
int boost(int power,int flags){
    int multiplier=100+(worn(935)?12:0);
    if(flags&1)multiplier+=15*worn(490)+12*(worn(936)+worn(1343));
    if(flags&2)multiplier+=15*worn(491)+10*worn(1858);
    if(flags&4)multiplier+=15*worn(489);
    if(flags&8)multiplier+=15*worn(2998);
    return power*multiplier/100;
}
int gearSlot(int id){
    if(id>=ItemCount){auto& a=definition(sourceID(id));return a.part?a.part-1:a.flags&16?3:-1;}
    if(id>=IronHelm&&id<=GoldLegs)return (id-IronHelm)%3;
    return (id==Wings||id==Hermes||id==CloudJar||id==Band||id==Skull||id==ManaFlower||id==GelMount)?3:-1;
}
void equip(int id){
    int ix=gearSlot(id);
    if(ix<0)return;
    for(auto& q:s.equipped)if(q==id){q=0;return;}
    if(ix==3){while(ix<8&&s.equipped[ix])ix++;if(ix==8){say(tr("Снимите аксессуар","Remove accessory"));return;}}
    s.equipped[ix]=id;dirty=true;
}
void bind(int id,int k){
    for(auto& q:s.bar)if(q==id)q=s.bar[k];
    s.slot=k;s.bar[k]=id;dirty=true;
}
void grant(int id,int n){
    if(!id||n<=0)return;
    if(id==Coin){s.coins+=n;return;}
    s.qty[id]=min(9999,int(s.qty[id])+n);dirty=true;
    for(int i=0;i<10;i++)if(s.bar[i]==id)return;
    if(weapon(id)||id==Torches||id==Work||id==Soil||id==Wood||id==Ropes||id==Planks)
        for(auto& q:s.bar)if(!q){q=id;break;}
}
void consume(int id,int n=1){
    if(!n)return;
    s.qty[id]=max(0,int(s.qty[id])-n);
    if(!s.qty[id]){
        for(auto& q:s.bar)if(q==id)q=0;
        for(auto& q:s.equipped)if(q==id)q=0;
    }
    dirty=true;
}
int placeTile(int id){
    switch(id){
    case Wood:return Timber;case Soil:return Dirt;case Stone:return Rock;case SandItem:return Sand;
    case IceItem:return Ice;case SnowItem:return Snow;case MudItem:return Mud;case AshItem:return Ash;
    case BrickItem:return Brick;case ClayItem:return Clay;case CactusItem:return CactusBlock;
    case Planks:return Platform;case Torches:return Torch;case Ropes:return Rope;case Doors:return Door;
    case Chairs:return Chair;case Tables:return Table;case Work:return Bench;case Smelter:return Furnace;
    case Forge:return Anvil;case Fire:return Camp;case Beds:return Bed;case Vault:return Chest;
    case Acorn:return Sapling;case Bottles:return Bottle;case ObsidianItem:return Obsidian;
    default:return 0;
    }
}
int drop(int t){
    switch(t){
    case Dirt:case Grass:case Purple:return Soil;case Rock:case Evil:case Sandstone:return Stone;
    case Copper:return CuOre;case Iron:return FeOre;case Silver:return AgOre;case Gold:return AuOre;
    case Mud:case Jungle:case Mushroom:return MudItem;case Hellstone:return HellOre;
    case Trunk:case Leaves:return Wood;case Shroom:return Mushrooms;case Web:return Cobweb;
    case Life:return Hearts;case Vine:return Vines;case Cactus:return CactusItem;
    case Star:return Stars;case OpenDoor:return Doors;case Crystal:return roll(4)?Ruby:Diamond;
    default:for(int j=1;j<ItemCount;j++)if(placeTile(j)==t)return j;
    }
    return 0;
}
int findBox(int x,int y){
    for(int i=0;i<18;i++)if(s.boxes[i].x==x&&s.boxes[i].y==y)return i;
    return -1;
}
bool newBox(int x,int y){
    for(auto& b:s.boxes)if(!b.x){b.x=x;b.y=y;return true;}
    say(tr("Лимит сундуков: 18","18 chest limit"));return false;
}
void openChest(int x,int y){
    container=findBox(x,y);
    if(container>=0){phase=0;enter(Stash);listItems();return;}
    if(!s.seed){
        u16 buf[26];
        for(int i=0;i<174;i++){
            if(!readAt(world,5040512+52*i,buf,52)){fault=true;return;}
            if(buf[0]!=x||buf[1]!=y)continue;
            if(s.looted[i/8]&(1<<(i%8)))return;
            int needed=0,space=0;
            for(int j=2;j<26;j+=2)if(buf[j]&&!slotOf(buf[j]))needed++;
            for(int j=ItemCount;j<Capacity;j++)if(!s.qty[j]){
                bool stored=false;for(auto& b:s.boxes)for(auto n:b.id)if(n==j)stored=true;
                if(!stored)space++;
            }
            if(space<needed){say(tr("Рюкзак полон","PACK FULL"));return;}
            for(int j=2;j<26;j+=2)if(buf[j])give(buf[j],buf[j+1]);
            s.looted[i/8]|=1<<(i%8);break;
        }
    }else{
        constexpr int options[]={MagicMirror,Hermes,CloudJar,StarFury,Band,Hook,Eye,Gun};
        grant(options[hash32(s.seed+x+y*MW)%8]);grant(Heal,2);grant(Torches,12);grant(Coin,1400);
    }
    if(biome(x,y)==Dungeon)grant(Muramasa);
    change(x,y,Air);grant(Vault);play(sUnlock);say(tr("Добыча в рюкзаке","Loot collected"));
}
void transfer(int id){
    auto& b=s.boxes[container];
    if(phase){
        if(!b.id[menu])return;
        int n=min(9999-s.qty[b.id[menu]],int(b.qty[menu]));grant(b.id[menu],n);
        b.qty[menu]-=n;if(!b.qty[menu])b.id[menu]=0;
    }else{
        if(!id||pickPower(id)||id==CopperAxe)return;
        int k=0;while(k<12&&b.id[k]&&b.id[k]!=id)k++;
        if(k>=12)return;
        int n=min(9999-b.qty[k],int(s.qty[id]));b.id[k]=id;b.qty[k]+=n;consume(id,n);listItems();
    }
    play(sGrab);dirty=true;
}
