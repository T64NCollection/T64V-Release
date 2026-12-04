#include "t64v_rom_locator.h"
#include "t64v_rom_reader.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#if defined(T64V_ROM_LOCATOR_HOST_TEST)
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#else
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#endif

static const char *const preferred[]={
    "Tetris 64 (Japan) (En).z64",
    "Tetris 64 (Japan).z64",
    "baserom.z64", "baserom.v64", "baserom.n64"
};
static int fallback_name(const char *name,unsigned tried_preferred) {
    const char *ext=strrchr(name,'.');
    if(!ext || strlen(ext)!=4U || ext[2]!='6' || ext[3]!='4') return 0;
    const int order=tolower((unsigned char)ext[1]);
    if(order!='z' && order!='v' && order!='n') return 0;
    for(size_t i=0;i<sizeof(preferred)/sizeof(preferred[0]);i++) {
        /* Keep distinct mixed-case names eligible on case-sensitive media. */
        if((tried_preferred&(1U<<i)) && strcmp(name,preferred[i])==0)
            return 0;
    }
    return 1;
}
static int candidate_path(const char *dir,const char *name,
                          char *out,size_t capacity,int *listed_unreadable) {
    int n;
    if(!dir || !name || !out || !capacity || strchr(name,'/') ||
       strchr(name,'\\')) return 0;
    n=snprintf(out,capacity,"%s/%s",dir,name);
    if(n<0 || (size_t)n>=capacity) return 0;
#if defined(T64V_ROM_LOCATOR_HOST_TEST)
    struct stat info;
    if(stat(out,&info)==0) return S_ISREG(info.st_mode);
#else
    SceIoStat info;
    if(sceIoGetstat(out,&info)>=0) return SCE_S_ISREG(info.st_mode);
#endif
    /* Only a directory listing confirms that a failed lookup names an entry. */
    if(listed_unreadable) *listed_unreadable=1;
    return 0;
}
static int open_candidate(T64VRom *candidate, const char *path, int *file_unreadable,
    T64VRomVerifyProgress progress, void *context)
{
    int result = progress ? t64v_rom_open_with_progress(candidate,path,progress,context)
                          : t64v_rom_open(candidate,path);
    if (result == T64V_ROM_ERR_OPEN || result == T64V_ROM_ERR_IO)
        *file_unreadable = 1;
    return result == T64V_ROM_OK;
}
/* All callers share this ONE source of truth for original ROM name
 * priority, content SHA256 and fallback lexical ordering. The M367
 * opened path retains a verified FILE* instead of immediately closing
 * it and redundantly verifying exactly the same 8MiB ROM again. */
static int find_verified(const char *directory,char *out,size_t cap,
                         T64VRom *opened,T64VRomVerifyProgress progress,void *context) {
    char path[512],best[512];
    T64VRom best_rom={0};
    int saw_candidate=0, file_unreadable=0;
    unsigned tried_preferred=0U;
    size_t i;
    if(out && cap) out[0]=0;
    if(!directory || !out || cap<2) return -2;
    best[0]=0;
    for(i=0;i<sizeof(preferred)/sizeof(preferred[0]);i++) {
        if(candidate_path(directory,preferred[i],path,sizeof(path),NULL)) {
            T64VRom candidate={0};
            saw_candidate=1;
            tried_preferred|=1U<<i;
            if(open_candidate(&candidate,path,&file_unreadable,progress,context)) {
                if(strlen(path)>=cap) {
                    t64v_rom_close(&candidate);
                    return -2;
                }
                strcpy(out,path);
                if(opened!=NULL)*opened=candidate;
                else t64v_rom_close(&candidate);
                return 1;
            }
        }
    }
    /* Unrecognized (or mixed-case) filenames: choose smallest verified
     * path lexically, regardless of directory enumeration order.
     * Preserve only ONE open candidate: replace and CLOSE the older
     * winner if a lexically smaller valid ROM was found later. */
#if defined(T64V_ROM_LOCATOR_HOST_TEST)
    {
        DIR *dir=opendir(directory);
        struct dirent *entry;
        if(!dir) return -2;
        for(;;) {
            errno=0;
            entry=readdir(dir);
            if(!entry) break;
            if(!fallback_name(entry->d_name,tried_preferred)) continue;
            if(!candidate_path(directory,entry->d_name,path,sizeof(path),&file_unreadable))
                continue;
            saw_candidate=1;
            if(!best[0] || strcmp(path,best)<0) {
                T64VRom candidate={0};
                if(open_candidate(&candidate,path,&file_unreadable,progress,context)) {
                    t64v_rom_close(&best_rom);
                    best_rom=candidate;
                    strcpy(best,path);
                }
            }
        }
        const int read_error=errno;
        closedir(dir);
        if(read_error) {
            t64v_rom_close(&best_rom);
            return -2;
        }
    }
#else
    {
        SceUID dir=sceIoDopen(directory);
        SceIoDirent entry;
        int result;
        if(dir<0) return -2;
        memset(&entry,0,sizeof(entry));
        while((result=sceIoDread(dir,&entry))>0) {
            if(fallback_name(entry.d_name,tried_preferred) &&
               candidate_path(directory,entry.d_name,path,sizeof(path),&file_unreadable)) {
                saw_candidate=1;
                if(!best[0] || strcmp(path,best)<0) {
                    T64VRom candidate={0};
                    if(open_candidate(&candidate,path,&file_unreadable,progress,context)) {
                        t64v_rom_close(&best_rom);
                        best_rom=candidate;
                        strcpy(best,path);
                    }
                }
            }
            memset(&entry,0,sizeof(entry));
        }
        sceIoDclose(dir);
        if(result<0) {
            t64v_rom_close(&best_rom);
            return -2;
        }
    }
#endif
    if(best[0]) {
        if(strlen(best)>=cap) {
            t64v_rom_close(&best_rom);
            return -2;
        }
        strcpy(out,best);
        if(opened!=NULL)*opened=best_rom;
        else t64v_rom_close(&best_rom);
        return 1;
    }
    if(file_unreadable) return T64V_ROM_LOCATOR_FILE_UNREADABLE;
    return saw_candidate?-1:0;
}
int t64v_rom_find_in_directory(const char *directory,char *out,size_t cap)
{
    int result=find_verified(directory,out,cap,NULL,NULL,NULL);
    return result==T64V_ROM_LOCATOR_FILE_UNREADABLE?-1:result;
}
int t64v_rom_open_in_directory(const char *directory,char *out,
    size_t cap,T64VRom *opened)
{
    return t64v_rom_open_in_directory_with_progress(directory,out,cap,opened,NULL,NULL);
}
int t64v_rom_open_in_directory_with_progress(const char *directory,char *out,
    size_t cap,T64VRom *opened,T64VRomVerifyProgress progress,void *context)
{
    if(opened==NULL) {
        if(out!=NULL && cap!=0U)out[0]=0;
        return -2;
    }
    return find_verified(directory,out,cap,opened,progress,context);
}
