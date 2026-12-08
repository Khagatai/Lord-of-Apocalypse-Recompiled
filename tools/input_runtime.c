/* SPDX-License-Identifier: GPL-3.0-or-later
 * Capture only while F1 asks for a binding. Mouse counts never drive movement. */
#include "input_runtime.h"
#include "nk_input_profile.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <math.h>
static int bind_device,bind_result,bind_source;
static Uint64 armed;
static int mouse_ready,mouse_on=1,mouse_speed=2,mouse_invert;
static int mouse_env_ready;
static int mouse_scripted;
static float mouse_x,mouse_y,target_x,target_y;
static Uint64 mouse_tick,target_tick;
static int mouse_context;
extern int loa_camera_mouse_context(void);
extern void loa_camera_mouse_reset(void) __attribute__((weak));
void loa_mouse_reset(void){mouse_x=mouse_y=target_x=target_y=0;mouse_tick=0;if(loa_camera_mouse_reset)loa_camera_mouse_reset();}
void loa_mouse_options(int enabled,int sensitivity,int inverted) {
    if(enabled<0||enabled>1||sensitivity<0||sensitivity>4||inverted<0||inverted>1)return;
    mouse_ready=1;mouse_on=enabled;mouse_speed=sensitivity;mouse_invert=inverted;loa_mouse_reset();
}
static void mouse_init(void) {
    if(mouse_env_ready)return;mouse_env_ready=1;
    const char *script=getenv("SR_PADSCRIPT"),*headless=getenv("SR_HEADLESS"),*noinput=getenv("SR_NOINPUT");
    mouse_scripted=(script&&*script)||(headless&&*headless&&atoi(headless))||(noinput&&*noinput&&atoi(noinput));
    if(mouse_ready)return;
    const char *p=getenv("LOA_KEYBOARD_CODES");int codes[35];
    for(int i=0;p&&i<35;i++){char *end;long n=strtol(p,&end,10);if(end==p){p=NULL;break;}codes[i]=(int)n;p=end;}
    if(p)loa_mouse_options(codes[32],codes[33],codes[34]);else loa_mouse_options(1,2,0);
}
int loa_mouse_enabled(void){mouse_init();return mouse_on&&!mouse_scripted;}
int loa_mouse_wants_capture(void){return loa_mouse_enabled()&&loa_camera_mouse_context()!=0;}
static int sync_mouse_context(void) {
    int current=loa_camera_mouse_context();
    if(current!=mouse_context){loa_mouse_reset();mouse_context=current;}
    return current;
}
void loa_mouse_event(const void *data) {
    const SDL_Event *e=data;
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST){loa_mouse_reset();return;}
    if(e->type!=SDL_EVENT_MOUSE_MOTION||!loa_mouse_wants_capture())return;
    (void)sync_mouse_context();
    if(e->motion.which==SDL_TOUCH_MOUSEID||e->motion.which==SDL_PEN_MOUSEID)return;
    Uint64 now=SDL_GetTicksNS();if(mouse_tick&&now-mouse_tick>250000000ull)loa_mouse_reset();mouse_tick=now;
    mouse_x+=e->motion.xrel;mouse_y+=e->motion.yrel;
}
void loa_mouse_take(float *x,float *y) {
    static const float factors[]={.00125f,.001875f,.0025f,.00375f,.005f};mouse_init();
    *x=mouse_x*factors[mouse_speed];*y=mouse_y*factors[mouse_speed]*(mouse_invert?-1:1);mouse_x=mouse_y=0;
}
unsigned loa_mouse_target_buttons(void) {
    if(!loa_mouse_enabled()||sync_mouse_context()!=2){target_x=target_y=0;return 0;}
    target_x+=mouse_x;target_y+=mouse_y;mouse_x=mouse_y=0;
    Uint64 now=SDL_GetTicksNS();if(now-target_tick<150000000ull)return 0;
    unsigned result=0;
    if(fabsf(target_x)>=35){result=target_x>0?NK_PSP_BTN_RIGHT_BIT:NK_PSP_BTN_LEFT_BIT;target_x=0;}
    else if(fabsf(target_y)>=35){result=target_y>0?NK_PSP_BTN_DOWN_BIT:NK_PSP_BTN_UP_BIT;target_y=0;}
    if(result)target_tick=now;return result;
}
int loa_bind_begin(int device) {
    if(device!=1&&device!=2)return 0;
    bind_device=device;bind_result=0;armed=SDL_GetTicksNS()+150000000ull;return 1;
}
int loa_bind_take(int *source) {
    int result=bind_result;if(!result)return 0;
    if(source)*source=bind_source;bind_result=0;bind_device=0;return result;
}
int loa_bind_event(const void *data) {
    if(!bind_device)return 0;
    const SDL_Event *e=data;
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST){bind_result=-1;return 0;}
    if(e->type!=SDL_EVENT_KEY_DOWN&&e->type!=SDL_EVENT_KEY_UP&&e->type!=SDL_EVENT_TEXT_INPUT&&
       e->type!=SDL_EVENT_MOUSE_MOTION&&e->type!=SDL_EVENT_MOUSE_BUTTON_DOWN&&e->type!=SDL_EVENT_MOUSE_BUTTON_UP&&
       e->type!=SDL_EVENT_MOUSE_WHEEL&&e->type!=SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e->type!=SDL_EVENT_GAMEPAD_BUTTON_UP&&
       e->type!=SDL_EVENT_GAMEPAD_AXIS_MOTION)return 0;
    if(bind_result)return 1;
    if(e->type==SDL_EVENT_KEY_DOWN&&e->key.key==SDLK_ESCAPE){bind_result=-1;return 1;}
    if(SDL_GetTicksNS()<armed)return 1;
    int source=-1;
    if(bind_device==1) {
        static const int buttons[]={1,2,3,4,5,-1,6,7,8,9,10,11,12,13,14};
        if(e->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&e->gbutton.button<15)source=buttons[e->gbutton.button];
        if(e->type==SDL_EVENT_GAMEPAD_AXIS_MOTION) {
            int axis=e->gaxis.axis,value=e->gaxis.value;
            if(axis==SDL_GAMEPAD_AXIS_LEFT_TRIGGER&&value>16000)source=15;
            if(axis==SDL_GAMEPAD_AXIS_RIGHT_TRIGGER&&value>16000)source=16;
            if(axis==SDL_GAMEPAD_AXIS_RIGHTY&&abs(value)>16000)source=value<0?17:18;
            if(axis==SDL_GAMEPAD_AXIS_RIGHTX&&abs(value)>16000)source=value<0?19:20;
        }
    } else {
        if(e->type==SDL_EVENT_KEY_DOWN&&!e->key.repeat&&nk_host_key_name(e->key.scancode))source=e->key.scancode;
        if(e->type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e->button.button>=1&&e->button.button<=5&&e->button.which!=SDL_TOUCH_MOUSEID&&e->button.which!=SDL_PEN_MOUSEID)source=512+e->button.button-1;
    }
    if(source>=0){bind_source=source;bind_result=1;}
    return 1;
}
