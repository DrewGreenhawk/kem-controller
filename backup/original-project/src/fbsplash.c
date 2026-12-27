/* fbsplash - play a sequence of raw RGB565 frames to /dev/fb0
 * Frames must be named frameNNN.raw (000,001,...) each W*H*2 bytes,
 * where W,H match the framebuffer. Geometry is read at runtime.
 * Usage: fbsplash <dir> <frame_count> <ms_per_frame>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#ifndef FBIOGET_VSCREENINFO
#define FBIOGET_VSCREENINFO 0x4600
#endif
#ifndef FBIOGET_FIXSCREENINFO
#define FBIOGET_FIXSCREENINFO 0x4602
#endif

int main(int argc, char **argv){
    if(argc<4){ fprintf(stderr,"usage: %s <dir> <count> <ms>\n",argv[0]); return 1; }
    const char *dir=argv[1];
    int count=atoi(argv[2]);
    long ms=atol(argv[3]);

    int fb=open("/dev/fb0",O_RDWR);
    if(fb<0){ perror("open fb0"); return 1; }
    struct fb_var_screeninfo v;
    struct fb_fix_screeninfo f;
    ioctl(fb,FBIOGET_VSCREENINFO,&v);
    ioctl(fb,FBIOGET_FIXSCREENINFO,&f);
    int W=v.xres, H=v.yres, bpp=v.bits_per_pixel;
    long line=f.line_length;
    long scrsize=line*v.yres;
    fprintf(stderr,"fb0: %dx%d bpp=%d line=%ld\n",W,H,bpp,line);

    unsigned char *fbp=mmap(0,scrsize,PROT_READ|PROT_WRITE,MAP_SHARED,fb,0);
    if(fbp==MAP_FAILED){ perror("mmap"); return 1; }

    long framebytes=(long)W*H*2;  /* RGB565 source */
    unsigned char *buf=malloc(framebytes);
    struct timespec ts; ts.tv_sec=ms/1000; ts.tv_nsec=(ms%1000)*1000000L;

    for(int i=0;i<count;i++){
        char path[512];
        snprintf(path,sizeof(path),"%s/frame%03d.raw",dir,i);
        int fd=open(path,O_RDONLY);
        if(fd<0){ perror(path); continue; }
        read(fd,buf,framebytes); close(fd);
        /* copy row by row to respect line_length padding */
        for(int y=0;y<H;y++)
            memcpy(fbp+y*line, buf+(long)y*W*2, W*2);
        nanosleep(&ts,0);
    }
    munmap(fbp,scrsize); close(fb); free(buf);
    return 0;
}
