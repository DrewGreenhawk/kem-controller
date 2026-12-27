#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
typedef struct { int w,h; uint16_t *px; } Canvas;
static inline uint16_t rgb565(int r,int g,int b){return (uint16_t)(((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3));}
static Canvas canvas_new(int w,int h){Canvas c;c.w=w;c.h=h;c.px=(uint16_t*)malloc((size_t)w*h*2);return c;}
static void gfx_clear(Canvas*c,uint16_t col){for(long i=0;i<(long)c->w*c->h;i++)c->px[i]=col;}
static inline void gfx_px(Canvas*c,int x,int y,uint16_t col){if((unsigned)x<(unsigned)c->w&&(unsigned)y<(unsigned)c->h)c->px[(long)y*c->w+x]=col;}
static void gfx_fillrect(Canvas*c,int x,int y,int w,int h,uint16_t col){for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++)gfx_px(c,xx,yy,col);}
static void gfx_vline(Canvas*c,int x,int y0,int y1,uint16_t col){if(y0>y1){int t=y0;y0=y1;y1=t;}for(int y=y0;y<=y1;y++)gfx_px(c,x,y,col);}
static void gfx_hline(Canvas*c,int x0,int x1,int y,uint16_t col){if(x0>x1){int t=x0;x0=x1;x1=t;}for(int x=x0;x<=x1;x++)gfx_px(c,x,y,col);}
static void gfx_fillcircle(Canvas*c,int cx,int cy,int r,uint16_t col){for(int dy=-r;dy<=r;dy++){int dx=(int)(sqrt((double)r*r-(double)dy*dy)+0.5);gfx_hline(c,cx-dx,cx+dx,cy+dy,col);}}
static const unsigned char FONT[][5]={
 {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
 {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
 {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}};
static void gfx_digit(Canvas*c,int x,int y,int d,int s,uint16_t col){if(d<0||d>9)return;for(int cx=0;cx<5;cx++){unsigned char b=FONT[d][cx];for(int cy=0;cy<7;cy++)if(b&(1<<cy))gfx_fillrect(c,x+cx*s,y+cy*s,s,s,col);}}
static void gfx_number(Canvas*c,int x,int y,int n,int s,uint16_t col){char buf[16];int len=snprintf(buf,sizeof buf,"%d",n);for(int i=0;i<len;i++)gfx_digit(c,x+i*6*s,y,buf[i]-'0',s,col);}
/* 5x7 uppercase A-Z (same column-major, bit0=top as the digit font) */
static const unsigned char FONTAZ[26][5]={
{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
{0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43}};
static void gfx_glyph5(Canvas*c,int x,int y,const unsigned char*g,int s,uint16_t col){for(int cx=0;cx<5;cx++){unsigned char b=g[cx];for(int cy=0;cy<7;cy++)if(b&(1<<cy))gfx_fillrect(c,x+cx*s,y+cy*s,s,s,col);}}
/* --- rotated text, for when the KEM is held sideways --- */
static void gfx_blit_rot90(Canvas*dst,int dx,int dy,Canvas*src,int cw){
    for(int y=0;y<src->h;y++)for(int x=0;x<src->w;x++){
        uint16_t p=src->px[(long)y*src->w+x]; if(!p)continue;
        int nx,ny; if(cw){nx=src->h-1-y;ny=x;}else{nx=y;ny=src->w-1-x;}
        gfx_px(dst,dx+nx,dy+ny,p);
    }
}
static void gfx_text(Canvas*,int,int,const char*,int,uint16_t);
static void gfx_text_rot(Canvas*dst,int x,int y,const char*str,int s,uint16_t col,int cw){
    int n=0; for(const char*p=str;*p;p++)n++; if(!n)return;
    Canvas t=canvas_new(n*6*s,7*s); gfx_clear(&t,0);
    gfx_text(&t,0,0,str,s,col); gfx_blit_rot90(dst,x,y,&t,cw); free(t.px);
}
static void gfx_number_rot(Canvas*dst,int x,int y,int nn,int s,uint16_t col,int cw){
    char b[16]; snprintf(b,sizeof b,"%d",nn); gfx_text_rot(dst,x,y,b,s,col,cw);
}
static void gfx_text(Canvas*c,int x,int y,const char*str,int s,uint16_t col){int cx=x;for(const char*p=str;*p;p++){char ch=*p;if(ch>='a'&&ch<='z')ch-=32;
    if(ch>='A'&&ch<='Z'){gfx_glyph5(c,cx,y,FONTAZ[ch-'A'],s,col);}
    else if(ch>='0'&&ch<='9'){gfx_glyph5(c,cx,y,FONT[ch-'0'],s,col);}
    else if(ch=='-'){gfx_fillrect(c,cx,y+3*s,3*s,s,col);}
    cx+=6*s;}}
#ifndef HOST_BUILD
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#ifndef FBIOGET_VSCREENINFO
#define FBIOGET_VSCREENINFO 0x4600
#endif
#ifndef FBIOGET_FIXSCREENINFO
#define FBIOGET_FIXSCREENINFO 0x4602
#endif
#ifndef FBIOPAN_DISPLAY
#define FBIOPAN_DISPLAY 0x4606
#endif
typedef struct{int fd;unsigned char*mem;int xres,yres;long line;long size;struct fb_var_screeninfo var;} FB;
static int fb_open(FB*f,const char*path){
    f->fd=open(path,O_RDWR);if(f->fd<0)return -1;
    struct fb_fix_screeninfo fx;
    ioctl(f->fd,FBIOGET_VSCREENINFO,&f->var);ioctl(f->fd,FBIOGET_FIXSCREENINFO,&fx);
    f->xres=f->var.xres;f->yres=f->var.yres;f->line=fx.line_length;f->size=f->line*f->var.yres;
    f->mem=(unsigned char*)mmap(0,f->size,PROT_READ|PROT_WRITE,MAP_SHARED,f->fd,0);
    return f->mem==MAP_FAILED?-1:0;
}
/* Panel runs 24bpp RGB (R,G,B), 320 wide x 480 tall, stride=line_length.
 * Canvas is 480x480 RGB565; down-convert width to line/3, keep full height,
 * and NEVER change the fb mode (the stock boot already set color scanout). */
static unsigned char _R5[32],_G6[64],_B5[32]; static int _lut_rdy=0;
static void _mklut(void){ if(_lut_rdy)return; for(int i=0;i<32;i++){_R5[i]=(unsigned char)(i*255/31);_B5[i]=(unsigned char)(i*255/31);} for(int i=0;i<64;i++)_G6[i]=(unsigned char)(i*255/63); _lut_rdy=1; }
static void fb_blit(FB*f,Canvas*c){
    _mklut();
    int PW=(int)(f->line/3);          /* panel px per row (=320) */
    int PH=f->yres;                   /* 480 */
    int one=(c->w==PW && c->h==PH);   /* 1:1 fast path -> no per-pixel divides */
    for(int y=0;y<PH;y++){
        int sy= one ? y : ((c->h==PH)?y:(y*c->h/PH)); if(sy>=c->h)sy=c->h-1;
        uint16_t*srow=c->px+(long)sy*c->w;
        unsigned char*drow=f->mem+(long)y*f->line;
        if(one){
            for(int xp=0;xp<PW;xp++){ uint16_t v=srow[xp]; *drow++=_R5[(v>>11)&0x1F]; *drow++=_G6[(v>>5)&0x3F]; *drow++=_B5[v&0x1F]; }
        } else {
            for(int xp=0;xp<PW;xp++){ int xc=xp*c->w/PW; if(xc>=c->w)xc=c->w-1; uint16_t v=srow[xc]; drow[xp*3]=_R5[(v>>11)&0x1F]; drow[xp*3+1]=_G6[(v>>5)&0x3F]; drow[xp*3+2]=_B5[v&0x1F]; }
        }
    }
    f->var.yoffset=0;f->var.activate=0;
    ioctl(f->fd,FBIOPAN_DISPLAY,&f->var);
}
#endif
static void gfx_save_raw(Canvas*c,const char*path){FILE*fp=fopen(path,"wb");if(!fp)return;fwrite(c->px,2,(size_t)c->w*c->h,fp);fclose(fp);}
#endif
