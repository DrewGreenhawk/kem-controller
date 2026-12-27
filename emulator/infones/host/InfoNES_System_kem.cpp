/* KEM device port of InfoNES.
 *   fb0 = NES game (256x240, centered 1x, RGB555->24bpp direct blit)
 *   fb1 = HUD (console + ROM title + controls), drawn once
 *   input = /dev/input/event0, KEYMAP_GAME -> NES pad; Page-2 (516) quits
 *   Capped at 60 fps in InfoNES_LoadFrame(); set NES_UNCAPPED=1 to measure max speed.
 * Build (device): arm-linux-gnueabi-g++ -O2 -march=armv5te -static -fcommon -fpermissive -w \
 *   -I ../src ../src/InfoNES.cpp ../src/InfoNES_Mapper.cpp ../src/InfoNES_pAPU.cpp \
 *   ../src/K6502.cpp InfoNES_System_kem.cpp -lm -o nes_kem.arm
 * Run: nes_kem.arm <rom.nes> "521,113,59,182,119,523,234,514,115,158,114,513,352,139"
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <signal.h>
#include <sys/prctl.h>
extern "C" {
#include "gfx.h"            /* FB, fb_open, fb_blit, Canvas, gfx_text, rgb565 */
}
#include "../src/InfoNES.h"
#include "../src/InfoNES_System.h"
#include "_pal.inc"          /* WORD NesPalette[64] (RGB555) */

DWORD dwKeyPad1, dwKeyPad2, dwKeySystem;

/* ---- NES pad bits ---- */
#define NES_A (1<<0)
#define NES_B (1<<1)
#define NES_SEL (1<<2)
#define NES_START (1<<3)
#define NES_UP (1<<4)
#define NES_DOWN (1<<5)
#define NES_LEFT (1<<6)
#define NES_RIGHT (1<<7)
#define QUIT_CODE 516
#define LEDCTL "/var/volatile/flash/kem/bin/ledctl"

/* The KEM's 32-bit kernel sends 16-byte events; a 64-bit time_t libc could differ. */
static_assert(sizeof(struct input_event)==16,"input_event must match the KEM kernel");

static FB fb0, fb1;
static int has0=0, has1=0;
static int evfd=-1;
static int g_codepad[1024];     /* event code -> NES bit (0 = none) */
static DWORD g_pad=0;

/* 256x240 centered in 320x480 */
#define OX 32
#define OY 120

/* ---- required InfoNES system interface ---- */
void *InfoNES_MemoryCopy(void*d,const void*s,int n){return memcpy(d,s,n);}
void *InfoNES_MemorySet(void*d,int c,int n){return memset(d,c,n);}
void  InfoNES_DebugPrint(char*m){(void)m;}
void  InfoNES_MessageBox(char*m,...){(void)m;}
void  InfoNES_Wait(){}                 /* the cap is in InfoNES_LoadFrame() */
void  InfoNES_SoundInit(){}
int   InfoNES_SoundOpen(int a,int b){(void)a;(void)b;return 0;}
void  InfoNES_SoundClose(){}
void  InfoNES_SoundOutput(int n,BYTE*a,BYTE*b,BYTE*c,BYTE*d,BYTE*e){(void)n;(void)a;(void)b;(void)c;(void)d;(void)e;}
int   InfoNES_Menu(){return 0;}

int InfoNES_ReadRom(const char*fn){
  FILE*fp=fopen(fn,"rb"); if(!fp)return -1;
  fread(&NesHeader,sizeof NesHeader,1,fp);
  if(memcmp(NesHeader.byID,"NES\x1a",4)!=0){fclose(fp);return -1;}
  memset(SRAM,0,SRAM_SIZE);
  if(NesHeader.byInfo1&4) fread(&SRAM[0x1000],512,1,fp);
  ROM=(BYTE*)malloc(NesHeader.byRomSize*0x4000);
  fread(ROM,0x4000,NesHeader.byRomSize,fp);
  if(NesHeader.byVRomSize>0){ VROM=(BYTE*)malloc(NesHeader.byVRomSize*0x2000);
    fread(VROM,0x2000,NesHeader.byVRomSize,fp); }
  fclose(fp); return 0;
}
void InfoNES_ReleaseRom(){ if(ROM){free(ROM);ROM=0;} if(VROM){free(VROM);VROM=0;} }

/* drain input events each frame, keep a persistent pad state */
void InfoNES_PadState(DWORD*p1,DWORD*p2,DWORD*sys){
  struct input_event ev;
  while(evfd>=0 && read(evfd,&ev,sizeof ev)==(int)sizeof ev){
    if(ev.type!=EV_KEY) continue;
    if(ev.code==QUIT_CODE){ if(ev.value) dwKeySystem|=PAD_SYS_QUIT; continue; }
    int bit = (ev.code<1024)? g_codepad[ev.code] : 0;
    if(!bit) continue;
    if(ev.value) g_pad|=bit; else g_pad&=~bit;
  }
  *p1=g_pad; *p2=0; *sys=dwKeySystem;
}

/* ---- display: NES frame -> fb0 (direct 24bpp), + fps ---- */
/* The panel only shows new pixels after a pan ioctl (gfx.h's fb_blit does the same). */
static void fb_show(FB*f){ f->var.yoffset=0; f->var.activate=0; ioctl(f->fd,FBIOPAN_DISPLAY,&f->var); }

/* The pan blocks for ~36 ms, far longer than a NES frame takes to emulate, so a
 * child process does it: the game keeps 60 fps and the panel shows the newest
 * pixels as often as it can. The child dies with the emulator. */
