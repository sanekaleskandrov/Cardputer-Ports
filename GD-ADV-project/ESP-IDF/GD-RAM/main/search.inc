    case Catalog: {
        label(hubNames[g.tile]);
        image(ui::tiles[g.tile],120,56);
        line("LIVE LIST / WI-FI",3,aqua);
        line("RESTART IN DECKDUO",4);
        const char* error=communityView().error;
        line(error?error:"ENTER OPEN   BACK CANCEL",5,error?gold:lime);
        break;
    }
    case Search: case Community: {
        auto v=communityView();
        if (g.page==Search && !v.confirm) {
            static const char* const quick[]={"MOST DOWNLOADS","MOST LIKED","TRENDING","RECENT",
                                             "MAGIC","AWARDED","HALL OF FAME","SAVED"};
            menuBackground(g,0x0955d8,H);
            image(ui::back,11,12);
            goldLabel("SEARCH",120,10);
            frame(21,19,198,28,1);
            roundBox(29,25,130,16,ink,23);
            text(v.idField[0]?v.idField:"LEVEL NAME OR ID",94,29,v.idField[0]?gold:dim);
            image(ui::smallButton,186,33);
            badge(24,186,33);
            if (!row) cursor(186,33,49,19,gold);
            goldLabel("QUICK SEARCH",120,53);
            for (int i=0;i<8;i++) {
                int x=65+110*(i%2), y=68+17*(i/2);
                roundBox(x-52,y-7,104,15,ink,29);
                roundBox(x-51,y-6,102,12,rgb(29,155,27));
                box(x-48,y-5,96,5,lime,24);
                badge(16+i,x-43,y);
                text(quick[i],x+6,y-4,white);
                if (row==i+1) cursor(x,y,104,15,gold);
            }
            text(v.error?v.error:"TYPE ID OR ENTER FOR WI-FI",120,127,v.error?gold:aqua);
            break;
        }
        label(g.page==Search?"SEARCH":"SAVED");
        if(v.erase || v.confirm){
            line(v.erase?"DELETE LEVEL":"DOWNLOAD VIA DECKDUO",0,gold);
            line(v.erase?v.name:v.idField,1);
            if(v.confirm)line("CARDPUTER WILL RESTART",3,aqua);
            line("ENTER YES  BACK CANCEL",5,lime);
        }else if(v.idField[0]){
            line("LEVEL ID",0,aqua);line(v.idField,1,gold);
            line("CLASSIC LEVELS ONLY",3);
            line("ENTER GET   BACK ERASE",5,lime);
        }else if(!v.total){
            image(ui::tiles[1],120,54);
            line("NO SAVED LEVELS",3,gold);
            line("I SEARCH   R REFRESH",4,aqua);
            line("F FAVORITES",5,white);
        }else{
            if(v.total>1)nav();
            line(v.name,0,lime);
            snprintf(msg,sizeof msg,"ID %u   %d/%d",v.id,v.index,v.total);line(msg,1,aqua);
            const auto& best=pr.online[v.slot];
            unsigned normal=best.id==v.id?best.normal:0;
            unsigned practice=best.id==v.id?best.practice:0;
            snprintf(msg,sizeof msg,"%u%%    PRACTICE %u%%",normal,practice);line(msg,2);
            snprintf(msg,sizeof msg,"%u OBJECTS  %u SKIP",v.count,v.skipped);line(msg,3,v.skipped?gold:white);
            line("ENTER PLAY   P PRACTICE",4,lime);
            line("X DELETE  R READ  F FAV",5,aqua);
        }
        if(v.error){box(35,81,170,13,ink);line(v.error,3,gold);}
        break;
    }
