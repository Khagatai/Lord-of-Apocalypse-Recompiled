/* Synthetic native GUI regression: real SDL/Vulkan/menu/input, no ISO or save. */
#include "recomp.h"
#include "gpu_sdl3vk/sdl3vk.h"
#include "controller_notice_ui.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
extern int loa_menu_is_open(void);
static int pause_requests;
/* Select only this test's virtual pad inside this child process. A physical
 * controller can stay connected; its device and other applications are untouched. */
static SDL_JoystickID test_pad;
SDL_Gamepad *__real_SDL_OpenGamepad(SDL_JoystickID);
SDL_Gamepad *__wrap_SDL_OpenGamepad(SDL_JoystickID id) { return id==test_pad&&id ? __real_SDL_OpenGamepad(id) : NULL; }
SDL_JoystickID *__wrap_SDL_GetGamepads(int *count) {
    SDL_JoystickID *ids=SDL_calloc(2,sizeof *ids);assert(ids);
    if(test_pad)ids[0]=test_pad;
    if(count)*count=test_pad?1:0;
    return ids;
}
SrPauseVerdict __wrap_sched_pause_request(SrPauseSource source) {
    (void)source;pause_requests++;return SR_PAUSE_ACCEPTED;
}
static void key(SDL_Keycode code) {
    int count=0;SDL_Window **windows=SDL_GetWindows(&count);assert(count==1);
    HWND window=SDL_GetPointerProperty(SDL_GetWindowProperties(windows[0]),SDL_PROP_WINDOW_WIN32_HWND_POINTER,NULL);
    UINT vk=code==SDLK_F1?VK_F1:VK_ESCAPE;
    LPARAM bits=1|(MapVirtualKeyW(vk,MAPVK_VK_TO_VSC)<<16);
    assert(PostMessageW(window,WM_KEYDOWN,vk,bits));
    assert(PostMessageW(window,WM_KEYUP,vk,bits|(1u<<30)|(1u<<31)));
    SDL_free(windows);SDL_Delay(10);
}
static void frame(void) {
    gui_pump();
    (void)gui_present(0x04000000,3,512);
}
static void text_clip_test(void) {
    NkUiDrawCmd c[6]={0};c[0].kind=c[1].kind=NK_UI_DRAW_SCISSOR_START;
    c[0].clip[2]=900;c[1].clip[2]=800;c[2].kind=NK_UI_DRAW_TEXT;
    c[2].clip[0]=10;c[2].clip[1]=20;c[2].clip[2]=400;c[2].clip[3]=40;
    c[3].kind=NK_UI_DRAW_SCISSOR_END;c[4].kind=NK_UI_DRAW_TEXT;c[4].clip[2]=300;
    c[5].kind=NK_UI_DRAW_SCISSOR_END;
    assert(loa_menu_text_clips(c,6,1000));assert(c[2].clip[2]==800&&c[4].clip[2]==900);
    assert(c[2].clip[0]==10&&c[2].clip[1]==20&&c[2].clip[3]==40);
    assert(!loa_menu_text_clips(c,5,1000));
}
int __wrap_main(int argc,char **argv) {
    assert(argc==2);int fps=atoi(argv[1]);assert(fps==30||fps==60);
    text_clip_test();sr_mem_init();sr_sched_on=1;gui_init("LoA live F1 regression");assert(gui_on());
    frame();
    assert(!sdl3vk_pad_present());
    SDL_VirtualJoystickDesc d;SDL_INIT_INTERFACE(&d);
    d.type=SDL_JOYSTICK_TYPE_GAMEPAD;d.naxes=SDL_GAMEPAD_AXIS_COUNT;d.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    d.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;d.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;
    d.vendor_id=0x045e;d.product_id=0x02ea;d.name="LoA live-menu test pad";
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&d);assert(id);test_pad=id;frame();
    SDL_Joystick *joy=SDL_OpenJoystick(id);assert(joy);
    assert(SDL_SetJoystickVirtualButton(joy,SDL_GAMEPAD_BUTTON_SOUTH,true));frame();
    assert(gui_buttons()&0x4000);
    key(SDLK_F1);frame();assert(loa_menu_is_open());assert(!gui_buttons());
    for(int i=0;i<fps;i++) {
        /* The host keeps accepting game presents while its input claim is held. */
        frame();assert(loa_menu_is_open());assert(!gui_buttons());
        SDL_Delay(1000/fps);
    }
    key(SDLK_ESCAPE);frame();assert(!loa_menu_is_open());
    assert(!gui_buttons()); /* A button held when closing stays suppressed. */
    assert(SDL_SetJoystickVirtualButton(joy,SDL_GAMEPAD_BUTTON_SOUTH,false));frame();
    assert(SDL_SetJoystickVirtualButton(joy,SDL_GAMEPAD_BUTTON_SOUTH,true));frame();
    assert(gui_buttons()&0x4000);
    key(SDLK_F1);frame();assert(loa_menu_is_open());
    assert(SDL_DetachVirtualJoystick(id));frame();assert(loa_menu_is_open());
    key(SDLK_F1);frame();assert(!loa_menu_is_open());
    assert(!pause_requests);
    SDL_CloseJoystick(joy);gui_shutdown();
    printf("PASS: live F1 at %d FPS, game presents continue, zero scheduler pause requests, input claim, held-input release, pad disconnect and F1/Escape close\n",fps);
    return 0;
}
