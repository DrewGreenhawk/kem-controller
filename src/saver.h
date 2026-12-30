/* Shared screensaver scaffolding for the KEM (dual 320x480 screens stacked:
 * fb0 = top, fb1 = bottom). Each saver provides update(dt), render(canvas,screen),
 * and optional leds(st[14]); the loop exits on any button press and clears LEDs.
 * LEDs: st[i] = 0 off, 1 green, 2 red, 3 amber. They are driven through kem_led.c
 * (add ../kem_led/kem_led.c to the build), which writes only the LEDs that changed.
 * Don't run ledctl per update: it blanks every LED when it starts, so they flicker. */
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
#include "../kem_led/kem_led.h"
static long saver_now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long)t.tv_sec*1000+t.tv_nsec/1000000;}
static int led_ok=0;
static void led_off(void){ if(led_ok){ kem_led_set_all(KEM_LED_OFF); kem_led_close(); led_ok=0; } }
static void led_apply(const unsigned char*st){
    static const kem_led_colour map[4]={KEM_LED_OFF,KEM_LED_GREEN,KEM_LED_RED,KEM_LED_AMBER};
    kem_led_colour c[KEM_LED_COUNT]={KEM_LED_OFF};
    if(!led_ok) return;
    for(int i=0;i<14;i++) c[i]=map[st[i]&3];
    kem_led_set_many(c);
}
/* Optional: return 1 if the saver used this key press; any other press exits. */
static int (*saver_key)(int code)=0;
static int saver_run(void(*update)(float),void(*render)(Canvas*,int),void(*leds)(unsigned char*)){
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    static uint16_t pa[320*480],pb[320*480];
    Canvas ca={320,480,pa},cb={320,480,pb};
    led_ok=(leds&&kem_led_init()==0);
    long prev=saver_now_ms();
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev)
            if(ev.type==EV_KEY&&ev.value==1&&!(saver_key&&saver_key(ev.code))){ led_off(); return 0; }
        long now=saver_now_ms(); float dt=(now-prev)/1000.0f; if(dt>0.1f)dt=0.1f; prev=now;
        update(dt); render(&ca,0); render(&cb,1);
        if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        if(leds){ unsigned char st[14]={0}; leds(st); led_apply(st); }
        struct timespec ts={0,33000000L}; nanosleep(&ts,0);
    }
}
#endif
#endif
