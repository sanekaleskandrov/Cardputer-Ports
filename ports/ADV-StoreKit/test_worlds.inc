#include <string>
namespace device {
static bool sector(uint32_t n,uint8_t* out){return disk_read(0,out,n,1)==RES_OK;}
#include "fat.h"
#include "decklang.h"
int localeId;
#include "test-index.inc"
static void checkIndex(){
    used=runCount=0;
    assert(mount()&&indexDir(root,0,BANK_FOLDER));
    constexpr unsigned count=sizeof banks/sizeof *banks;
    assert(used==count&&indexDir(root,0,strrchr(SAVE_ROOT,'/')+1,true)&&used==count+saveCount);
    for(auto& asset:requiredFiles){
        unsigned matched=0;
        for(unsigned j=0;j<count;++j)if(equal(assets[j].name,strrchr(asset.path,'/')+1)){
            assert(assets[j].size==asset.bytes);matched++;
        }
        assert(matched==1);
    }
    for(unsigned j=count;j<used;++j)assert(assets[j].size==pages*512);
}
}
static void create(const char* path,unsigned size){
    FIL f{};assert(f_open(&f,path,FA_CREATE_NEW|FA_WRITE)==FR_OK);
    assert(f_lseek(&f,size)==FR_OK&&f_size(&f)==size&&f_close(&f)==FR_OK);
}
static void compare(const char* path,const char* reference){
    FIL f{};UINT n;
    FILE* fp=fopen(reference,"rb");assert(fp);
    assert(f_open(&f,path,FA_READ)==FR_OK&&f_size(&f)==pages*512);
    for(unsigned j=0;j<pages;++j){
        Block actual{},expected{};
        assert(fread(expected.data(),1,512,fp)==512);
        assert(f_read(&f,actual.data(),512,&n)==FR_OK&&n==512&&actual==expected);
    }
    fclose(fp);assert(f_close(&f)==FR_OK);
}
int main(){
    for(unsigned size:{4096u,32768u}){
        disk.clear();sectors=110000*(size/512)+370000;
        FATFS fs{};BYTE work[4096];
        MKFS_PARM fmt{FM_FAT32|FM_SFD,2,1,0,size};
        assert(f_mkfs("",&fmt,work,sizeof work)==FR_OK);
        assert(f_mount(&fs,"",1)==FR_OK&&fs.fs_type==FS_FAT32);
        assert(f_mkdir("/GAMES")==FR_OK&&f_mkdir("/GAMES/" BANK_FOLDER)==FR_OK);
        for(auto& asset:requiredFiles){
            writes=0;assert(!ensureProfile()&&!writes);
            create(asset.path,asset.bytes);
        }
        auto path=[](unsigned i){return std::string(SAVE_ROOT "/")+saves[i];};
        if(size==32768){
            assert(f_mkdir(SAVE_ROOT)==FR_OK);
            // Legacy bank must not shadow the downloaded one.
            create(SAVE_ROOT "/ART.BIN",512);
            FIL f{};UINT n;
#ifdef TERRARIA_STORE
            assert(f_open(&f,SAVE_ROOT "/WORLD1.NEW",FA_CREATE_NEW|FA_WRITE)==FR_OK);
            FILE* src=fopen(saves[0],"rb");assert(src);
            for(unsigned k=0;k<1024;++k){
                Block b;assert(fread(b.data(),1,512,src)==512);
                assert(f_write(&f,b.data(),512,&n)==FR_OK&&n==512);
            }
            fclose(src);
#elif defined(SAVE_TAG)
            assert(f_open(&f,path(0).c_str(),FA_CREATE_NEW|FA_WRITE)==FR_OK);
            for(unsigned k=0;k<pages;++k){
                Block b;blankPage(b.data(),0,k);b[0]=42+k;
                assert(f_write(&f,b.data(),512,&n)==FR_OK&&n==512);
            }
#else
            assert(f_open(&f,path(0).c_str(),FA_CREATE_NEW|FA_WRITE)==FR_OK);
            Block b{};memcpy(b.data(),"SDV1",4);
            for(int j=0;j<2;++j)assert(f_write(&f,b.data(),512,&n)==FR_OK&&n==512);
#endif
            assert(f_close(&f)==FR_OK);
        }
        assert(ensureProfile());
        assert(f_mount(nullptr,"",0)==FR_OK&&f_mount(&fs,"",1)==FR_OK);
        writes=0;assert(ensureProfile()&&writes==0);
        device::checkIndex();
        for(unsigned i=0;i<saveCount;++i){
#ifdef STARDEW_STORE
            if(size==32768&&!i){
                FIL f{};UINT n;char sig[4];
                assert(f_open(&f,path(0).c_str(),FA_READ)==FR_OK);
                assert(f_read(&f,sig,4,&n)==FR_OK&&n==4&&!memcmp(sig,"SDV1",4));
                assert(f_close(&f)==FR_OK);continue;
            }
#elif defined(SAVE_TAG)
            if(size==32768){
                FIL f{};UINT n;
                assert(f_open(&f,path(0).c_str(),FA_READ)==FR_OK);
                for(unsigned k=0;k<pages;++k){
                    Block b{},expected;blankPage(expected.data(),0,k);expected[0]=42+k;
                    assert(f_read(&f,b.data(),512,&n)==FR_OK&&n==512&&b==expected);
                }
                assert(f_close(&f)==FR_OK);continue;
            }
#else
            FILINFO info{};
            assert(f_stat(SAVE_ROOT "/WORLD1.NEW",&info)==FR_NO_FILE);
#endif
            compare(path(i).c_str(),saves[i]);
        }
        assert(f_rename(path(0).c_str(),"/GAMES/OLD.SAV")==FR_OK);
        create(path(0).c_str(),512);writes=0;
        assert(!ensureProfile()&&!writes&&f_mount(nullptr,"",0)==FR_OK);
        printf("PASS %s FAT32 %u: blank sectors, index, relaunch, damaged save, legacy/partial=%d\n",
               BANK_FOLDER,size,size==32768);
    }
}
