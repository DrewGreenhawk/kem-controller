/* Headless host port of InfoNES: boots a ROM, runs N frames, dumps a PPM. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include "../src/InfoNES.h"
#include "../src/InfoNES_System.h"

#include "_pal.inc"   /* WORD NesPalette[64] */
extern BYTE PPU_R0, PPU_R1; extern BYTE RAM[];

DWORD dwKeyPad1, dwKeyPad2, dwKeySystem;

static int g_frame = 0;
static const char *g_out = "out";
static int g_shots[] = {90,150,210,300,420,540,660,780};
static int g_nshots = 8;
static int g_done = 0;

void *InfoNES_MemoryCopy(void *d,const void *s,int n){ return memcpy(d,s,n); }
void *InfoNES_MemorySet(void *d,int c,int n){ return memset(d,c,n); }
void  InfoNES_DebugPrint(char *m){ (void)m; }
void  InfoNES_MessageBox(char *m, ...){ (void)m; }
void  InfoNES_Wait(){}
void  InfoNES_SoundInit(){}
int   InfoNES_SoundOpen(int a,int b){ (void)a;(void)b; return 0; }
void  InfoNES_SoundClose(){}
void  InfoNES_SoundOutput(int n,BYTE*a,BYTE*b,BYTE*c,BYTE*d,BYTE*e){ (void)n;(void)a;(void)b;(void)c;(void)d;(void)e; }
int   InfoNES_Menu(){ return 0; }
void  InfoNES_PadState(DWORD*p1,DWORD*p2,DWORD*sys){ *p1=dwKeyPad1; *p2=dwKeyPad2; *sys=dwKeySystem; }

int InfoNES_ReadRom(const char *fn){
  FILE *fp=fopen(fn,"rb"); if(!fp) return -1;
  fread(&NesHeader,sizeof NesHeader,1,fp);
  if(memcmp(NesHeader.byID,"NES\x1a",4)!=0){ fclose(fp); return -1; }
  memset(SRAM,0,SRAM_SIZE);
  if(NesHeader.byInfo1 & 4) fread(&SRAM[0x1000],512,1,fp);
  ROM=(BYTE*)malloc(NesHeader.byRomSize*0x4000);
  fread(ROM,0x4000,NesHeader.byRomSize,fp);
  if(NesHeader.byVRomSize>0){
    VROM=(BYTE*)malloc(NesHeader.byVRomSize*0x2000);
    fread(VROM,0x2000,NesHeader.byVRomSize,fp);
  }
  fclose(fp); return 0;
}
void InfoNES_ReleaseRom(){ if(ROM){free(ROM);ROM=0;} if(VROM){free(VROM);VROM=0;} }

void InfoNES_LoadFrame(){
  g_frame++;
  int hit=-1; for(int i=0;i<g_nshots;i++) if(g_shots[i]==g_frame){hit=i;break;}
  if(hit<0) return;
  int nz=0; for(int i=0;i<NES_DISP_WIDTH*NES_DISP_HEIGHT;i++) if(WorkFrame[i]) nz++;
  char fn[256]; snprintf(fn,sizeof fn,"%s_%d.ppm",g_out,g_frame);
  FILE *fp=fopen(fn,"wb");
  fprintf(fp,"P6\n%d %d\n255\n",NES_DISP_WIDTH,NES_DISP_HEIGHT);
  for(int y=0;y<NES_DISP_HEIGHT;y++) for(int x=0;x<NES_DISP_WIDTH;x++){
    WORD c=WorkFrame[(y<<8)+x];
    putc((c&0x7c00)>>7,fp); putc((c&0x03e0)>>2,fp); putc((c&0x001f)<<3,fp);
  }
  fclose(fp);
  unsigned long rsum=0; for(int i=0;i<0x800;i++) rsum+=RAM[i];
  fprintf(stderr,"frame %d: nz=%d PPU_R0=0x%02x PPU_R1=0x%02x RAMsum=%lu -> %s\n",g_frame,nz,PPU_R0,PPU_R1,rsum,fn);
  if(++g_done>=g_nshots) exit(0);
}

int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage: %s rom.nes [out.ppm] [frame]\n",argv[0]); return 2; }
  if(argc>2) g_out=argv[2];
  InfoNES_Init();
  if(InfoNES_Load(argv[1])<0){ fprintf(stderr,"load failed\n"); return 1; }
  InfoNES_Cycle();           /* runs frames; LoadFrame dumps+exits at target */
  return 0;
}
