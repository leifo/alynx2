#include <proto/exec.h>
#include <proto/dos.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <sys/stat.h>
#include <fcntl.h>
#define CHECK(n,v) typedef char check_##n[(v)?1:-1]
CHECK(word,sizeof(int)==4 && sizeof(long)==4 && sizeof(void*)==4);
CHECK(node,sizeof(struct Node)==14);
CHECK(msg,sizeof(struct Message)==20);
CHECK(io,sizeof(struct IOStdReq)==48);
CHECK(window,__offsetof(struct Window,RPort)==50);
CHECK(task,sizeof(struct Task)==92);
CHECK(process,__offsetof(struct Process,pr_WindowPtr)==184);
CHECK(fib,sizeof(struct FileInfoBlock)==260);
CHECK(tag,sizeof(struct TagItem)==8);
unsigned long __stack = 524288;
char *strdup(const char *s){
    size_t n=strlen(s)+1;
    char *t=malloc(n);
    if(t) memcpy(t,s,n);
    return t;
}
int strnicmp(const char *a,const char *b,unsigned long len){
    int x,y;
    while(len--){
        x=tolower((unsigned char)*a++); y=tolower((unsigned char)*b++);
        if(x!=y||!x) return x-y;
    }
    return 0;
}
int stricmp(const char *a,const char *b){return strnicmp(a,b,~0UL);}
int stat(const char *name,struct stat *st){
    BPTR h;
    struct FileInfoBlock *f;
    if(!name||!*name){errno=ENOENT;return -1;}
    f=AllocDosObject(DOS_FIB,NULL);
    if(!f){errno=ENOMEM;return -1;}
    h=Lock(name,ACCESS_READ);
    if(!h || !Examine(h,f)){
        if(h)UnLock(h);
        FreeDosObject(DOS_FIB,f);
        errno=ENOENT;return -1;
    }
    memset(st,0,sizeof(*st));
    st->st_mode=(f->fib_DirEntryType<0?S_IFREG:S_IFDIR)|0444;
    if(!(f->fib_Protection&FIBF_WRITE))st->st_mode|=0222;
    st->st_ino=f->fib_DiskKey;
    st->st_nlink=1;st->st_size=f->fib_Size;
    st->st_atime=st->st_mtime=st->st_ctime=f->fib_Date.ds_Days*86400L+
        f->fib_Date.ds_Minute*60L+f->fib_Date.ds_Tick/50L;
    UnLock(h);FreeDosObject(DOS_FIB,f);return 0;
}
int open(const char *name,int flags,...){
    BPTR h;
    if(flags!=O_RDONLY){errno=EINVAL;return -1;}
    h=Open(name,MODE_OLDFILE);
    if(!h){errno=ENOENT;return -1;}
    return (int)h;
}
int fileno(FILE *f){return f==stdin?0:f==stdout?1:f==stderr?2:-1;}
int read(int fd,void *buf,unsigned long n){return Read(fd==0?Input():(BPTR)fd,buf,n);}
int write(int fd,const void *buf,unsigned long n){return Write(fd==1||fd==2?Output():(BPTR)fd,(APTR)buf,n);}
int close(int fd){return fd>2&&Close((BPTR)fd)?0:-1;}
int putenv(const char *s){
    const char *eq=strchr(s,'=');
    char key[128];
    if(!eq || eq==s || eq-s>=sizeof(key))return -1;
    memcpy(key,s,eq-s);key[eq-s]=0;
    return SetVar(key,(STRPTR)(eq+1),-1,GVF_LOCAL_ONLY)?0:-1;
}
static int (*handler)(void);
int onbreak(int (*cb)(void)){handler=cb;return 0;}
void chkabort(void){
    if(handler && (SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C)) handler();
}
struct Library *UtilityBase, *LocaleBase;
extern int browser_main(int argc,char **argv);
static void release_bases(void){
    if(LocaleBase) CloseLibrary(LocaleBase);
    if(UtilityBase) CloseLibrary(UtilityBase);
}
int main(int argc,char **argv){
    UtilityBase=OpenLibrary("utility.library",39);
    LocaleBase=OpenLibrary("locale.library",38);
    if(!UtilityBase || !LocaleBase || atexit(release_bases)){
        release_bases();
        return 20;
    }
    return browser_main(argc,argv);
}
