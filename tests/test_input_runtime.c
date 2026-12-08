#include "input_runtime.h"
#include "camera_motion.h"
#include "gpu_sdl3vk/sdl3vk.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <math.h>
static int camera_context;
int __wrap_loa_camera_mouse_context(void){return camera_context;}
static void key(int scancode,SDL_Keycode name) {
    SDL_Event e={0};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=scancode;e.key.key=name;e.key.down=true;assert(SDL_PushEvent(&e));assert(sdl3vk_poll());
}
static void mouse(int button,int down) {
    SDL_Event e={0};e.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;e.button.button=button;e.button.down=down;e.button.which=1;assert(SDL_PushEvent(&e));assert(sdl3vk_poll());
}
int __wrap_main(int argc,char **argv) {
    (void)argc;(void)argv;assert(sdl3vk_init("Input binding check"));int source=-1;
    assert(loa_bind_begin(2));key(SDL_SCANCODE_A,SDLK_A);assert(!loa_bind_take(&source));
    SDL_Delay(160);key(SDL_SCANCODE_A,SDLK_A);assert(loa_bind_take(&source)==1&&source==SDL_SCANCODE_A);
    for(int b=SDL_BUTTON_LEFT;b<=SDL_BUTTON_X2;b++) {
        assert(loa_bind_begin(2));SDL_Delay(160);mouse(b,1);assert(loa_bind_take(&source)==1&&source==512+b-1);mouse(b,0);
    }
    assert(loa_bind_begin(2));SDL_Delay(160);key(SDL_SCANCODE_F1,SDLK_F1);assert(!loa_bind_take(&source));
    key(SDL_SCANCODE_ESCAPE,SDLK_ESCAPE);assert(loa_bind_take(&source)==-1);
    assert(!sdl3vk_take_pause_request());
    assert(loa_bind_begin(1));SDL_Delay(160);
    SDL_Event pad={0};pad.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;pad.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;pad.gbutton.down=true;assert(SDL_PushEvent(&pad));sdl3vk_poll();assert(loa_bind_take(&source)==1&&source==1);
    camera_context=1;loa_mouse_options(1,2,0);
    SDL_Event e={0};e.type=SDL_EVENT_MOUSE_MOTION;e.motion.which=1;e.motion.xrel=100;e.motion.yrel=50;assert(SDL_PushEvent(&e));sdl3vk_poll();
    float x,y;loa_mouse_take(&x,&y);assert(fabsf(x-.25f)<.00001f&&fabsf(y-.125f)<.00001f);
    uint8_t lx,ly;sdl3vk_analog(&lx,&ly);assert(lx==128&&ly==128); /* Mouse never walks the player. */
    loa_mouse_take(&x,&y);assert(x==0&&y==0);
    camera_context=2;SDL_Delay(160);e.motion.xrel=50;e.motion.yrel=0;SDL_PushEvent(&e);sdl3vk_poll();assert(sdl3vk_buttons()&0x20u);
    camera_context=0;loa_mouse_reset();
    float total[2]={0};
    for(int run=0;run<2;run++) {
        LoaMouseMotion m={0};int fps=run?60:30;
        for(int i=0;i<fps*2;i++){float dx,dy;loa_camera_mouse_filter(&m,i<fps?1.0f/fps:0,0,1.0f/fps,&dx,&dy);total[run]+=dx;}
    }
    assert(fabsf(total[0]-1)<.00001f&&fabsf(total[1]-total[0])<.00001f);
    sdl3vk_shutdown();puts("PASS: press-to-bind keyboard/controller, five mouse buttons, reserved keys, Escape cancellation, smooth mouse counts, lock-on switching and 30/60 FPS motion totals");return 0;
}
