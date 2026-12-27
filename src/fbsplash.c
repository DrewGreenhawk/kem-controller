/* fbsplash - play RLE-compressed 320x480 RGB565 splash frames, 24bpp, 1:1 (no squish). */
#include "gfx.h"
#include <time.h>
#define SW 320
#define SH 480
static uint16_t buf[SW*SH];
static unsigned char R5[32],G6[64],B5[32];
static void init_luts(void){ for(int i=0;i<32;i++){R5[i]=i*255/31;B5[i]=i*255/31;} for(int i=0;i<64;i++)G6[i]=i*255/63; }
static int load_rle(const char*path){
    FILE*f=fopen(path,"rb"); if(!f) return -1;
    long n=0; unsigned short rec[2];
    while(n<SW*SH && fread(rec,2,2,f)==2){ int c=rec[0]; uint16_t v=rec[1]; while(c-->0 && n<SW*SH) buf[n++]=v; }
    fclose(f); return n==SW*SH?0:-1;
}
static void blit24(FB*fb){
    for(int y=0;y<SH;y++){
        uint16_t*s=buf+(long)y*SW;
        unsigned char*d=fb->mem+(long)y*fb->line;
        for(int x=0;x<SW;x++){ uint16_t v=s[x]; *d++=R5[(v>>11)&0x1F]; *d++=G6[(v>>5)&0x3F]; *d++=B5[v&0x1F]; }
    }
    fb->var.yoffset=0; fb->var.activate=0; ioctl(fb->fd,FBIOPAN_DISPLAY,&fb->var);
}
int main(int argc,char**argv){
    if(argc<4){ fprintf(stderr,"usage: %s <dir> <count> <ms>\n",argv[0]); return 1; }
    const char*dir=argv[1]; int count=atoi(argv[2]); long ms=atol(argv[3]);
    init_luts();
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0), h1=(fb_open(&fb1,"/dev/fb1")==0);
    if(!h0) return 1;
    struct timespec ts={ms/1000,(ms%1000)*1000000L};
    for(int i=0;i<count;i++){
        char p[512]; snprintf(p,sizeof p,"%s/frame%03d.rle",dir,i);
        if(load_rle(p)<0) continue;
        blit24(&fb0); if(h1) blit24(&fb1);
        nanosleep(&ts,0);
    }
    return 0;
}
