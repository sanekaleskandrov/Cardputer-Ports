// One record = 80 ms. Reuse the depth buffer and LCD surface while simulation is stopped.
void playScene(int first,int end){
    static const char* names[]={"prolog1.bin","prolog3.bin","intro1a.bin","intro1b.bin","intro2a.bin","sweet1a.bin",
                                "sweet1b.bin","sweet1c.bin","sweet2a.bin","sweet2b.bin","sweet3a.bin",
                                "sweet3b.bin","ride.bin","logo.bin","titles.bin","sweet4a.bin","sweet5a.bin",
                                "sweet6a.bin","sweet6b.bin","smoke1a.bin","smoke1b.bin","smoke2a.bin","smoke2b.bin"};
    sceneIndex=first;sceneEnd=end;sceneFrame=0;waitFrame=0;
    movie=openFile(names[first]);
    u32 h[2];
    if(!readAt(movie,0,h,sizeof h)||h[0]!=((first==13||first==14)?0x314d4153u:0x33564153u)||h[1]>2000||!h[1]){
        if(movie)fclose(movie);
        movie=nullptr;notice("SCENE UNAVAILABLE");return;
    }
    sceneCount=int(h[1]);
}
void cinematic(unsigned tap,float dt){
    if((tap&(Start|Pause|Hand))||sceneFrame==sceneCount){
        fclose(movie);movie=nullptr;
        if(sceneIndex<sceneEnd&&!(tap&Pause))playScene(sceneIndex+1,sceneEnd);
        else if(sceneIndex==1&&!(tap&Pause))playScene(12,12);
        else{
            screenId=-1;box(0,0,240,135,0);
            if(sceneIndex==12||sceneIndex<=1)say(43200);
        }
        return;
    }
    if((waitFrame-=dt)>0)return;
    auto packet=reinterpret_cast<u8*>(depth);
    bool full=sceneIndex==13||sceneIndex==14;
    unsigned offset=512+sceneFrame*(full?67584:48128);
    if(!readAt(movie,offset,packet,2560)||
       (!full&&options[0]&&!readAt(movie,offset+2560+5120*options[3],packet+2560,5120))||
       !readAt(movie,offset+(full?2560:12800),screen,full?64800:35200)){
        fclose(movie);movie=nullptr;screenId=-1;notice("SCENE READ ERROR");return;
    }
    if(!full){
        for(int y=105;y>=0;y--)for(int x=239;x>=0;x--)
            screen[y+14][x]=swap(pixels()[y*88/106*200+x*5/6]);
        box(0,0,240,14,0);box(0,120,240,15,0);
        subtitles(packet+2560);
    }
    auto pcm=reinterpret_cast<int16_t*>(packet);
    for(int i=0;i<1280;i++)samples[2*i]=samples[2*i+1]=options[1]?pcm[i]:0;
    if(!playSamples(samples,1280))waitFrame=max(.001f,waitFrame+.08f);
    else waitFrame=0;
    sceneFrame++;
}
void panel(int id){
    if(screenId==id)return;
    if(!readAt(menus,id*65024,screen,sizeof screen))fault="MENUS.BIN";
    screenId=id;
}
void resume(){
    menuPage=menuRow=0;paused=showMap=false;screenId=-1;
}
void loadStart(){
    static int art=2;
    resume();art=(art+5)%14;loadingArt=art?art:50;progress(20);
}
void newGame(){
    loadStart();restart();progress(75);playScene(0,1);progress(100);loadingArt=0;
    notice("W TO BMX / F RIDE",4);
}
bool frontEnd(unsigned tap,float dt){
    if(!menuPage){
        if(!(tap&(Map|Pause)))return false;
        paused=true;menuPage=2;menuRow=0;showMap=tap&Map;tap=0;
    }
    if(showMap){
        if(screenId!=-2){
            zoomMap=false;mapFilter=0;
            mapCol=clamp(int(((room<0?px:returnX)+3000)/187.5f+.5f),0,32);
            mapRow=clamp(int((3000-(room<0?py:returnY))/187.5f+.5f),0,32);
        }
        if(tap&Start){
            if(room>=0)warp(returnX,returnY,returnZ);
            resume();stage=FREE;talking=-1;notice("FREE ROAM");return false;
        }
        if(tap&(Pause|Map)){resume();return false;}
        if(tap&Reset){newGame();return true;}
        if(tap&Action)zoomMap=!zoomMap;
        if(tap&Use)mapFilter=(mapFilter+1)%8;
        if(tap&(Gas|Brake|Left|Right)){
            zoomMap=true;
            mapCol=clamp(mapCol+!!(tap&Right)-!!(tap&Left),0,32);
            mapRow=clamp(mapRow+!!(tap&Brake)-!!(tap&Gas),0,32);
        }
        if(screenId!=-2||tap&(Gas|Brake|Left|Right|Action|Use)){
            static const char* filters[]={"ALL","FOOD","BARBERS","CLOTHES","GUN SHOPS","GYMS","TATTOOS","GARAGES"};
            screenId=-2;box(0,0,240,135,0);radar(true);
            text(130,10,objective(),gold);text(132,29,filters[mapFilter],green);
            text(132,42,"F FILTER");text(132,55,"E ZOOM");text(132,68,"WASD PAN");
            text(132,86,"ENTER FREE ROAM");
            text(132,102,"TAGS");number(168,102,tagCount,3,gold);text(187,102,"/100");
            text(132,116,"ESC BACK");
        }
        return true;
    }
    if(menuPage==2&&(tap&Reset)){newGame();return true;}
    if(menuPage==2&&(tap&Pause)){resume();return false;}
    if(menuPage>=4){
        if(tap&(Pause|Start)){menuRow=menuPage-2;menuPage=2;}
        else{
            panel(30+18*options[3]+menuPage-4);
            if(menuPage==4){
                text(30,44,objective(),white);
                if(stage!=FREE&&room<0){number(30,79,int(sqrtf(range(goal.x,goal.y))),4,gold);text(58,79,"M");}
                if(message&&msgTime>0)text(8,108,message);
            }else{
                int values[]={respect,tagCount,collected,money,health};
                for(int i=0;i<5;i++)number(168,29+i*19,values[i],i==3?8:3,gold);
            }
            return true;
        }
        tap=0;
    }
    int rows=menuPage==1?3:menuPage==2?8:5;
    if(tap&Gas)menuRow=(menuRow+rows-1)%rows;
    if(tap&Brake)menuRow=(menuRow+1)%rows;
    if(menuPage==3){
        if((tap&Pause)||((tap&Start)&&menuRow==4)){
            menuPage=fromPause?2:1;menuRow=fromPause?6:2;
        }else if(menuRow<4&&(tap&(Start|Left|Right))){
            if(menuRow==3){
                languageMode=(languageMode+(tap&Left?2:1))%3;
                applyLanguage();languageError=!saveLanguage();
                if(talking>=0&&!readAt(voices,line.offset+options[3]*5120,words,sizeof words))talking=-1;
                screenId=-1;
            }else options[menuRow]=!options[menuRow];
        }
    }else if((tap&Start)||(menuPage==2&&(tap&Map))){
        if(menuPage==2&&((tap&Map)||menuRow==1)){showMap=true;return frontEnd(0,dt);}
        if(menuPage==2&&!menuRow){resume();return false;}
        if(menuPage==2){
            if(menuRow<=3){menuPage=menuRow+2;return frontEnd(0,dt);}
            if(menuRow==4){saveGame();resume();return false;}
            if(menuRow==7){menuPage=1;menuRow=sequence?1:0;msgTime=0;return frontEnd(0,dt);}
        }
        int row=menuRow-(menuPage==2?4:0);
        if(!row){newGame();return true;}
        if(row==1){
            if(sequence){loadStart();restoreGame();progress(100);loadingArt=0;return false;}
            notice("NO SAVE");
        }else{fromPause=menuPage==2;menuPage=3;menuRow=0;}
    }
    panel((menuPage==1?14:menuPage==2?17:25)+menuRow+18*options[3]);
    if(menuPage==3)for(int i=0;i<4;i++){
        box(157,27+i*19,76,12,0);
        const char* value=i<3?(options[i]?"ON":"OFF"):!languageMode?"SYSTEM":options[3]?"ENGLISH":"RUSSIAN";
        text(164,29+i*19,value,i==3?gold:options[i]?green:white);
        if(i==3&&menuRow==3){text(157,86,"<",gold);text(226,86,">",gold);}
        if(i==3&&languageError)text(140,106,"SAVE FAILED",0xf902);
    }
    if(message&&msgTime>0&&!sequence&&menuRow==(menuPage==1?1:5)){
        text(120-3*int(strlen(tr(message))),118,message,gold);msgTime-=dt;if(msgTime<=0)screenId=-1;
    }
    return true;
}
