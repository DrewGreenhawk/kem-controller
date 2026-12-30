/* Shared screensaver scaffolding for the KEM (dual 320x480 screens stacked:
 * fb0 = top, fb1 = bottom). Each saver provides update(dt), render(canvas,screen),
 * and optional leds(st[14]); the loop exits on any button press and clears LEDs.
 * LEDs: st[i] = 0 off, 1 green, 2 red, 3 amber; led_apply only calls ledctl when
 * the pattern changes (and no faster than ~8x/sec) so we never thrash the GPIOs. */
#ifndef SAVER_H
#define SAVER_H
#ifndef HOST_BUILD
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#define LEDCTL "/var/volatile/flash/kem/bin/ledctl"
static const char* LED_NAME[4]={"off","green","red","amber"};
static long saver_now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long)t.tv_sec*1000+t.tv_nsec/1000000;}
static void led_off(void){ char c[64]; snprintf(c,sizeof c,"%s off",LEDCTL); int rc=system(c);(void)rc; }
static void led_apply(const unsigned char*st){
    static int prev[14]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    static long last=0; long now=saver_now_ms();
    int changed=0; for(int i=0;i<14;i++) if(st[i]!=prev[i]){changed=1;break;}
    if(!changed||now-last<120) return; last=now;
    char cmd[512]; int n=snprintf(cmd,sizeof cmd,"%s",LEDCTL); int any=0;
    for(int i=0;i<14;i++) if(st[i]){ n+=snprintf(cmd+n,sizeof cmd-n," %d %s",i+1,LED_NAME[st[i]]); any=1; }
    if(!any) n+=snprintf(cmd+n,sizeof cmd-n," off");
    int rc=system(cmd);(void)rc; for(int i=0;i<14;i++) prev[i]=st[i];
}
static int saver_run(void(*update)(float),void(*render)(Canvas*,int),void(*leds)(unsigned char*)){
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    static uint16_t pa[320*480],pb[320*480];
    Canvas ca={320,480,pa},cb={320,480,pb};
    long prev=saver_now_ms();
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev)
            if(ev.type==EV_KEY&&ev.value==1){ led_off(); return 0; }
        long now=saver_now_ms(); float dt=(now-prev)/1000.0f; if(dt>0.1f)dt=0.1f; prev=now;
        update(dt); render(&ca,0); render(&cb,1);
        if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        if(leds){ unsigned char st[14]={0}; leds(st); led_apply(st); }
        struct timespec ts={0,33000000L}; nanosleep(&ts,0);
    }
}
#endif
#endif
