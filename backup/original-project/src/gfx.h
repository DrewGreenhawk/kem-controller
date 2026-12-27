/* gfx.h - tiny RGB565 canvas, header-only.
 * Game draws in a landscape canvas (W x H). On the device we rotate 90
 * into the portrait framebuffer; on host we dump raw RGB565 for inspection.
 */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

typedef struct { int w, h; uint16_t *px; } Canvas;

static inline uint16_t rgb565(int r,int g,int b){
    return (uint16_t)(((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3));
}
static Canvas canvas_new(int w,int h){
    Canvas c; c.w=w; c.h=h; c.px=(uint16_t*)malloc((size_t)w*h*2); return c;
}
static void gfx_clear(Canvas*c,uint16_t col){
    for(long i=0;i<(long)c->w*c->h;i++) c->px[i]=col;
}
static inline void gfx_px(Canvas*c,int x,int y,uint16_t col){
    if((unsigned)x<(unsigned)c->w && (unsigned)y<(unsigned)c->h) c->px[(long)y*c->w+x]=col;
}
static void gfx_fillrect(Canvas*c,int x,int y,int w,int h,uint16_t col){
    for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) gfx_px(c,xx,yy,col);
}
static void gfx_vline(Canvas*c,int x,int y0,int y1,uint16_t col){
    if(y0>y1){int t=y0;y0=y1;y1=t;} for(int y=y0;y<=y1;y++) gfx_px(c,x,y,col);
}
static void gfx_hline(Canvas*c,int x0,int x1,int y,uint16_t col){
    if(x0>x1){int t=x0;x0=x1;x1=t;} for(int x=x0;x<=x1;x++) gfx_px(c,x,y,col);
}
static void gfx_fillcircle(Canvas*c,int cx,int cy,int r,uint16_t col){
    for(int dy=-r;dy<=r;dy++){
        int dx=(int)(sqrt((double)r*r-(double)dy*dy)+0.5);
        gfx_hline(c,cx-dx,cx+dx,cy+dy,col);
    }
}
/* 5x7 digits + a few letters, scaled, for score/lives/messages */
static const unsigned char FONT[][7]={
 {0x3E,0x51,0x49,0x45,0x3E,0,0}, /*0*/ {0x00,0x42,0x7F,0x40,0x00,0,0}, /*1*/
 {0x42,0x61,0x51,0x49,0x46,0,0}, /*2*/ {0x21,0x41,0x45,0x4B,0x31,0,0}, /*3*/
 {0x18,0x14,0x12,0x7F,0x10,0,0}, /*4*/ {0x27,0x45,0x45,0x45,0x39,0,0}, /*5*/
 {0x3C,0x4A,0x49,0x49,0x30,0,0}, /*6*/ {0x01,0x71,0x09,0x05,0x03,0,0}, /*7*/
 {0x36,0x49,0x49,0x49,0x36,0,0}, /*8*/ {0x06,0x49,0x49,0x29,0x1E,0,0}, /*9*/
};
static void gfx_digit(Canvas*c,int x,int y,int d,int s,uint16_t col){
    if(d<0||d>9) return;
    for(int cx=0;cx<5;cx++){ unsigned char bits=FONT[d][cx];
        for(int cy=0;cy<7;cy++) if(bits&(1<<cy)) gfx_fillrect(c,x+cx*s,y+cy*s,s,s,col);
    }
}
static void gfx_number(Canvas*c,int x,int y,int n,int s,uint16_t col){
    char buf[16]; int len=snprintf(buf,sizeof buf,"%d",n);
    for(int i=0;i<len;i++){ gfx_digit(c,x+i*6*s,y,buf[i]-'0',s,col); }
}

/* ---- device framebuffer output (portrait fb, rotate game->fb) ---- */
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
typedef struct { int fd; unsigned char*mem; int xres,yres; long line; long size; } FB;
static int fb_open(FB*f){
    f->fd=open("/dev/fb0",O_RDWR); if(f->fd<0) return -1;
    struct fb_var_screeninfo v; struct fb_fix_screeninfo fx;
    ioctl(f->fd,FBIOGET_VSCREENINFO,&v); ioctl(f->fd,FBIOGET_FIXSCREENINFO,&fx);
    f->xres=v.xres; f->yres=v.yres; f->line=fx.line_length; f->size=f->line*v.yres;
    f->mem=mmap(0,f->size,PROT_READ|PROT_WRITE,MAP_SHARED,f->fd,0);
    return f->mem==MAP_FAILED?-1:0;
}
/* direct blit: canvas is already portrait (same orientation as fb). */
static void fb_blit(FB*f,Canvas*c){
    int w=c->w<f->xres?c->w:f->xres;
    int h=c->h<f->yres?c->h:f->yres;
    for(int y=0;y<h;y++)
        memcpy(f->mem+(long)y*f->line, c->px+(long)y*c->w, (size_t)w*2);
}
/* present landscape canvas (W x H) into portrait fb by rotating 90 deg.
 * flip lets us match whichever long edge the keys are on. */
static void fb_present(FB*f,Canvas*c,int flip){
    for(int gy=0;gy<c->h;gy++){
        for(int gx=0;gx<c->w;gx++){
            int fx = gy;                 /* game-y -> fb-x (0..319)  */
            int fy = gx;                 /* game-x -> fb-y (0..959)  */
            if(flip){ fx=f->xres-1-gy; fy=f->yres-1-gx; }
            if((unsigned)fx<(unsigned)f->xres && (unsigned)fy<(unsigned)f->yres){
                *(uint16_t*)(f->mem+(long)fy*f->line+fx*2)=c->px[(long)gy*c->w+gx];
            }
        }
    }
}
#endif

/* ---- host output: dump raw RGB565 (converted to PNG by the harness) ---- */
static void gfx_save_raw(Canvas*c,const char*path){
    FILE*fp=fopen(path,"wb"); if(!fp) return;
    fwrite(c->px,2,(size_t)c->w*c->h,fp); fclose(fp);
}
#endif