static void start_refresher(){
  pid_t parent=getpid();
  if(fork()!=0) return;
  prctl(PR_SET_PDEATHSIG,SIGKILL);
  if(getppid()!=parent) _exit(0);
  int n=0; struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a);
  for(;;){
    fb_show(&fb0);
    struct timespec d={0,2000000L}; nanosleep(&d,0);
    if(++n==200){ clock_gettime(CLOCK_MONOTONIC,&b);
      fprintf(stderr,"screen: %.1f refreshes/s\n",n/((b.tv_sec-a.tv_sec)+(b.tv_nsec-a.tv_nsec)/1e9)); n=0; a=b; }
  }
}

/* Sleep until the next 1/60 s slot. If we fall behind, start again from now. */
static int g_uncapped=0;
static void cap_60fps(){
  static struct timespec next; struct timespec now;
  clock_gettime(CLOCK_MONOTONIC,&now);
  long left=(next.tv_sec-now.tv_sec)*1000000000L+(next.tv_nsec-now.tv_nsec);
  if(next.tv_sec-now.tv_sec>1 || next.tv_sec-now.tv_sec<-1 || left<-50000000L) next=now;
  else if(left>0){ struct timespec d={0,left}; nanosleep(&d,0); }
  next.tv_nsec+=16666667L; if(next.tv_nsec>=1000000000L){ next.tv_nsec-=1000000000L; next.tv_sec++; }
}
static int g_frames=0; static struct timespec g_t0; static int g_started=0;
void InfoNES_LoadFrame(){
  if(has0){
    for(int y=0;y<NES_DISP_HEIGHT;y++){
      unsigned char*drow=fb0.mem+(long)(y+OY)*fb0.line+(long)OX*3;
      WORD*srow=&WorkFrame[y<<8];
      for(int x=0;x<NES_DISP_WIDTH;x++){
        WORD c=srow[x];
        *drow++=(unsigned char)((c&0x7c00)>>7);
        *drow++=(unsigned char)((c&0x03e0)>>2);
        *drow++=(unsigned char)((c&0x001f)<<3);
      }
    }
  }
  if(!g_uncapped) cap_60fps();
  if(!g_started){ clock_gettime(CLOCK_MONOTONIC,&g_t0); g_started=1; }
  if(++g_frames>=60){
    struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    double dt=(t.tv_sec-g_t0.tv_sec)+(t.tv_nsec-g_t0.tv_nsec)/1e9;
    fprintf(stderr,"fps: %.1f  (%d frames / %.2fs)\n",g_frames/dt,g_frames,dt);
    g_frames=0; g_t0=t;
  }
}

static void draw_hud(const char*title){
  if(!has1) return;
  Canvas c=canvas_new((int)(fb1.line/3), fb1.yres);
  gfx_clear(&c,rgb565(10,10,16));
  uint16_t wht=rgb565(240,240,250), grn=rgb565(80,200,110), lbl=rgb565(150,150,175);
  gfx_text(&c,96,24,"NES",6,grn);
  gfx_text(&c,16,120,title,2,wht);
  gfx_text(&c,16,180,"CONTROLS",2,lbl);
  gfx_text(&c,16,214,"1 UP  2 DN",2,wht);
  gfx_text(&c,16,242,"3 LT  4 RT",2,wht);
  gfx_text(&c,16,278,"8 A   9 B",2,wht);
  gfx_text(&c,16,306,"10 SEL 11 ST",2,wht);
  gfx_text(&c,16,360,"PG2 QUIT",2,lbl);
  fb_blit(&fb1,&c);
  free(c.px);
}

static void basename_noext(const char*path,char*out,int n){
  const char*b=strrchr(path,'/'); b=b?b+1:path;
  int i=0; for(; b[i] && b[i]!='.' && i<n-1; i++) out[i]=b[i];
  out[i]=0;
}

/* light the mapped control buttons green so the user sees what to press */
static void set_leds_green(const int nesbit[14]){
  char cmd[256]; int n=snprintf(cmd,sizeof cmd,"%s",LEDCTL);
  for(int i=0;i<14;i++) if(nesbit[i])
    n+=snprintf(cmd+n,sizeof cmd-n," %d green",i+1);
  int rc=system(cmd); (void)rc;
}
static void leds_off(){ char c[96]; snprintf(c,sizeof c,"%s off",LEDCTL); int rc=system(c); (void)rc; }

int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage: %s rom.nes [keymap]\n",argv[0]); return 2; }
  /* keymap -> code->nesbit; default button order 1..14 */
  const int nesbit[14]={NES_UP,NES_DOWN,NES_LEFT,NES_RIGHT,0,0,0,
                        NES_A,NES_B,NES_SEL,NES_START,0,0,0};
  if(argc>2){ const char*p=argv[2]; int i=0;
    while(*p && i<14){ int kc=atoi(p); if(kc>0&&kc<1024&&nesbit[i]) g_codepad[kc]=nesbit[i];
      i++; while(*p&&*p!=',')p++; if(*p==',')p++; } }

  has0=(fb_open(&fb0,"/dev/fb0")==0);
  has1=(fb_open(&fb1,"/dev/fb1")==0);
  evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);

  g_uncapped=getenv("NES_UNCAPPED")!=0;
  if(has0){ memset(fb0.mem,0,fb0.line*480); start_refresher(); }   /* clear the old menu */

  char title[32]; basename_noext(argv[1],title,sizeof title);
  draw_hud(title);

  InfoNES_Init();
  if(InfoNES_Load(argv[1])<0){ fprintf(stderr,"load failed\n"); return 1; }
  set_leds_green(nesbit);     /* control buttons glow green */
  InfoNES_Cycle();            /* runs until PAD_SYS_QUIT */
  leds_off();
  return 0;
}
