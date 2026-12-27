// Only for an isolated, disposable Linux 7.4 guest, as root.
#define _GNU_SOURCE
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/swap.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/utsname.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#define SYS "/run/z74sys"
#define Z SYS "/block/zram0/"
#define DEV "/dev/z74lab"
#define CHECK(x) do{if(!(x)){perror(#x);exit(1);}}while(0)
static void put(const char *p,const char *s){int f=open(p,O_WRONLY|O_NOFOLLOW);CHECK(f>=0);CHECK(write(f,s,strlen(s))==(ssize_t)strlen(s));close(f);}
static void show(const char *p,const char *prefix){FILE *f=fopen(p,"r");CHECK(f);char l[400];while(fgets(l,sizeof l,f))if(!strncmp(l,prefix,strlen(prefix)))fputs(l,stdout);fclose(f);}
static void stats(void){show("/sys/block/zram0/mm_stat","");show("/proc/vmstat","pswp");show("/proc/self/status","VmSwap:");show("/proc/swaps","");}
static void config(int off){
 CHECK(!mkdir(SYS,0700)||errno==EEXIST);
 CHECK(!mount("sysfs",SYS,"sysfs",MS_NOSUID|MS_NODEV|MS_NOEXEC,NULL));
 unsigned ma,mi;FILE *f=fopen(Z "dev","r");CHECK(f&&fscanf(f,"%u:%u",&ma,&mi)==2);fclose(f);
 struct stat st;
 if(off){CHECK(!lstat(DEV,&st)&&S_ISBLK(st.st_mode)&&st.st_rdev==makedev(ma,mi));CHECK(!swapoff(DEV));put(Z "reset","1");CHECK(!unlink(DEV));}
 else{
  unsigned long sz=1;f=fopen(Z "disksize","r");CHECK(f&&fscanf(f,"%lu",&sz)==1&&sz==0);fclose(f);
  CHECK(!mknod(DEV,S_IFBLK|0600,makedev(ma,mi)));
  put(Z "comp_algorithm","lz4");put(Z "mem_limit","33554432");put(Z "disksize","67108864");
  show(Z "comp_algorithm","");int fd=open(DEV,O_RDWR|O_NOFOLLOW);CHECK(fd>=0&&fstat(fd,&st)==0&&S_ISBLK(st.st_mode)&&st.st_rdev==makedev(ma,mi));
  uint32_t head[1024]={0};head[256]=1;head[257]=16383;memcpy((char*)head+4086,"SWAPSPACE2",10);CHECK(write(fd,head,4096)==4096);CHECK(!fsync(fd));close(fd);CHECK(!swapon(DEV,0));
 }
 CHECK(!umount(SYS));stats();
}
static double now(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec*1000.+ts.tv_nsec*1e-6;}
static void fill(uint32_t *v,unsigned n,int random){uint32_t x=12345u+n;for(int j=0;j<1024;j++){if(random||j<256)x=x*1664525u+1013904223u;v[j]=j<256||random?x:v[j%256];}}
static void trial(int mode){
 const unsigned pages=2048,bytes=pages*4096;unsigned char *p=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);CHECK(p!=MAP_FAILED);uint32_t v[1024];
 for(unsigned i=0;i<pages;i++){fill(v,i,mode==2);memcpy(p+4096*i,v,4096);}
 double a=now();if(mode){CHECK(!madvise(p,bytes,MADV_PAGEOUT));}
 double b=now();printf("mode=%d pid=%d out_ms=%.2f\n",mode,getpid(),b-a);stats();
 if(mode==3){puts("HOLD");fflush(stdout);for(int i=0;access("/run/z74read",F_OK);i++){CHECK(i<3600);sleep(1);}}
 a=now();for(unsigned i=0;i<pages;i++){fill(v,i,mode==2);CHECK(!memcmp(p+4096*i,v,4096));}
 printf("verified=%u read_ms=%.2f\n",bytes,now()-a);stats();CHECK(!munmap(p,bytes));puts("PASS");
}
int main(int argc,char **argv){struct utsname u;CHECK(argc==2&&getuid()==0&&uname(&u)==0&&!strcmp(u.release,"7.4.0-microterm.zram1")&&getpagesize()==4096);setbuf(stdout,NULL);
 if(!strcmp(argv[1],"on"))config(0);else if(!strcmp(argv[1],"off"))config(1);else if(!strcmp(argv[1],"base"))trial(0);else if(!strcmp(argv[1],"lz4"))trial(1);else if(!strcmp(argv[1],"random"))trial(2);else if(!strcmp(argv[1],"hold"))trial(3);else return 2;return 0;}
